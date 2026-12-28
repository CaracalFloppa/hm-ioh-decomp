"""The Wi-Fi setup utility's message files and fonts (dwc/utility.bin's msg/; src/lib/wifi/setup/message.c and
font.c read them):

    *.bmg   messages (BMG, MESGbmg1): a 0x20-byte header, an INF1 block (the messages' offsets) and a DAT1 block
            (the texts, UTF-16)
    *.NFTR  fonts (NitroSystem's font resource, RTFN): font info, the glyphs, their widths, the code maps

Both decode to YAML (the messages as text, the font's widths and code maps as fields) and, for a font, its glyphs
as a picture; the build lays the file out again and computes every size, offset and pointer."""

from __future__ import annotations

import struct

from kiloflop.codecs import png
from kiloflop.codecs.base import Codec, DataError, items_of
from kiloflop.codecs.yamlout import Note, strip_notes

BLOCK_ALIGN = 32  # a BMG file's blocks each end at a multiple of 32 bytes


class Bmg(Codec):
    """A BMG message file (message.c: DWCi_MSGlRead, DWCi_MSGlGet):

        0x00  char magic[8]    "MESGbmg1"
        0x08  u32 size         the file's
        0x0C  u32 blocks       2
        0x10  u8 encoding      2: UTF-16
        0x11  zeros to 0x20
        INF1  MessageBlockHeader {u32 kind, u32 size}, u16 num, u16 size (4: an entry's), u16 fileId, u8 color,
              u8 reserved, then a u32 offset into DAT1's text a message (MessageEntry::textOffset); zeros to a
              32-byte boundary
        DAT1  MessageBlockHeader, then the texts: an empty one at offset 0, each message's in order, each ending in
              a zero character (UTF-16); zeros to a 32-byte boundary

    Decoded, the messages are a list of texts (`\\n` a line break), the n-th the message the utility asks for by
    id n; the header's numbers stay fields."""

    name = "bmg"
    page = "utility"
    title = "Messages (BMG): the texts"
    MAGIC = b"MESGbmg1"

    def decode(self, data):
        if data[:8] != self.MAGIC or len(data) < 0x20:
            raise DataError(f"{self.name}: no MESGbmg1 magic")
        size, blocks, encoding = struct.unpack_from("<IIB", data, 8)
        if size != len(data) or blocks != 2 or encoding != 2 or data[0x11:0x20].strip(b"\0"):
            raise DataError(f"{self.name}: a header this tool does not lay out")
        kind, inf_size, num, entry_size, group, color, reserved = struct.unpack_from("<4sIHHHBB", data, 0x20)
        if kind != b"INF1" or entry_size != 4:
            raise DataError(f"{self.name}: no INF1 block of 4-byte entries")
        offsets = struct.unpack_from(f"<{num}I", data, 0x30)
        dat_at = 0x20 + inf_size
        dkind, dat_size = struct.unpack_from("<4sI", data, dat_at)
        if dkind != b"DAT1" or dat_at + dat_size != len(data):
            raise DataError(f"{self.name}: no DAT1 block at the file's end")
        text = data[dat_at + 8:dat_at + dat_size]
        messages, at = [], 2
        for i, o in enumerate(offsets):
            end = o
            while end + 1 < len(text) and text[end:end + 2] != b"\0\0":
                end += 2
            if o != at or end + 1 >= len(text):
                raise DataError(f"{self.name}: message {i}'s text is not the next one")
            try:
                messages.append(Note(text[o:end].decode("utf-16-le"), str(i)))
            except UnicodeDecodeError as e:
                raise DataError(f"{self.name}: message {i} is not UTF-16") from e
            at = end + 2
        doc = {"format": self.name, "group": group, "color": color, "reserved": reserved, "messages": messages}
        if self.encode(strip_notes(doc), {}) != data:
            raise DataError(f"{self.name}: a file this tool does not lay out")
        return doc, {}

    def encode(self, doc, files):
        texts = items_of(doc, "messages")
        body, offsets = bytearray(b"\0\0"), []
        for i, t in enumerate(texts):
            if not isinstance(t, str) or "\0" in t:
                raise DataError(f"messages[{i}]: a text with no zero character")
            offsets.append(len(body))
            body += t.encode("utf-16-le") + b"\0\0"
        inf = bmg_block(struct.pack("<HHHBB", len(offsets), 4, int(doc.get("group", 0)), int(doc.get("color", 0)),
                                    int(doc.get("reserved", 0))) + struct.pack(f"<{len(offsets)}I", *offsets))
        dat = bmg_block(bytes(body))
        out = bytearray(self.MAGIC + struct.pack("<IIB", 0, 2, 2)).ljust(0x20, b"\0")
        out += b"INF1" + struct.pack("<I", 8 + len(inf)) + inf
        out += b"DAT1" + struct.pack("<I", 8 + len(dat)) + dat
        struct.pack_into("<I", out, 8, len(out))
        return bytes(out)


