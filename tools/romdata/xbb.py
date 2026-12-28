"""The game's archive container (".xbb" files and rom/drop/dropData.bin): the decomp's XbbFile,
common/include/system/filesystem/xbb_file.hpp, read through XbbTable (data_at, size_at, data_by_name).

    0x00  char magic[4]   "XBB\\1" (XbbFile::magic, which no code reads)
    0x04  u32 count
    0x08  u32 type        0/1: a {key, index} pair table follows the entries, sorted by key (index_by_key's binary
                          search); 2/3: none (a linear scan); 0 in every shipped file
    0x0C  u32 hash_seed   xbb_name_hash's seed; 0 in every shipped file
    0x10  u8[16]          never read, 0 in every shipped file
    0x20  XbbFileEntry entries[count]   {data_offset, data_size, name_offset, key}, key the name's hash
          XbbFilePair pairs[count]      (type 0/1)
          the names, NUL-terminated, in entry order
          the payloads in entry order, each at the next multiple of the file's alignment, then zero bytes
A type 3 archive (rom/console/MiniMap1.bin, the fonts' FontIndex) has no names: name_offset is 0 and the key a
number the game looks the entry up by (XbbTable::index_by_key's linear scan).

A file is rebuilt from its entries (name or key, payload) and the numbers the decoded form keeps: `type`,
`hash_seed`, `align` (the payload alignment: from 2 to 256 in the shipped files) and `tail` (the zero bytes after
the last payload). Every shipped archive follows that rule; decode refuses one that does not."""

from __future__ import annotations

import struct
from dataclasses import dataclass, field

from kiloflop.codecs.base import DataError

MAGIC = b"XBB\x01"
HEADER_SIZE = 0x20
ENTRY_SIZE = 0x10
PAIR_SIZE = 0x08


def name_hash(name: bytes, seed: int = 0) -> int:
    """xbb_name_hash: for each byte c, read signed, with s the running sum of the bytes,
    h += rotl(c, s & 31) + rotl(seed, c & 31)."""
    def rotl(v: int, n: int) -> int:
        v &= 0xFFFFFFFF
        return ((v << n) | (v >> (32 - n))) & 0xFFFFFFFF if n else v

    h = s = 0
    for b in name:
        c = b - 256 if b >= 0x80 else b
        s = (s + c) & 0xFFFFFFFF
        h = (h + rotl(c, s & 31) + rotl(seed, c & 31)) & 0xFFFFFFFF
    return h


def align_up(value: int, alignment: int) -> int:
    return (value + alignment - 1) // alignment * alignment


@dataclass
class Entry:
    """One entry: its name (None in a type 2/3 archive, whose entries the game finds by key alone), its payload, and
    its key (the name's hash when it has a name)."""

    name: str | None
    data: bytes
    key: int = 0


@dataclass
class Archive:
    entries: list[Entry] = field(default_factory=list)
    type: int = 0
    hash_seed: int = 0
    align: int = 4
    tail: int = 0

    def payload(self, name: str) -> bytes:
        for e in self.entries:
            if e.name == name:
                return e.data
        raise DataError(f"no entry {name}")


def is_archive(data: bytes) -> bool:
    return data[:4] == MAGIC


def encode(archive: Archive) -> bytes:
    n = len(archive.entries)
    if archive.align < 1:
        raise DataError(f"align {archive.align}: at least 1")
    names: list[bytes | None] = []
    for e in archive.entries:
        raw = None if e.name is None else e.name.encode("ascii")
        if raw is not None and b"\0" in raw:
            raise DataError(f"entry name {e.name!r} holds a NUL")
        names.append(raw)
    at = HEADER_SIZE + ENTRY_SIZE * n + (PAIR_SIZE * n if archive.type in (0, 1) else 0)
    name_offsets = []
    for raw in names:
        name_offsets.append(0 if raw is None else at)
        at += 0 if raw is None else len(raw) + 1
    data_offsets = []
    for e in archive.entries:
        at = align_up(at, archive.align)
        data_offsets.append(at)
        at += len(e.data)
    out = bytearray(at + archive.tail)
    struct.pack_into("<4sIII", out, 0, MAGIC, n, archive.type, archive.hash_seed)
    keys = [e.key if raw is None else name_hash(raw, archive.hash_seed) for e, raw in zip(archive.entries, names)]
    for i, (raw, e) in enumerate(zip(names, archive.entries)):
        struct.pack_into("<IIII", out, HEADER_SIZE + ENTRY_SIZE * i, data_offsets[i], len(e.data), name_offsets[i],
                         keys[i])
        if raw is not None:
            out[name_offsets[i]:name_offsets[i] + len(raw)] = raw
        out[data_offsets[i]:data_offsets[i] + len(e.data)] = e.data
    if archive.type in (0, 1):
        pairs_at = HEADER_SIZE + ENTRY_SIZE * n
        for j, (key, i) in enumerate(sorted((k, i) for i, k in enumerate(keys))):
            struct.pack_into("<II", out, pairs_at + PAIR_SIZE * j, key, i)
    return bytes(out)


def decode(data: bytes, where: str = "") -> Archive:
    """The archive's entries and layout numbers; DataError when `data` is not an archive this rule rebuilds."""
    if not is_archive(data) or len(data) < HEADER_SIZE:
        raise DataError(f"{where}: not an XBB archive")
    _magic, count, kind, seed = struct.unpack_from("<4sIII", data, 0)
    if HEADER_SIZE + ENTRY_SIZE * count > len(data):
        raise DataError(f"{where}: {count} entries run past the end")
    entries = []
    ends = [HEADER_SIZE + ENTRY_SIZE * count + (PAIR_SIZE * count if kind in (0, 1) else 0)]
    for i in range(count):
        off, size, name_off, key = struct.unpack_from("<IIII", data, HEADER_SIZE + ENTRY_SIZE * i)
        if off + size > len(data):
            raise DataError(f"{where}: entry {i} lies outside the file")
        name = None
        if name_off:
            end = data.find(b"\0", name_off)
            if end < 0:
                raise DataError(f"{where}: entry {i}'s name has no end")
            name = data[name_off:end].decode("ascii")
            ends.append(end + 1)
        entries.append(Entry(name, data[off:off + size], key))
        ends.append(off + size)
    tail = len(data) - max(ends)
    top = 4096
    for e in range(count):
        off = struct.unpack_from("<I", data, HEADER_SIZE + ENTRY_SIZE * e)[0]
        while off % top:
            top //= 2
    alignment = top
    while alignment >= 1:
        archive = Archive(entries, kind, seed, alignment, tail)
        if encode(archive) == data:
            return archive
        alignment //= 2
    raise DataError(f"{where}: the archive does not follow the rebuild rule (names after the entries, payloads in "
                    f"order at one alignment)")
