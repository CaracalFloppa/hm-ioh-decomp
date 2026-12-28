"""The blocks of the 2D NITRO files that put pictures together and animate them (NitroSystem
nnsys/g2d/fmt/g2d_Cell_data.h, g2d_Anim_data.h, g2d_Character_data.h; the game hands them to src/lib/nns/g2d): an
NCER file's cell bank (KBEC), an NANR file's animation bank (KNBA), and the small blocks beside them (TXEU, SOPC,
PMCP). romdata.containers' NITRO codec writes each block as a file (`0_KBEC.bin`); these decode it in turn. The
pointers of the structs are offsets in the file (the library turns them into addresses when it loads the file).

Cell bank (NNSG2dCellDataBank, after the block header):
    0x00  u16 numCells, u16 cellBankAttr (bit 0: each cell has a bounding rectangle)
    0x04  u32 the cells' offset (0x18)       0x08  u32 mappingMode (how the characters map into VRAM)
    0x0C  u32 the VRAM transfer data's offset, or 0    0x10  u32 string bank (0)    0x14  u32 extended data (0)
    0x18  the cells (NNSG2dCellData): u16 numOAMAttrs, u16 cellAttr, u32 the first OAM's offset in the OAM array;
          with bit 0 of cellBankAttr also s16 maxX, maxY, minX, minY (NNSG2dCellBoundingRectS16)
          then the OAM attributes, 6 bytes each (u16 attr0, attr1, attr2), every cell's in cell order
          then zeros to a 4-byte boundary, then the VRAM transfer data: u32 szByteMax, u32 the array's offset (from
          szByteMax: 8), a {u32 srcDataOffset, u32 szByte} a cell
    cellAttr: bits 0-5 the bounding circle's radius / 4, bit 8 flip H, 9 flip V, 10 flip HV, 11 has a rectangle.

Each cell decodes to its radius, flags and OAM list; an OAM to its position (x, y from the cell's center), size in
pixels (its shape and size bits), character name, palette and, when set, priority, flips, the affine parameter,
double size, hidden, mode, mosaic and 256 colors (GBATEK's OAM attributes). An OAM whose bits do not decode that
way stays its three words (`attr`).

Animation bank (NNSG2dAnimBankData, after the block header):
    0x00  u16 numSequences, u16 numTotalFrames
    0x04  u32 the sequences' offset (0x18), u32 the frames' offset, u32 the contents' offset, u32 string bank (0),
          u32 extended data (0)
    0x18  the sequences (NNSG2dAnimSequenceData): u16 numFrames, u16 loopStartFrameIdx, u32 animType (the type in
          the high half: 1 cell; the element in the low byte: 0 index, 1 index + SRT, 2 index + T),
          u32 playMode (1 forward, 2 forward loop, 3 reverse, 4 reverse loop), u32 its frames' offset
          then the frames (NNSG2dAnimFrameData), every sequence's in order: u32 the content's offset, u16 frames
          (how long it shows, in video frames), u16 pad16
          then the contents: u16 cell index (index); u16 index, u16 rotZ, fx32 sx, sy, s16 px, py (SRT);
          u16 index, u16 pad_, s16 px, py (T)
    The converter stores a content once and points every frame that shows the same at it. Three ways are used,
    which the decoded file names (`pool`): `file`, shared across the file and the contents padded to a 4-byte
    boundary at the end; `sequence`, shared within a sequence, each sequence's padded; `file_aligned`, shared across
    the file, each sequence's new contents padded. The padding is 0xCCCC.

Small blocks: TXEU (a user extension block: one u32, 0 or 1), SOPC (NNSG2dCharacterPosInfo: u16 srcPosX, srcPosY,
srcW, srcH), PMCP (NNSG2dPaletteCompressInfo: u16 numPalette, u16 pad16, u32 the table's offset (8), then a u16
palette number a palette). A block that does not decode that way stays its bytes as hex."""

from __future__ import annotations

import struct

from kiloflop.codecs.base import Codec, DataError, items_of
from kiloflop.codecs.yamlout import Note