def bmg_block(body: bytes) -> bytes:
    """A BMG block's body padded with zeros so the block (with its 8-byte head) ends at a multiple of 32."""
    return body + bytes(-(8 + len(body)) % BLOCK_ALIGN)


# --- NFTR -------------------------------------------------------------------------------------------------------

MAP_DIRECT, MAP_TABLE, MAP_SCAN = 0, 1, 2
NO_GLYPH = 0xFFFF
GLYPHS_PER_ROW = 16


class Nftr(Codec):
    """A NitroSystem font (NNSG2dFont, `RTFN`; font.c hands it to NNS_G2dFontInitUTF16): the NITRO file header (16
    bytes, version 1.0), then

        FINF  u8 fontType, u8 linefeed, u16 alterCharIndex, {s8 left, u8 glyphWidth, s8 charWidth} defaultWidth,
              u8 encoding, u32 pGlyph, u32 pWidth, u32 pMap (each a block's data, from the file's start)
        CGLP  u8 cellWidth, u8 cellHeight, u16 cellSize, s8 baselinePos, u8 maxCharWidth, u8 bpp, u8 flags, then the
              glyphs, cellSize bytes each: cellWidth x cellHeight pixels row by row, `bpp` bits each, the first
              pixel in a byte's high bits
        CWDH  u16 indexBegin, u16 indexEnd, u32 pNext (0), then {left, glyphWidth, charWidth} a glyph
        CMAP  (one or more) u16 ccodeBegin, u16 ccodeEnd, u16 mappingMethod, u16 reserved, u32 pNext (the next map, 0
              for the last), then the map: direct (0) the first code's glyph (u16); table (1) a u16 glyph a code
              (0xFFFF none); scan (2) u16 num, then {u16 code, u16 glyph} pairs

    each block padded with zeros to a 4-byte boundary. Decoded, the glyphs are a picture (16 a row, the palette's
    indexes as grays), the widths a [left, glyph, char] row a glyph and the maps their codes; the build lays the
    blocks out again and computes the pointers."""

    name = "nftr"
    page = "utility"
    title = "Font (NFTR): the glyphs as a picture, widths and code maps"
    media = True
    SIGNATURE = b"RTFN"

    def decode(self, data):
        if data[:4] != self.SIGNATURE or len(data) < 16:
            raise DataError(f"{self.name}: no RTFN signature")
        _sig, bom, version, size, head, count = struct.unpack_from("<4sHHIHH", data, 0)
        if bom != 0xFEFF or size != len(data) or head != 16:
            raise DataError(f"{self.name}: a header this tool does not lay out")
        blocks, at = [], 16
        for _ in range(count):
            kind, bsize = struct.unpack_from("<4sI", data, at)
            blocks.append((kind, data[at + 8:at + bsize]))
            at += bsize
        kinds = [k for k, _b in blocks]
        if kinds[:3] != [b"FNIF", b"PLGC", b"HDWC"] or any(k != b"PAMC" for k in kinds[3:]) or at != len(data):
            raise DataError(f"{self.name}: blocks this tool does not lay out ({kinds})")
        ftype, linefeed, alter, left, gwidth, cwidth, encoding = struct.unpack_from("<BBHbBbB", blocks[0][1], 0)
        cw, ch, cell_size, baseline, max_width, bpp, flags = struct.unpack_from("<BBHbBBB", blocks[1][1], 0)
        glyph_bytes = blocks[1][1][8:]
        begin, end, nxt = struct.unpack_from("<HHI", blocks[2][1], 0)
        n = end + 1
        if bpp not in (1, 2, 4, 8) or cell_size != (cw * ch * bpp + 7) // 8 or begin != 0 or nxt or \
                len(glyph_bytes) < n * cell_size:
            raise DataError(f"{self.name}: glyphs and widths this tool does not lay out")
        widths = [Note(list(struct.unpack_from("<bBb", blocks[2][1], 8 + 3 * i)), str(i)) for i in range(n)]
        maps = []
        for _k, b in blocks[3:]:
            first, last, method, reserved = struct.unpack_from("<HHHH", b, 0)
            if reserved:
                raise DataError(f"{self.name}: a map with a reserved field set")
            if method == MAP_DIRECT:
                maps.append({"first": first, "last": last, "glyph": struct.unpack_from("<H", b, 12)[0]})
            elif method == MAP_TABLE:
                maps.append({"first": first, "last": last,
                             "glyphs": [None if g == NO_GLYPH else g
                                        for g in struct.unpack_from(f"<{last - first + 1}H", b, 12)]})
            elif method == MAP_SCAN:
                num = struct.unpack_from("<H", b, 12)[0]
                maps.append({"first": first, "last": last,
                             "pairs": [list(struct.unpack_from("<HH", b, 14 + 4 * i)) for i in range(num)]})
            else:
                raise DataError(f"{self.name}: map method {method}")
        pixels, rows = glyph_picture(glyph_bytes[:n * cell_size], n, cw, ch, bpp)
        doc = {"format": self.name, "version": version, "font_type": ftype, "linefeed": linefeed,
               "alter_char": alter, "default_width": [left, gwidth, cwidth], "encoding": encoding,
               "cell": {"width": cw, "height": ch, "baseline": baseline, "max_width": max_width, "bpp": bpp,
                        "flags": flags},
               "glyphs": n, "picture": "glyphs.png", "widths": widths, "maps": maps}
        files = {"glyphs.png": png.write(GLYPHS_PER_ROW * cw, rows * ch, pixels, bpp, png.grey_ramp(1 << bpp))}
        if self.encode(strip_notes(doc), files) != data:
            raise DataError(f"{self.name}: a file this tool does not lay out")
        return doc, files

    def encode(self, doc, files):
        cell = doc.get("cell")
        if not isinstance(cell, dict):
            raise DataError("cell: the glyph cell's width, height, baseline, max_width, bpp, flags")
        cw, ch, bpp, n = cell.get("width"), cell.get("height"), cell.get("bpp"), doc.get("glyphs")
        if bpp not in (1, 2, 4, 8) or not all(isinstance(v, int) and v > 0 for v in (cw, ch, n)):
            raise DataError("cell.width, cell.height, glyphs: positive; cell.bpp: 1, 2, 4 or 8")
        cell_size = (cw * ch * bpp + 7) // 8
        glyphs = glyph_data(files, doc.get("picture"), n, cw, ch, bpp)
        widths = items_of(doc, "widths")
        if len(widths) != n:
            raise DataError(f"widths: {len(widths)} rows for {n} glyphs")
        width_bytes = bytearray(struct.pack("<HHI", 0, n - 1, 0))
        for i, w in enumerate(widths):
            if not (isinstance(w, list) and len(w) == 3):
                raise DataError(f"widths[{i}]: [left, glyph width, char width]")
            width_bytes += struct.pack("<bBb", *w)
        left, gwidth, cwidth = doc.get("default_width", [0, 0, 0])
        cglp = struct.pack("<BBHbBBB", cw, ch, cell_size, int(cell.get("baseline", 0)),
                           int(cell.get("max_width", 0)), bpp, int(cell.get("flags", 0))) + glyphs
        maps = []
        for i, m in enumerate(items_of(doc, "maps")):
            if not isinstance(m, dict):
                raise DataError(f"maps[{i}]: first, last and glyph / glyphs / pairs")
            first, last = int(m.get("first", 0)), int(m.get("last", 0))
            if "glyph" in m:
                body = struct.pack("<HH", MAP_DIRECT, 0) + struct.pack("<I", 0) + struct.pack("<H", m["glyph"])
            elif "glyphs" in m:
                table = [NO_GLYPH if g is None else g for g in m["glyphs"]]
                if len(table) != last - first + 1:
                    raise DataError(f"maps[{i}].glyphs: one a code from first to last")
                body = struct.pack("<HHI", MAP_TABLE, 0, 0) + struct.pack(f"<{len(table)}H", *table)
            elif "pairs" in m:
                body = struct.pack("<HHI", MAP_SCAN, 0, 0) + struct.pack("<H", len(m["pairs"])) + \
                    b"".join(struct.pack("<HH", *p) for p in m["pairs"])
            else:
                raise DataError(f"maps[{i}]: glyph (direct), glyphs (a table) or pairs (a scan)")
            maps.append(bytearray(struct.pack("<HH", first, last) + body))
        finf_at = 16
        cglp_at = finf_at + 28
        cwdh_at = cglp_at + 8 + len(pad4(cglp))
        map_at = [cwdh_at + 8 + len(pad4(bytes(width_bytes)))]
        for m in maps[:-1]:
            map_at.append(map_at[-1] + 8 + len(pad4(bytes(m))))
        for i, m in enumerate(maps):
            struct.pack_into("<I", m, 8, map_at[i + 1] + 8 if i + 1 < len(maps) else 0)
        finf = struct.pack("<BBHbBbB", int(doc.get("font_type", 0)), int(doc.get("linefeed", 0)),
                           int(doc.get("alter_char", 0)), left, gwidth, cwidth, int(doc.get("encoding", 0))) + \
            struct.pack("<III", cglp_at + 8, cwdh_at + 8, map_at[0] + 8 if maps else 0)
        body = block(b"FNIF", finf) + block(b"PLGC", cglp) + block(b"HDWC", bytes(width_bytes)) + \
            b"".join(block(b"PAMC", bytes(m)) for m in maps)
        head = struct.pack("<4sHHIHH", self.SIGNATURE, 0xFEFF, int(doc.get("version", 0x100)), 16 + len(body), 16,
                           3 + len(maps))
        return head + body


