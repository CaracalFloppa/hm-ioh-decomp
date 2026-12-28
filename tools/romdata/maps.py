"""The maps' "ATR" files: the collision triangles and the locator table of a map (rom/maps/<map>.atr and .lot, and
each segment of the <map>.ltr bank), read by Map3d (src/game/field/map3d.cpp): `atr_load` (.atr: the
triangles), `lot_load` (.lot: the locators), `objects_load` (.ltr: a map object's triangles).

    0x000  0x1A4-byte header (TriangleFileHeader, common/include/game/field/map3d.hpp; Map3d keeps its copies):
           0x000 char magic[4] "ATR"      0x004 u32 count (triangles)    0x008 u32 unk_008
           0x00C u32 offset (0x1A4, or 0 with no triangles)          0x010 u32 query_count
           0x014 char name[0x10]          0x024 u8 unk_024[0x168]
           0x18C u32 locator_offset (after the triangles)        0x190 u32 locator_count
           0x194 u8 unk_787C[0x10]
    0x1A4  MapTriangle triangles[count]          0x44 bytes each
           Map3dLocator locators[locator_count]    0x28 bytes each

The counts and offsets are the build's (from the lists), the other header fields the decoded file's. Every shipped
file is laid out so (.atr: triangles only; .lot: locators only; .ltr: triangles only)."""

from __future__ import annotations


from kiloflop.codecs.base import Codec, DataError, items_of
from . import bank
from .layout import Field, Layout, decode_field, encode_field

HEADER_SIZE = 0x1A4
MAGIC = b"ATR\0"

ATR_HEAD = Layout("ATR header", [
    Field("magic", "char", 4, note="ATR"),
    Field("count", "u32"),
    Field("unk_008", "u32"),
    Field("offset", "u32"),
    Field("query_count", "u32", note="Map3d::query_count: the triangles the queries test"),
    Field("name", "char", 0x10),
], header=("common/include/game/field/map3d.hpp", "TriangleFileHeader"))
ATR_TABLE_HEAD = Layout("ATR locator table header", [
    Field("locator_offset", "u32"),
    Field("locator_count", "u32"),
    Field("unk_787C", "bytes", 0x10),
], header=("common/include/game/field/map3d.hpp", "Map3d"), offsets_match=False)
TRIANGLE = Layout("MapTriangle", [
    Field("normal", "s32", 3, note="VecFx32"),
    Field("corners", "s32", 9, note="VecFx32 corners[3]: x, y, z of each"),
    Field("centroid", "s32", 3, note="VecFx32: the corners' average; no code reads it"),
    Field("unk_3C", "s32"),
    Field("unk_40", "bytes", 4, note="0xCC in every shipped triangle"),
], header=("common/include/game/field/map3d.hpp", "MapTriangle"), offsets_match=False)
LOCATOR = Layout("Map3dLocator", [
    Field("name", "char", 0x10),
    Field("position", "s32", 3, note="VecFx32"),
    Field("event_fx", "s32"),
    Field("unk_20", "bytes", 8),
], header=("common/include/game/field/map3d.hpp", "Map3dLocator"))
MIDDLE = Field("unk_024", "bytes", HEADER_SIZE - 0x24 - 0x18)  # the TriangleFileHeader bytes between the two parts
COMPUTED = ("count", "offset")
EXTENSIONS = {b"BMD0": "nsbmd", b"BCA0": "nsbca", b"BTA0": "nsbta", b"BTP0": "nsbtp", MAGIC: "atr"}


def is_atr(data: bytes) -> bool:
    return len(data) >= HEADER_SIZE and data[:4] == MAGIC


def decode_atr(data: bytes, where: str) -> dict:
    if not is_atr(data):
        raise DataError(f"{where}: not an ATR file")
    head = ATR_HEAD.decode(data, 0)
    table = ATR_TABLE_HEAD.decode(data, 0x18C)
    count, offset = head["count"], head["offset"]
    tri_at = offset if count else HEADER_SIZE
    triangles = [TRIANGLE.decode(data, tri_at + TRIANGLE.size * i) for i in range(count)]
    locators = [LOCATOR.decode(data, table["locator_offset"] + LOCATOR.size * i)
               for i in range(table["locator_count"])]
    doc = {
        "header": {**{k: v for k, v in head.items() if k not in COMPUTED},
                   "unk_024": decode_field(MIDDLE, data[0x24:0x18C]), "unk_787C": table["unk_787C"]},
        "triangles": triangles,
        "locators": locators,
    }
    if encode_atr(doc, where) != data:
        raise DataError(f"{where}: not laid out header, triangles, locators (the rebuild rule)")
    return doc