HEAD = 0x18
SHAPES = {  # (shape, size) -> width x height in pixels (GBATEK: OBJ attribute 0 bits 14-15, attribute 1 bits 14-15)
    (0, 0): "8x8", (0, 1): "16x16", (0, 2): "32x32", (0, 3): "64x64",
    (1, 0): "16x8", (1, 1): "32x8", (1, 2): "32x16", (1, 3): "64x32",
    (2, 0): "8x16", (2, 1): "8x32", (2, 2): "16x32", (2, 3): "32x64",
}
SIZES = {v: k for k, v in SHAPES.items()}
MODES = ["normal", "blend", "window", "bitmap"]
CELL_FLAGS = {"flip_h": 8, "flip_v": 9, "flip_hv": 10}
HAS_RECT = 11


def signed(v: int, bits: int) -> int:
    return v - (1 << bits) if v >> (bits - 1) & 1 else v


def oam_decode(a0: int, a1: int, a2: int) -> dict:
    """An OAM's three attribute words as fields, or {attr: [...]} when they do not decode exactly."""
    affine = bool(a0 >> 8 & 1)
    shape, size = a0 >> 14, a1 >> 14
    if shape == 3 or (not affine and a1 >> 9 & 7):
        return {"attr": [a0, a1, a2]}
    oam = {"x": signed(a1 & 0x1FF, 9), "y": signed(a0 & 0xFF, 8), "size": SHAPES[shape, size],
           "char": a2 & 0x3FF, "palette": a2 >> 12}
    if a2 >> 10 & 3:
        oam["priority"] = a2 >> 10 & 3
    if affine:
        oam["affine"] = a1 >> 9 & 0x1F
        if a0 >> 9 & 1:
            oam["double_size"] = True
    else:
        if a0 >> 9 & 1:
            oam["hidden"] = True
        if a1 >> 12 & 1:
            oam["flip_h"] = True
        if a1 >> 13 & 1:
            oam["flip_v"] = True
    if a0 >> 10 & 3:
        oam["mode"] = MODES[a0 >> 10 & 3]
    if a0 >> 12 & 1:
        oam["mosaic"] = True
    if a0 >> 13 & 1:
        oam["colors"] = 256
    return oam


def oam_encode(oam, where: str) -> bytes:
    if not isinstance(oam, dict):
        raise DataError(f"{where}: an OAM's fields expected")
    if "attr" in oam:
        words = oam["attr"]
        if not (isinstance(words, list) and len(words) == 3 and all(isinstance(w, int) for w in words)):
            raise DataError(f"{where}.attr: three 16-bit words")
        return struct.pack("<3H", *(w & 0xFFFF for w in words))
    if oam.get("size") not in SIZES:
        raise DataError(f"{where}.size: one of {', '.join(SIZES)}")
    shape, size = SIZES[oam["size"]]
    x, y = int(oam.get("x", 0)), int(oam.get("y", 0))
    if not (-256 <= x < 256 and -128 <= y < 256):
        raise DataError(f"{where}: x is -256..255, y -128..255")
    mode = oam.get("mode", "normal")
    if mode not in MODES:
        raise DataError(f"{where}.mode: one of {', '.join(MODES)}")
    a0 = y & 0xFF | MODES.index(mode) << 10 | bool(oam.get("mosaic")) << 12 | \
        (oam.get("colors", 16) == 256) << 13 | shape << 14
    a1 = x & 0x1FF | size << 14
    if "affine" in oam:
        a0 |= 1 << 8 | bool(oam.get("double_size")) << 9
        a1 |= (int(oam["affine"]) & 0x1F) << 9
    else:
        a0 |= bool(oam.get("hidden")) << 9
        a1 |= bool(oam.get("flip_h")) << 12 | bool(oam.get("flip_v")) << 13
    char, palette, priority = int(oam.get("char", 0)), int(oam.get("palette", 0)), int(oam.get("priority", 0))
    if not (0 <= char < 1024 and 0 <= palette < 16 and 0 <= priority < 4):
        raise DataError(f"{where}: char is 0..1023, palette 0..15, priority 0..3")
    return struct.pack("<3H", a0, a1, char | priority << 10 | palette << 12)