def pad4(data: bytes) -> bytes:
    return data + bytes(-len(data) % 4)


def block(kind: bytes, body: bytes) -> bytes:
    body = pad4(body)
    return kind + struct.pack("<I", 8 + len(body)) + body


def glyph_picture(raw: bytes, n: int, cw: int, ch: int, bpp: int) -> tuple[bytearray, int]:
    rows = -(-n // GLYPHS_PER_ROW)
    width = GLYPHS_PER_ROW * cw
    pixels = bytearray(width * rows * ch)
    size = (cw * ch * bpp + 7) // 8
    for g in range(n):
        bits = int.from_bytes(raw[g * size:(g + 1) * size], "big")
        total = size * 8
        ox, oy = g % GLYPHS_PER_ROW * cw, g // GLYPHS_PER_ROW * ch
        for p in range(cw * ch):
            v = bits >> (total - (p + 1) * bpp) & ((1 << bpp) - 1)
            pixels[(oy + p // cw) * width + ox + p % cw] = v
    return pixels, rows


def glyph_data(files, name, n: int, cw: int, ch: int, bpp: int) -> bytes:
    if name not in files:
        raise DataError(f"picture: no file {name!r}")
    w, h, pixels, _pal = png.read(files[name], name)
    rows = -(-n // GLYPHS_PER_ROW)
    if w != GLYPHS_PER_ROW * cw or h < rows * ch:
        raise DataError(f"{name}: {w}x{h}; {n} glyphs need {GLYPHS_PER_ROW * cw}x{rows * ch}")
    if any(v >> bpp for v in pixels):
        raise DataError(f"{name}: a pixel uses a palette index above {(1 << bpp) - 1}")
    size = (cw * ch * bpp + 7) // 8
    out = bytearray()
    for g in range(n):
        ox, oy = g % GLYPHS_PER_ROW * cw, g // GLYPHS_PER_ROW * ch
        bits = 0
        for p in range(cw * ch):
            bits = bits << bpp | pixels[(oy + p // cw) * w + ox + p % cw]
        out += (bits << (size * 8 - cw * ch * bpp)).to_bytes(size, "big")
    return bytes(out)
