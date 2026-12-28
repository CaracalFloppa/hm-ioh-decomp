"""The blocks of the 2D NITRO files that hold pictures and colors (NitroSystem nnsys/g2d/fmt/g2d_Character_data.h;
the game hands them to src/lib/nns/g2d): an NCGR / NCBR file's character block (RAHC) and an NCLR file's palette
block (TTLP). romdata.containers' NITRO codec writes each block as a file (`0_RAHC.bin`); these decode it in turn.

Character block (NNSG2dCharacterData, after the block header):
    0x00  u16 H, u16 W         the picture's height and width in 8x8 characters (0xFFFF: not a picture of a size)
    0x04  GXTexFmt pixelFmt    3: 16 colors (4 bits a pixel), 4: 256 colors (8 bits)
    0x08  u32 mappingType      how the OBJ characters map into VRAM (GXOBJVRamModeChar)
    0x0C  u32 characterFmt     bits 0-7: 0 characters (8x8 tiles one after another), 1 a bitmap (rows of pixels);
                               bit 8: the characters are sent to VRAM as the animation runs
    0x10  u32 szByte           the pixel data's size
    0x14  u32 offset           0x18: where the pixels start
    0x18  the pixels, 4-bit ones the left pixel in a byte's low nibble

The pixels decode to an indexed PNG (`chars.png`; grays, index 0 see-through: the colors are in the NCLR beside
it): a picture of W x H characters, a bitmap's pixels row by row and characters each 8x8 in place. A block with no
size holds sprites one after another, each a small bitmap: the picture shows them in that order from left to right,
in rows of at most 256 pixels, and `sprites` lists their sizes, which come from the cells of the NCER file beside it
(romdata.sprites). If the cells don't give every sprite one size, the picture is the bytes as 8x8 characters, 32 a
row, with `characters` the count. The header fields are YAML.

Palette block (NNSG2dPaletteData): GXTexFmt fmt, BOOL bExtendedPlt, u32 szByte, u32 offset (0x10), then the colors
(BGR555) to the block's end; the colors decode to YAML (romdata.fonts' form), szByte stays as it is (with a
PMCP block it is 512 less the colors' size)."""

from __future__ import annotations

import struct

from kiloflop.codecs import png
from kiloflop.codecs.base import Codec, DataError, color_bytes, colors, items_of
from kiloflop.codecs.yamlout import Note

from . import sprites

FORMATS = {3: 4, 4: 8}  # GXTexFmt -> bits a pixel (GX_TEXFMT_PLTT16, GX_TEXFMT_PLTT256)
NO_SIZE = 0xFFFF
COLUMNS = 32