class CellBank(Codec):
    name = "nitro_cells"
    page = "nitro_2d"
    title = "Cells: each cell's OAM list"

    def decode(self, data):
        if len(data) < HEAD:
            raise DataError(f"{self.name}: too short")
        n, bank_attr, cells_at, mapping, vram_at, strings, ext = struct.unpack_from("<HHIIIII", data, 0)
        if cells_at != HEAD or strings or ext or bank_attr & ~1:
            raise DataError(f"{self.name}: a block this tool does not lay out")
        rect = bool(bank_attr & 1)
        unit = 16 if rect else 8
        oams_at = HEAD + unit * n
        cells, total = [], 0
        for i in range(n):
            count, attr, first = struct.unpack_from("<HHI", data, HEAD + unit * i)
            if first != 6 * total or attr & ~0xF3F or bool(attr >> HAS_RECT & 1) != rect:
                raise DataError(f"{self.name}: cell {i} is not one this tool lays out")
            cell = {"radius": (attr & 0x3F) * 4}
            cell |= {k: True for k, b in CELL_FLAGS.items() if attr >> b & 1}
            if rect:
                cell["rect"] = list(struct.unpack_from("<4h", data, HEAD + unit * i + 8))
            cell["oams"] = [oam_decode(*struct.unpack_from("<3H", data, oams_at + 6 * (total + k)))
                            for k in range(count)]
            total += count
            cells.append(cell)
        doc = {"format": self.name, "mapping": mapping}
        if vram_at:
            max_size, array_at = struct.unpack_from("<II", data, vram_at)
            if array_at != 8:
                raise DataError(f"{self.name}: VRAM transfer data this tool does not lay out")
            doc["vram_max"] = max_size
            for i, cell in enumerate(cells):
                cell["vram"] = list(struct.unpack_from("<II", data, vram_at + 8 + 8 * i))
        doc["cells"] = [Note(c, str(i)) for i, c in enumerate(cells)]
        return doc, {}  # romdata.tree builds it again and compares

    def encode(self, doc, files):
        cells = items_of(doc, "cells")
        rect = any(isinstance(c, dict) and "rect" in c for c in cells)
        vram = "vram_max" in doc
        heads, oams = bytearray(), bytearray()
        for i, cell in enumerate(cells):
            where = f"cells[{i}]"
            if not isinstance(cell, dict):
                raise DataError(f"{where}: a cell's fields expected")
            radius = int(cell.get("radius", 0))
            if radius % 4 or not 0 <= radius < 256:
                raise DataError(f"{where}.radius: a multiple of 4, 0..252")
            attr = radius // 4 | rect << HAS_RECT
            for k, b in CELL_FLAGS.items():
                attr |= bool(cell.get(k)) << b
            items = cell.get("oams", [])
            if not isinstance(items, list):
                raise DataError(f"{where}.oams: a list")
            heads += struct.pack("<HHI", len(items), attr, len(oams))
            if rect:
                box = cell.get("rect")
                if not (isinstance(box, list) and len(box) == 4):
                    raise DataError(f"{where}.rect: [maxX, maxY, minX, minY] (every cell has one, or none)")
                heads += struct.pack("<4h", *box)
            for k, oam in enumerate(items):
                oams += oam_encode(oam, f"{where}.oams[{k}]")
        body = bytearray(heads + oams)
        body += bytes(-(HEAD + len(body)) % 4)
        vram_at = 0
        if vram:
            vram_at = HEAD + len(body)
            body += struct.pack("<II", int(doc["vram_max"]), 8)
            for i, cell in enumerate(cells):
                v = cell.get("vram")
                if not (isinstance(v, list) and len(v) == 2):
                    raise DataError(f"cells[{i}].vram: [source offset, size] (every cell has one)")
                body += struct.pack("<II", *v)
        head = struct.pack("<HHIIIII", len(cells), int(rect), HEAD, int(doc.get("mapping", 0)), vram_at, 0, 0)
        return head + bytes(body)


