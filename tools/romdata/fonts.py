"""The game font's files (rom/font; src/system/text/Font.cpp, SubFontManager.cpp) and the raw palettes:

    FontIndex.bin    the 16x16 glyphs, 0x80 bytes each (font_load_index): 4 bits a pixel, row by row, the left
                     pixel of a byte in its low nibble
    FontIndex2.bin   the 8x16 glyphs, 0x40 bytes each (font_load_common), the same way
    font2x2.bin      the 16x16 glyphs' codes (Font::glyph16_lookup): a Shift-JIS code a glyph, in glyph order
    font1x2.bin      the 8x16 glyphs' codes (Font::glyph8_lookup): a byte a glyph
    FontIndex.bin_huff, FontIndex2.bin_huff
                     the glyphs again, each Huffman-compressed, an archive entry a glyph (no code reads them)
    window.kncl      a raw palette (the sub screen's text window, SubFontManager): 16 BGR555 colors

The glyphs decode to a picture (16 glyphs a row; the palette indexes as grays), the codes to their characters in
rows of 16 (the glyph a character draws with is its place in the rows, counting codes), a palette to its colors."""

from __future__ import annotations

import struct

from kiloflop.codecs import huffman, png
from kiloflop.codecs.base import Codec, DataError, color_bytes, colors, items_of
from kiloflop.codecs.yamlout import Note
from . import xbb

GLYPHS_PER_ROW = 16