def encode_atr(doc: dict, where: str) -> bytes:
    head = doc.get("header")
    if not isinstance(head, dict):
        raise DataError(f"{where}: `header:` is missing")
    triangles = items_of(doc, "triangles")
    locators = items_of(doc, "locators")
    fields = {k: v for k, v in head.items() if k not in ("unk_024", "unk_787C")}
    out = bytearray(ATR_HEAD.encode({**fields, "count": len(triangles),
                                     "offset": HEADER_SIZE if triangles else 0}, f"{where}.header"))
    out += encode_field(MIDDLE, head.get("unk_024", ""), f"{where}.header.unk_024")
    out += ATR_TABLE_HEAD.encode({"locator_offset": HEADER_SIZE + TRIANGLE.size * len(triangles),
                                  "locator_count": len(locators), "unk_787C": head.get("unk_787C", "")},
                                 f"{where}.header")
    for i, t in enumerate(triangles):
        out += TRIANGLE.encode(t, f"{where}.triangles[{i}]")
    for i, r in enumerate(locators):
        out += LOCATOR.encode(r, f"{where}.locators[{i}]")
    return bytes(out)


class AtrFile(Codec):
    """rom/maps/<map>.atr (the triangles) and <map>.lot (the locator table)."""

    name = "atr"
    title = "Maps: collision triangles and locators"
    layouts = (ATR_HEAD, ATR_TABLE_HEAD, TRIANGLE, LOCATOR)

    def decode(self, data):
        return {"format": self.name, **decode_atr(data, self.name)}, {}

    def encode(self, doc, files):
        return encode_atr(doc, "the file")


class MapObjectBank(Codec):
    """rom/maps/<map>.ltr, .bin, .dr, .dra, .wna, .cha, .txa, .mta: a resource bank (romdata.bank) with a segment
    per map object, read by Map3d::objects_load / doors_load. An ATR segment (.ltr: the object's triangles) is
    decoded in place; a model or animation (NITRO) segment is a file of its own; an empty one is `null`."""

    name = "map_bank"
    title = "Maps: the map objects' banks"
    layouts = ()

    def decode(self, data):
        segments, files = [], {}
        for i, seg in enumerate(bank.decode(data, self.name)):
            if not seg:
                segments.append(None)
                continue
            if is_atr(seg):
                try:
                    segments.append({"atr": decode_atr(seg, f"segment {i}")})
                    continue
                except DataError:
                    pass  # not laid out by the rule: kept as a file
            name = f"{i:04d}.{EXTENSIONS.get(seg[:4], 'bin')}"
            files[name] = seg
            segments.append(name)
        return {"format": self.name, "segments": segments}, files

    def encode(self, doc, files):
        out = []
        for i, seg in enumerate(items_of(doc, "segments")):
            if seg is None:
                out.append(b"")
            elif isinstance(seg, dict) and "atr" in seg:
                out.append(encode_atr(seg["atr"], f"segments[{i}]"))
            elif isinstance(seg, str) and seg in files:
                out.append(files[seg])
            else:
                raise DataError(f"segments[{i}]: null, {{atr: ..}} or a payload file name expected")
        return bank.encode(out)


class MapObjectIndex(Codec):
    """rom/maps/<map>.idx: the map objects' index, read by Map3d::objects_load and doors_load: a u8 count of objects,
    then a u8 per object, its number of variants: the consecutive segments it spans in each bank, of which the map
    shows one (map_object_variant_get; 0: the object has none)."""

    name = "map_index"
    page = "map_bank"
    title = "Maps: the map objects' index"
    layouts = ()

    def decode(self, data):
        if not data or len(data) != 1 + data[0]:
            raise DataError(f"{self.name}: a u8 count and that many u8 segment counts expected")
        return {"format": self.name, "segments": list(data[1:])}, {}

    def encode(self, doc, files):
        counts = items_of(doc, "segments")
        if len(counts) > 0x40 or not all(isinstance(c, int) and 0 <= c <= 0xFF for c in counts):
            raise DataError("segments: at most 64 counts (Map3d's array), each 0..255")
        return bytes([len(counts), *counts])