PLAY_MODES = {1: "forward", 2: "forward_loop", 3: "reverse", 4: "reverse_loop"}
PLAY_IDS = {v: k for k, v in PLAY_MODES.items()}
ELEMENTS = {0: "index", 1: "srt", 2: "t"}
ELEMENT_IDS = {v: k for k, v in ELEMENTS.items()}
UNITS = {0: 2, 1: 16, 2: 8}
POOLS = ("file", "sequence", "file_aligned")
FILLER = b"\xcc\xcc"
FRAME_PAD = 0xBEEF


def content_decode(kind: int, raw: bytes) -> dict:
    if kind == 0:
        return {"cell": struct.unpack("<H", raw)[0]}
    if kind == 1:
        cell, rot, sx, sy, px, py = struct.unpack("<HHiihh", raw)
        return {"cell": cell, "rotate": rot, "scale_x": sx, "scale_y": sy, "x": px, "y": py}
    cell, pad, px, py = struct.unpack("<HHhh", raw)
    return {"cell": cell, "x": px, "y": py} | ({} if pad == FRAME_PAD else {"t_pad": pad})


def content_encode(kind: int, f: dict, where: str) -> bytes:
    try:
        if kind == 0:
            return struct.pack("<H", f["cell"])
        if kind == 1:
            return struct.pack("<HHiihh", f["cell"], f.get("rotate", 0), f.get("scale_x", 4096),
                               f.get("scale_y", 4096), f.get("x", 0), f.get("y", 0))
        return struct.pack("<HHhh", f["cell"], f.get("t_pad", FRAME_PAD), f.get("x", 0), f.get("y", 0))
    except (KeyError, TypeError, struct.error) as e:
        raise DataError(f"{where}: {e}") from e


def lay_pool(seqs: list[tuple[int, list[bytes]]], pool: str) -> tuple[list[list[int]], bytes]:
    """Each frame's content offset and the contents, laid out as the converter does (`pool`, the module's doc)."""
    out, offsets, seen = bytearray(), [], {}
    for kind, contents in seqs:
        if pool == "sequence":
            seen = {}
        here = []
        for c in contents:
            key = (kind, c)
            if key not in seen:
                seen[key] = len(out)
                out += c
            here.append(seen[key])
        offsets.append(here)
        if pool != "file" and len(out) % 4:
            out += FILLER
    if len(out) % 4:
        out += FILLER
    return offsets, bytes(out)