class CharacterBlock(Codec):
    name = "nitro_char"
    page = "nitro_2d"
    media = True
    title = "Character graphics: the pixels as a picture"

    def decode(self, data):
        return self.decode_with_cells(data, None)

    def decode_with_cells(self, data: bytes, cells_file: bytes | None) -> tuple[dict, dict[str, bytes]]:
        """`cells_file` is the NCER file that goes with the picture, if there is one."""
        if len(data) < 0x18:
            raise DataError(f"{self.name}: too short")
        h, w, fmt, mapping, char_fmt, size, offset = struct.unpack_from("<HHIIIII", data, 0)
        if fmt not in FORMATS or offset != 0x18 or 0x18 + size != len(data) or char_fmt & ~0x1FF:
            raise DataError(f"{self.name}: a block this tool does not lay out")
        bits = FORMATS[fmt]
        bitmap = char_fmt & 0xFF == 1
        pixels = unpack(data[0x18:], bits)
        doc = {"format": self.name, "height": h, "width": w, "bits": bits, "mapping": mapping,
               "bitmap": bitmap, "vram_transfer": bool(char_fmt >> 8 & 1)}
        has_size = h != NO_SIZE and w != NO_SIZE
        if cells_file and bitmap and not has_size:
            sizes = sprites.sizes_in(cells_file, data[0x18:], bits, mapping)
            if sizes:
                return self.decode_sprites(doc, pixels, sizes)
        count = len(pixels) // 64
        if has_size and w * h * 64 == len(pixels):
            cols, rows = w, h
        else:
            cols = min(COLUMNS, max(count, 1))
            rows = -(-count // cols)
            doc["characters"] = count
        if len(pixels) % 64:
            raise DataError(f"{self.name}: pixels that are not whole characters")
        doc["picture"] = "chars.png"
        image = layout(pixels, cols, rows, bitmap and "characters" not in doc)
        return doc, {"chars.png": png.write(cols * 8, rows * 8, image, bits, png.grey_ramp(1 << bits),
                                            transparent=0)}

    def decode_sprites(self, doc: dict, pixels: bytes, sizes: list[str]) -> tuple[dict, dict[str, bytes]]:
        bits, unit = doc["bits"], sprites.UNITS[doc["mapping"]]
        picture_width, picture_height, boxes = sprites.places(sizes)
        image = bytearray(picture_width * picture_height)
        at = 0
        for x, y, width, height in boxes:
            start = at * 8 // bits
            for row in range(height):
                to = (y + row) * picture_width + x
                image[to:to + width] = pixels[start + row * width:start + (row + 1) * width]
            at = sprites.padded(at + width * height * bits // 8, unit)
        doc["picture"] = "chars.png"
        doc["sprites"] = [Note(size, f"{x}, {y}") for size, (x, y, _, _) in zip(sizes, boxes)]
        return doc, {"chars.png": png.write(picture_width, picture_height, image, bits, png.grey_ramp(1 << bits),
                                            transparent=0)}

    def encode_sprites(self, doc: dict, name: str, picture_width: int, picture_height: int, image: bytes) -> bytes:
        bits, unit = doc["bits"], sprites.UNITS.get(doc.get("mapping"))
        if unit is None:
            raise DataError(f"mapping: one of {', '.join(map(str, sprites.UNITS))} for a picture with `sprites:`")
        width, height, boxes = sprites.places(items_of(doc, "sprites"))
        if (picture_width, picture_height) != (width, height):
            raise DataError(f"{name}: {picture_width}x{picture_height}; its sprites need {width}x{height}")
        outside = bytearray(image)
        out = bytearray()
        for x, y, width, height in boxes:
            sprite = bytearray()
            for row in range(y, y + height):
                start = row * picture_width + x
                sprite += image[start:start + width]
                outside[start:start + width] = bytes(width)
            out += pack(sprite, bits)
            out = out.ljust(sprites.padded(len(out), unit), bytes([sprites.PADDING]))
        if any(outside):
            at = next(i for i, value in enumerate(outside) if value)
            raise DataError(f"{name}: the pixel at {at % picture_width}, {at // picture_width} is outside every sprite")
        return bytes(out)

    def encode(self, doc, files):
        bits = doc.get("bits")
        if bits not in (4, 8):
            raise DataError("bits: 4 or 8")
        h, w = doc.get("height"), doc.get("width")
        name = doc.get("picture")
        if name not in files:
            raise DataError(f"picture: no file {name!r}")
        pw, ph, image, _pal = png.read(files[name], name)
        if any(v >> bits for v in image):
            raise DataError(f"{name}: a pixel uses a palette index above {(1 << bits) - 1}")
        bitmap = bool(doc.get("bitmap"))
        if "sprites" in doc:
            return self.block(doc, self.encode_sprites(doc, name, pw, ph, image))
        if "characters" in doc:
            count = doc["characters"]
            cols = min(COLUMNS, max(count, 1))
            if pw != cols * 8 or ph < -(-count // cols) * 8:
                raise DataError(f"{name}: {pw}x{ph}; {count} characters need {cols * 8} pixels wide")
        else:
            if (pw, ph) != (w * 8, h * 8):
                raise DataError(f"{name}: {pw}x{ph}, the block says {w * 8}x{h * 8}")
            cols, count = w, w * h
        pixels = unlayout(image, pw // 8, ph // 8, bitmap and "characters" not in doc)[:count * 64]
        return self.block(doc, pack(pixels, bits))

    def block(self, doc: dict, raw: bytes) -> bytes:
        fmt = {v: k for k, v in FORMATS.items()}[doc["bits"]]
        char_fmt = int(bool(doc.get("bitmap"))) | int(bool(doc.get("vram_transfer"))) << 8
        return struct.pack("<HHIIIII", doc.get("height"), doc.get("width"), fmt, int(doc.get("mapping", 0)), char_fmt,
                           len(raw), 0x18) + raw


def unpack(raw: bytes, bits: int) -> bytes:
    if bits == 8:
        return raw
    out = bytearray()
    for b in raw:
        out.append(b & 0xF)
        out.append(b >> 4)
    return bytes(out)


def pack(pixels: bytes, bits: int) -> bytes:
    if bits == 8:
        return bytes(pixels)
    return bytes(pixels[i] | pixels[i + 1] << 4 for i in range(0, len(pixels), 2))


def layout(pixels: bytes, cols: int, rows: int, bitmap: bool) -> bytearray:
    """The picture (cols x rows characters) of `pixels`, characters one after another or a bitmap's rows."""
    width = cols * 8
    image = bytearray(width * rows * 8)
    if bitmap:
        image[:len(pixels)] = pixels
        return image
    for c in range(len(pixels) // 64):
        ox, oy = c % cols * 8, c // cols * 8
        for y in range(8):
            image[(oy + y) * width + ox:(oy + y) * width + ox + 8] = pixels[c * 64 + y * 8:c * 64 + y * 8 + 8]
    return image


def unlayout(image: bytes, cols: int, rows: int, bitmap: bool) -> bytes:
    if bitmap:
        return bytes(image)
    width = cols * 8
    out = bytearray()
    for c in range(cols * rows):
        ox, oy = c % cols * 8, c // cols * 8
        for y in range(8):
            out += image[(oy + y) * width + ox:(oy + y) * width + ox + 8]
    return bytes(out)


class PaletteBlock(Codec):
    name = "nitro_palette"
    page = "nitro_2d"
    title = "Palette: the colors"

    def decode(self, data):
        if len(data) < 0x10:
            raise DataError(f"{self.name}: too short")
        fmt, extended, size, offset = struct.unpack_from("<IIII", data, 0)
        if offset != 0x10 or len(data) % 2 or extended > 1:
            raise DataError(f"{self.name}: a block this tool does not lay out")
        return {"format": self.name, "bits": FORMATS.get(fmt, fmt), "extended": bool(extended), "size": size,
                "colors": colors(data[0x10:])}, {}

    def encode(self, doc, files):
        bits = doc.get("bits")
        fmt = {v: k for k, v in FORMATS.items()}.get(bits, bits)
        if not isinstance(fmt, int):
            raise DataError("bits: 4 or 8")
        return struct.pack("<IIII", fmt, bool(doc.get("extended")), int(doc.get("size", 0)), 0x10) + \
            color_bytes(items_of(doc, "colors"), "colors")


# --- Graphics with no NITRO header: the console archives' .kncg / .knsc / .knch, the Wi-Fi utility's .ncg / .nsc

class RawCharacters(Codec):
    """Characters with no header (a console archive's .kncg, the Wi-Fi utility's .ncg; a .knch file's after its
    12 bytes): 8x8 characters one after another, 4 bits a pixel (the game sets every background up as 16
    colors, GX_BG_COLORMODE_16, and types the files GXCharFmt16). They decode to an indexed PNG of 32 characters
    a row (`chars.png`), the colors grays (they are in the .kncl / .ncl beside it)."""

    name = "chars"
    page = "nitro_2d"
    media = True
    title = "Characters with no header: a picture"
    KNCH = b"KnCH"

    def decode(self, data):
        doc = {"format": self.name}
        if data[:4] == self.KNCH:
            size, at, length = struct.unpack_from("<IHH", data, 4)
            if size != len(data) - 4 or at != 8 or 12 + length != len(data):
                raise DataError(f"{self.name}: a .knch file this tool does not lay out")
            doc["knch"] = True
            data = data[12:]
        if not data or len(data) % 32:
            raise DataError(f"{self.name}: not whole 4-bit characters")
        count = len(data) // 32
        cols = min(COLUMNS, count)
        rows = -(-count // cols)
        doc |= {"bits": 4, "characters": count, "picture": "chars.png"}
        image = layout(unpack(data, 4), cols, rows, False)
        return doc, {"chars.png": png.write(cols * 8, rows * 8, image, 4, png.grey_ramp(16), transparent=0)}

    def encode(self, doc, files):
        bits, count, name = doc.get("bits"), doc.get("characters"), doc.get("picture")
        if bits not in (4, 8) or not isinstance(count, int) or count < 1:
            raise DataError("bits: 4 or 8; characters: how many")
        if name not in files:
            raise DataError(f"picture: no file {name!r}")
        pw, ph, image, _pal = png.read(files[name], name)
        cols = min(COLUMNS, count)
        if pw != cols * 8 or ph < -(-count // cols) * 8:
            raise DataError(f"{name}: {pw}x{ph}; {count} characters need {cols * 8} pixels wide")
        if any(v >> bits for v in image):
            raise DataError(f"{name}: a pixel uses a palette index above {(1 << bits) - 1}")
        raw = pack(unlayout(image, pw // 8, ph // 8, False)[:count * 64], bits)
        if doc.get("knch"):
            raw = self.KNCH + struct.pack("<IHH", len(raw) + 8, 8, len(raw)) + raw
        return raw


class Screen(Codec):
    """A text background's screen with no header (a console archive's .knsc, the Wi-Fi utility's .nsc):
    GXScrFmtText entries, u16 each: bits 0-9 the character, 10 flipped across, 11 flipped up and down, 12-15 the
    palette. Decoded, each entry is `<character>/<palette>` and `h`, `v` for the flips, 32 entries a line (a
    screen is 32 characters wide)."""

    name = "screen"
    page = "nitro_2d"
    title = "Background screen: the characters, flips and palettes"

    def decode(self, data):
        if not data or len(data) % 2:
            raise DataError(f"{self.name}: not whole entries")
        words = [entry_text(e) for (e,) in struct.iter_unpack("<H", data)]
        return {"format": self.name, "rows": [" ".join(words[i:i + 32]) for i in range(0, len(words), 32)]}, {}

    def encode(self, doc, files):
        out = bytearray()
        for i, row in enumerate(items_of(doc, "rows")):
            for word in str(row).split():
                out += struct.pack("<H", entry_value(word, f"rows[{i}]"))
        return bytes(out)


def entry_text(e: int) -> str:
    return f"{e & 0x3FF}/{e >> 12}" + ("h" if e >> 10 & 1 else "") + ("v" if e >> 11 & 1 else "")


def entry_value(word: str, where: str) -> int:
    body = word.rstrip("hv")
    flips = word[len(body):]
    tile, sep, pal = body.partition("/")
    if not (sep and tile.isdigit() and pal.isdigit()) or int(tile) > 0x3FF or int(pal) > 15 or \
            len(set(flips)) != len(flips):
        raise DataError(f"{where}: {word!r}; an entry is <character 0..1023>/<palette 0..15>, then h, v to flip")
    return int(tile) | ("h" in flips) << 10 | ("v" in flips) << 11 | int(pal) << 12


class Labels(Codec):
    """A cell or animation file's label block (LBAL, NNSG2dCellDataBank's / NNSG2dAnimBankData's names, as the
    converter wrote them): a u32 offset a name (from the first name's start), then the names, each ending in a
    zero byte; no padding. The names decode to a YAML list, the n-th the n-th cell's or animation's."""

    name = "labels"
    page = "nitro_2d"
    title = "Labels: the cells' or animations' names"

    def decode(self, data):
        for count in range(1, len(data) // 4 + 1):
            offsets = struct.unpack_from(f"<{count}I", data, 0)
            names, at = [], 4 * count
            for o in offsets:
                end = data.find(b"\0", at)
                if o != at - 4 * count or end < 0:
                    break
                names.append(data[at:end])
                at = end + 1
            else:
                if at == len(data):
                    try:
                        return {"format": self.name, "names": [n.decode("ascii") for n in names]}, {}
                    except UnicodeDecodeError as e:
                        raise DataError(f"{self.name}: a name that is not ASCII") from e
        raise DataError(f"{self.name}: a block this tool does not lay out")

    def encode(self, doc, files):
        names = [str(n).encode("ascii", "replace") for n in items_of(doc, "names")]
        if not names or any(b"\0" in n for n in names):
            raise DataError("names: at least one, none with a zero byte")
        offsets, at = [], 0
        for n in names:
            offsets.append(at)
            at += len(n) + 1
        return struct.pack(f"<{len(names)}I", *offsets) + b"".join(n + b"\0" for n in names)


# --- NITRO-CHARACTER's character file (NCCG): the blocks of the `.ncg` work files some console archives carry

NC_MODES = {0: 4, 1: 8}  # the CHAR block's color mode -> bits a pixel (16 colors, 256 colors)


class NcCharacters(Codec):
    """An NCCG file's character block (CHAR): u32 width, u32 height (in 8x8 characters), u32 color mode (0: 16
    colors, 4 bits a pixel; 1: 256 colors), then the characters one after another, a picture width x height
    characters. The pixels decode to an indexed PNG (`chars.png`, grays: the file's colors are in the palette its
    LINK block names)."""

    name = "nc_char"
    page = "nitro_2d"
    media = True
    title = "NITRO-CHARACTER characters: the pixels as a picture"

    def decode(self, data):
        if len(data) < 12:
            raise DataError(f"{self.name}: too short")
        w, h, mode = struct.unpack_from("<III", data, 0)
        if mode not in NC_MODES or 12 + w * h * 8 * NC_MODES[mode] != len(data):
            raise DataError(f"{self.name}: a block this tool does not lay out")
        bits = NC_MODES[mode]
        image = layout(unpack(data[12:], bits), w, h, False)
        return {"format": self.name, "width": w, "height": h, "bits": bits, "picture": "chars.png"}, \
            {"chars.png": png.write(w * 8, h * 8, image, bits, png.grey_ramp(1 << bits), transparent=0)}

    def encode(self, doc, files):
        bits, w, h, name = doc.get("bits"), doc.get("width"), doc.get("height"), doc.get("picture")
        if bits not in (4, 8) or not all(isinstance(v, int) and v > 0 for v in (w, h)):
            raise DataError("bits: 4 or 8; width, height: the picture's size in characters")
        if name not in files:
            raise DataError(f"picture: no file {name!r}")
        pw, ph, image, _pal = png.read(files[name], name)
        if (pw, ph) != (w * 8, h * 8):
            raise DataError(f"{name}: {pw}x{ph}, the block says {w * 8}x{h * 8}")
        if any(v >> bits for v in image):
            raise DataError(f"{name}: a pixel uses a palette index above {(1 << bits) - 1}")
        mode = {v: k for k, v in NC_MODES.items()}[bits]
        return struct.pack("<III", w, h, mode) + pack(unlayout(image, w, h, False), bits)


class NcAttributes(Codec):
    """An NCCG file's attribute block (ATTR): u32 width, u32 height (in characters), then a byte a character, row by
    row: the palette number NITRO-CHARACTER shows it with. Decoded, a line of numbers a row."""

    name = "nc_attr"
    page = "nitro_2d"
    title = "NITRO-CHARACTER attributes: each character's palette"

    def decode(self, data):
        if len(data) < 8:
            raise DataError(f"{self.name}: too short")
        w, h = struct.unpack_from("<II", data, 0)
        if not w or 8 + w * h != len(data):
            raise DataError(f"{self.name}: a block this tool does not lay out")
        cells = data[8:]
        return {"format": self.name, "width": w, "height": h,
                "rows": [" ".join(str(v) for v in cells[r * w:(r + 1) * w]) for r in range(h)]}, {}

    def encode(self, doc, files):
        w, h = doc.get("width"), doc.get("height")
        rows = [str(r).split() for r in items_of(doc, "rows")]
        if not isinstance(w, int) or not isinstance(h, int) or len(rows) != h or any(len(r) != w for r in rows):
            raise DataError("rows: `height` lines of `width` numbers")
        try:
            cells = bytes(int(v) for r in rows for v in r)
        except ValueError as e:
            raise DataError(f"rows: numbers 0..255 ({e})") from e
        return struct.pack("<II", w, h) + cells


class NcText(Codec):
    """An NCCG file's text blocks: LINK (the palette file NITRO-CHARACTER shows the characters with, a Windows path)
    and CMNT (the file's comment): the text, a zero byte, zeros to a 4-byte boundary."""

    name = "nc_text"
    page = "nitro_2d"
    title = "NITRO-CHARACTER text: the linked palette or the comment"

    def decode(self, data):
        end = data.find(b"\0")
        text = data[:end] if end >= 0 else b""
        try:
            value = text.decode("ascii")
        except UnicodeDecodeError as e:
            raise DataError(f"{self.name}: text that is not ASCII") from e
        if end < 0 or self.pad(text) != data:
            raise DataError(f"{self.name}: a block this tool does not lay out")
        return {"format": self.name, "text": value}, {}

    @staticmethod
    def pad(text: bytes) -> bytes:
        return text + bytes(4 - len(text) % 4)

    def encode(self, doc, files):
        text = doc.get("text", "")
        if not isinstance(text, str) or "\0" in text:
            raise DataError("text: a line of ASCII")
        return self.pad(text.encode("ascii", "replace"))