class FontGlyphs(Codec):
    name = "font_glyphs"
    page = "font"
    media = True
    title = "Font: the glyphs as a picture"

    def __init__(self, width: int, height: int, picture: str):
        self.width, self.height, self.picture = width, height, picture
        self.size = width * height // 2

    def decode(self, data):
        if len(data) % self.size:
            raise DataError(f"{self.name}: {len(data)} bytes is not a whole number of {self.size}-byte glyphs")
        count = len(data) // self.size
        rows = (count + GLYPHS_PER_ROW - 1) // GLYPHS_PER_ROW
        w, h = self.width * GLYPHS_PER_ROW, self.height * rows
        pixels = bytearray(w * h)
        for g in range(count):
            ox, oy = g % GLYPHS_PER_ROW * self.width, g // GLYPHS_PER_ROW * self.height
            for i, b in enumerate(data[g * self.size:(g + 1) * self.size]):
                for k in range(2):
                    n = 2 * i + k
                    pixels[(oy + n // self.width) * w + ox + n % self.width] = b >> 4 * k & 0xF
        doc = {"format": self.name, "glyph_width": self.width, "glyph_height": self.height, "count": count,
               "picture": self.picture}
        return doc, {self.picture: png.write(w, h, pixels, 4, png.grey_ramp(16))}

    def encode(self, doc, files):
        count, gw, gh = doc.get("count"), doc.get("glyph_width"), doc.get("glyph_height")
        if not all(isinstance(v, int) and v >= 0 for v in (count, gw, gh)) or gw % 2:
            raise DataError("count, glyph_width, glyph_height: the glyphs' number and size (an even width)")
        return glyph_bytes(files, doc.get("picture"), count, gw, gh)


def glyph_bytes(files, name, count: int, width: int, height: int) -> bytes:
    """The glyphs of the picture `name` (FontGlyphs' layout), 4 bits a pixel."""
    if name not in files:
        raise DataError(f"picture: no file {name!r}")
    w, h, pixels, _pal = png.read(files[name], name)
    rows = (count + GLYPHS_PER_ROW - 1) // GLYPHS_PER_ROW
    if w != width * GLYPHS_PER_ROW or h < height * rows:
        raise DataError(f"{name}: {w}x{h}; {count} glyphs need {width * GLYPHS_PER_ROW}x{height * rows}")
    if any(v > 0xF for v in pixels):
        raise DataError(f"{name}: a pixel uses a palette index above 15")
    out = bytearray()
    for g in range(count):
        ox, oy = g % GLYPHS_PER_ROW * width, g // GLYPHS_PER_ROW * height
        for n in range(0, width * height, 2):
            a = pixels[(oy + n // width) * w + ox + n % width]
            b = pixels[(oy + (n + 1) // width) * w + ox + (n + 1) % width]
            out.append(a | b << 4)
    return bytes(out)


class FontGlyphsHuffman(Codec):
    """A compressed copy of a glyph file (`FontIndex.bin_huff`, `FontIndex2.bin_huff`; no code in the decomp reads
    them): an archive (romdata.xbb, type 3: its entries found by a key) of the glyphs one an entry, each
    Huffman-compressed (codecs.huffman) to the glyph's bytes (the 4-bit glyph layout of FontGlyphs). Decoded, the
    glyphs are a picture as FontGlyphs' are; each entry keeps its key and its Huffman tree (hex), with which the
    build compresses the glyph again."""

    name = "font_glyphs_huffman"
    page = "font"
    media = True
    title = "Font: the compressed glyphs as a picture"

    def __init__(self, width: int, height: int, picture: str):
        self.glyphs = FontGlyphs(width, height, picture)

    def decode(self, data):
        archive = xbb.decode(data, self.name)
        raw = bytearray()
        rows = []
        for i, e in enumerate(archive.entries):
            glyph, bits, tree, stream = huffman.decompress(e.data)
            if e.name is not None or bits != 4 or len(glyph) != self.glyphs.size or 4 + len(tree) + stream != \
                    len(e.data) or huffman.compress(glyph, bits, tree) != e.data:
                raise DataError(f"{self.name}: entry {i} is not a 4-bit Huffman glyph this tool rebuilds")
            raw += glyph
            rows.append(Note({"key": e.key, "tree": tree.hex()}, str(i)))
        doc, files = self.glyphs.decode(bytes(raw))
        doc["format"] = self.name
        doc["archive"] = {"type": archive.type, "hash_seed": archive.hash_seed, "align": archive.align,
                          "tail": archive.tail}
        doc["entries"] = rows
        return doc, files

    def encode(self, doc, files):
        entries = items_of(doc, "entries")
        count, gw, gh = doc.get("count"), doc.get("glyph_width"), doc.get("glyph_height")
        if count != len(entries) or not all(isinstance(v, int) and v > 0 for v in (gw, gh)) or gw % 2:
            raise DataError("count: one entry a glyph; glyph_width, glyph_height: the glyphs' size (an even width)")
        raw = glyph_bytes(files, doc.get("picture"), count, gw, gh)
        size = gw * gh // 2
        layout = doc.get("archive")
        if not isinstance(layout, dict):
            raise DataError("`archive:` (type, hash_seed, align, tail) is missing")
        archive = xbb.Archive(type=layout.get("type", 3), hash_seed=layout.get("hash_seed", 0),
                              align=layout.get("align", 4), tail=layout.get("tail", 0))
        for i, e in enumerate(entries):
            if not isinstance(e, dict) or not isinstance(e.get("key"), int):
                raise DataError(f"entries[{i}]: key and tree expected")
            try:
                tree = bytes.fromhex(str(e.get("tree", "")))
            except ValueError as err:
                raise DataError(f"entries[{i}].tree: hex bytes") from err
            archive.entries.append(xbb.Entry(None, huffman.compress(raw[i * size:(i + 1) * size], 4, tree or None),
                                             e["key"]))
        return xbb.encode(archive)


class FontCodes(Codec):
    """A code table: the file is Shift-JIS text (font2x2.bin ends in CR LF, which no text draws)."""

    name = "font_codes"
    page = "font"
    title = "Font: the glyphs' character codes"
    ENCODING = "cp932"

    def decode(self, data):
        try:
            text = data.decode(self.ENCODING)
        except UnicodeDecodeError as e:
            raise DataError(f"{self.name}: not Shift-JIS text ({e})") from e
        if text.encode(self.ENCODING) != data:
            raise DataError(f"{self.name}: the text does not encode back to the same bytes")
        rows = [text[i:i + GLYPHS_PER_ROW] for i in range(0, len(text), GLYPHS_PER_ROW)]
        return {"format": self.name, "rows": rows}, {}

    def encode(self, doc, files):
        rows = items_of(doc, "rows")
        if not all(isinstance(r, str) for r in rows):
            raise DataError("rows: text expected")
        try:
            return "".join(rows).encode(self.ENCODING)
        except UnicodeEncodeError as e:
            raise DataError(f"rows: a character Shift-JIS has no code for ({e})") from e


class RawPalette(Codec):
    """A palette file with no header (.kncl): BGR555 colors."""

    name = "palette"
    page = "nitro_2d"
    title = "Palette: the colors"

    def decode(self, data):
        if len(data) % 2:
            raise DataError(f"{self.name}: an odd byte count")
        return {"format": self.name, "colors": colors(data)}, {}

    def encode(self, doc, files):
        return color_bytes(items_of(doc, "colors"), "colors")