class AnimBank(Codec):
    name = "nitro_cell_anims"
    page = "nitro_2d"
    title = "Cell animations: each sequence's frames"

    def decode(self, data):
        if len(data) < HEAD:
            raise DataError(f"{self.name}: too short")
        nseq, ntotal, seq_at, frames_at, cont_at, strings, ext = struct.unpack_from("<HHIIIII", data, 0)
        if seq_at != HEAD or frames_at != HEAD + 16 * nseq or cont_at != frames_at + 8 * ntotal or strings or ext:
            raise DataError(f"{self.name}: a block this tool does not lay out")
        seqs, laid, real, pads, done = [], [], [], [], 0
        for i in range(nseq):
            nf, loop, atype, mode, first = struct.unpack_from("<HHIII", data, seq_at + 16 * i)
            kind = atype & 0xFF
            if first != 8 * done or kind not in ELEMENTS or atype & 0xFF00 or mode not in PLAY_MODES:
                raise DataError(f"{self.name}: sequence {i} is not one this tool lays out")
            seq = {"mode": PLAY_MODES[mode], "loop_start": loop, "element": ELEMENTS[kind]}
            if atype >> 16 != 1:
                seq["type"] = atype >> 16
            frames, contents = [], []
            for j in range(nf):
                at, shown, pad = struct.unpack_from("<IHH", data, frames_at + first + 8 * j)
                raw = data[cont_at + at:cont_at + at + UNITS[kind]]
                contents.append(raw)
                real.append(at)
                pads.append(pad)
                frames.append(content_decode(kind, raw) | {"frames": shown})
            done += nf
            seq["frames"] = frames
            seqs.append(seq)
            laid.append((kind, contents))
        if done != ntotal:
            raise DataError(f"{self.name}: the sequences' frames do not add up")
        for pool in POOLS:
            offsets, out = lay_pool(laid, pool)
            if [o for seq in offsets for o in seq] == real and out == data[cont_at:]:
                break
        else:
            raise DataError(f"{self.name}: contents laid out in a way this tool does not know")
        doc = {"format": self.name, "pool": pool}
        common = pads[0] if pads and all(p == pads[0] for p in pads) else None
        if common is not None and common != FRAME_PAD:
            doc["frame_pad"] = common
        if common is None:
            k = 0
            for seq in seqs:
                for f in seq["frames"]:
                    f["pad"] = pads[k]
                    k += 1
        doc["sequences"] = [Note(s, str(i)) for i, s in enumerate(seqs)]
        return doc, {}

    def encode(self, doc, files):
        pool = doc.get("pool", "file")
        if pool not in POOLS:
            raise DataError(f"pool: one of {', '.join(POOLS)}")
        default_pad = int(doc.get("frame_pad", FRAME_PAD))
        heads, laid, shown = bytearray(), [], []
        total = 0
        for i, seq in enumerate(items_of(doc, "sequences")):
            where = f"sequences[{i}]"
            if not isinstance(seq, dict) or seq.get("mode") not in PLAY_IDS or seq.get("element") not in ELEMENT_IDS:
                raise DataError(f"{where}: mode ({', '.join(PLAY_IDS)}) and element ({', '.join(ELEMENT_IDS)})")
            kind = ELEMENT_IDS[seq["element"]]
            frames = seq.get("frames", [])
            if not isinstance(frames, list) or not all(isinstance(f, dict) for f in frames):
                raise DataError(f"{where}.frames: a list of frames")
            heads += struct.pack("<HHIII", len(frames), int(seq.get("loop_start", 0)),
                                 int(seq.get("type", 1)) << 16 | kind, PLAY_IDS[seq["mode"]], 8 * total)
            total += len(frames)
            laid.append((kind, [content_encode(kind, f, f"{where}.frames[{j}]") for j, f in enumerate(frames)]))
            shown += [(int(f.get("frames", 1)), int(f.get("pad", default_pad))) for f in frames]
        offsets, contents = lay_pool(laid, pool)
        flat = [o for seq in offsets for o in seq]
        table = b"".join(struct.pack("<IHH", o, n, p) for o, (n, p) in zip(flat, shown))
        frames_at = HEAD + len(heads)
        head = struct.pack("<HHIIIII", len(laid), total, HEAD, frames_at, frames_at + len(table), 0, 0)
        return head + bytes(heads) + table + contents


class UserExtension(Codec):
    name = "nitro_user_ext"
    page = "nitro_2d"
    title = "User extension block"

    def decode(self, data):
        if len(data) == 4:
            return {"format": self.name, "value": struct.unpack("<I", data)[0]}, {}
        return {"format": self.name, "hex": data.hex()}, {}

    def encode(self, doc, files):
        if "hex" in doc:
            return bytes.fromhex(str(doc["hex"]))
        return struct.pack("<I", int(doc.get("value", 0)))


class CharacterPosition(Codec):
    name = "nitro_char_pos"
    page = "nitro_2d"
    title = "Character position: where the characters sit in the source picture"
    KEYS = ("x", "y", "width", "height")

    def decode(self, data):
        if len(data) == 8:
            return {"format": self.name} | dict(zip(self.KEYS, struct.unpack("<4H", data))), {}
        return {"format": self.name, "hex": data.hex()}, {}

    def encode(self, doc, files):
        if "hex" in doc:
            return bytes.fromhex(str(doc["hex"]))
        return struct.pack("<4H", *(int(doc.get(k, 0)) for k in self.KEYS))


class PaletteCompress(Codec):
    name = "nitro_palette_index"
    page = "nitro_2d"
    title = "Palette compression: the palette numbers the file holds"

    def decode(self, data):
        if len(data) >= 8:
            n, pad, at = struct.unpack_from("<HHI", data, 0)
            if at == 8 and len(data) == 8 + 2 * n:
                doc = {"format": self.name, "palettes": list(struct.unpack_from(f"<{n}H", data, 8))}
                return doc | ({} if pad == FRAME_PAD else {"pad": pad}), {}
        return {"format": self.name, "hex": data.hex()}, {}

    def encode(self, doc, files):
        if "hex" in doc:
            return bytes.fromhex(str(doc["hex"]))
        pals = [int(p) for p in items_of(doc, "palettes")]
        return struct.pack(f"<HHI{len(pals)}H", len(pals), int(doc.get("pad", FRAME_PAD)), 8, *pals)


# --- The game's own streamed OBJ animations (.knce) and the Wi-Fi utility's cells (.nce) -------------------------

END_MODES = ["stop", "restart", "hold", "hold_3"]  # ObjStreamAnim::end_mode (ObjStreamEndMode)


def knce_bank(data: bytes, at: int, entry_size, where: str) -> tuple[list[bytes], int]:
    """The entries of a .knce bank at `at` (ObjStreamBank: u32 size, u16 offsets[], the entries back to back, zeros
    to a 4-byte boundary) and the bank's size; DataError when the bank is not laid out that way."""
    if at + 4 > len(data):
        raise DataError(f"{where}: runs past the end")
    size = struct.unpack_from("<I", data, at)[0]
    if size < 4 or size % 4 or at + size > len(data):
        raise DataError(f"{where}: a bank size of {size}")
    if size == 4:
        return [], size
    first = struct.unpack_from("<H", data, at + 4)[0]
    count = (first - 4) // 2
    if first % 2 or count < 1:
        raise DataError(f"{where}: an offset table this tool does not lay out")
    offsets = struct.unpack_from(f"<{count}H", data, at + 4)
    entries, end = [], first
    for o in offsets:
        if o != end or at + o + 4 > at + size:
            raise DataError(f"{where}: entries that are not back to back")
        n = entry_size(data, at + o)
        entries.append(data[at + o:at + o + n])
        end = o + n
    if end > size or size != end + (-end % 4) or data[at + end:at + size].strip(b"\0"):
        raise DataError(f"{where}: a bank that does not end at its entries' 4-byte boundary")
    return entries, size


def knce_bank_bytes(entries: list[bytes]) -> bytes:
    if not entries:
        return struct.pack("<I", 4)
    at = 4 + 2 * len(entries)
    offsets = []
    for e in entries:
        offsets.append(at)
        at += len(e)
    if at > 0xFFFF:
        raise DataError(f"a bank of {at} bytes: its offsets are 16-bit")
    body = struct.pack(f"<{len(entries)}H", *offsets) + b"".join(entries)
    body += bytes(-(4 + len(body)) % 4)
    return struct.pack("<I", 4 + len(body)) + body


class KnceFile(Codec):
    """A .knce file (KnceFile, ObjStream::attach in sprite_engine.cpp): the magic "KnCE", then three banks
    (ObjStreamBank: u32 size, u16 offsets from the bank's start, the entries back to back, zeros to a 4-byte
    boundary): the animations (ObjStreamAnim: u8 end_mode, u8 restart_record, u16 count, then `count` records
    {u16 length, u16 id}, id the cell it shows), the cells (ObjCell: u16 count, then `count` OAM entries of three
    attribute halfwords, positions from the stream's point) and the characters (in every shipped file an empty bank:
    the cells name VRAM characters). Decoded, an animation is its end mode, restart record and records; a cell its
    OAM list (romdata.cells' OAM fields)."""

    name = "knce"
    page = "nitro_2d"
    title = "Streamed OBJ animations (.knce): the animations and cells"
    MAGIC = b"KnCE"

    def decode(self, data):
        if data[:4] != self.MAGIC:
            raise DataError(f"{self.name}: no KnCE magic")
        anims, size_a = knce_bank(data, 4, lambda d, p: 4 + 4 * struct.unpack_from("<H", d, p + 2)[0], "animations")
        cells, size_c = knce_bank(data, 4 + size_a, lambda d, p: 2 + 6 * struct.unpack_from("<H", d, p)[0], "cells")
        at = 4 + size_a + size_c
        if data[at:] != struct.pack("<I", 4):
            raise DataError(f"{self.name}: a character bank this tool does not lay out")
        out_anims = []
        for i, a in enumerate(anims):
            end, restart, count = struct.unpack_from("<BBH", a, 0)
            entry = {"end_mode": END_MODES[end] if end < len(END_MODES) else end, "restart_record": restart,
                     "records": [{"length": n, "id": c} for n, c in struct.iter_unpack("<HH", a[4:])]}
            out_anims.append(Note(entry, str(i)))
        out_cells = [Note([oam_decode(*struct.unpack_from("<3H", c, 2 + 6 * k))
                           for k in range(struct.unpack_from("<H", c, 0)[0])], str(i)) for i, c in enumerate(cells)]
        return {"format": self.name, "animations": out_anims, "cells": out_cells}, {}

    def encode(self, doc, files):
        anims = []
        for i, a in enumerate(items_of(doc, "animations")):
            where = f"animations[{i}]"
            if not isinstance(a, dict) or not isinstance(a.get("records"), list):
                raise DataError(f"{where}: end_mode, restart_record, records expected")
            end = a.get("end_mode", "stop")
            end = END_MODES.index(end) if end in END_MODES else end
            if not isinstance(end, int) or not 0 <= end < 256:
                raise DataError(f"{where}.end_mode: one of {', '.join(END_MODES)} or a number")
            out = struct.pack("<BBH", end, int(a.get("restart_record", 0)), len(a["records"]))
            for k, r in enumerate(a["records"]):
                if not isinstance(r, dict):
                    raise DataError(f"{where}.records[{k}]: {{length, id}} expected")
                out += struct.pack("<HH", int(r.get("length", 0)), int(r.get("id", 0)))
            anims.append(out)
        cells = []
        for i, c in enumerate(items_of(doc, "cells")):
            if not isinstance(c, list):
                raise DataError(f"cells[{i}]: a list of OAM entries expected")
            cells.append(struct.pack("<H", len(c)) +
                         b"".join(oam_encode(o, f"cells[{i}][{k}]") for k, o in enumerate(c)))
        return self.MAGIC + knce_bank_bytes(anims) + knce_bank_bytes(cells) + struct.pack("<I", 4)


class UtilityCells(Codec):
    """The Wi-Fi utility's cell file (`char/*Main.nce`; cellInfo.c, DWCi_CEINlSet): a SELLINFO an entry (u16 num,
    the OBJ count; u16 attr; u32 offset of its OAM entries from the file's start), then each entry's OAM entries,
    three attribute halfwords each, back to back in entry order, then zeros to a 4-byte boundary. Decoded, a cell is its attr and OAM list
    (romdata.cells' OAM fields, positions on the screen)."""

    name = "utility_cells"
    page = "nitro_2d"
    title = "The Wi-Fi utility's cells: each cell's OAM list"

    def decode(self, data):
        if len(data) < 8:
            raise DataError(f"{self.name}: too short")
        count = struct.unpack_from("<I", data, 4)[0] // 8
        heads = [struct.unpack_from("<HHI", data, 8 * i) for i in range(count)] if 8 * count <= len(data) else []
        if not heads:
            raise DataError(f"{self.name}: a file this tool does not lay out")
        cells, at = [], 8 * count
        for i, (num, attr, offset) in enumerate(heads):
            if offset != at or at + 6 * num > len(data):
                raise DataError(f"{self.name}: cell {i}'s OAM entries are not back to back")
            cells.append(Note({"attr": attr, "oams": [oam_decode(*struct.unpack_from("<3H", data, at + 6 * k))
                                                      for k in range(num)]}, str(i)))
            at += 6 * num
        if len(data) != at + (-at % 4) or data[at:].strip(b"\0"):
            raise DataError(f"{self.name}: {len(data) - at} bytes after the last cell")
        return {"format": self.name, "cells": cells}, {}

    def encode(self, doc, files):
        cells = items_of(doc, "cells")
        heads, oams = bytearray(), bytearray()
        for i, c in enumerate(cells):
            if not isinstance(c, dict) or not isinstance(c.get("oams"), list):
                raise DataError(f"cells[{i}]: attr and oams expected")
            heads += struct.pack("<HHI", len(c["oams"]), int(c.get("attr", 0)), 8 * len(cells) + len(oams))
            for k, o in enumerate(c["oams"]):
                oams += oam_encode(o, f"cells[{i}].oams[{k}]")
        return bytes(heads + oams) + bytes(-len(oams) % 4)
