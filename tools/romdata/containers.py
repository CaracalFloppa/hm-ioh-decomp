"""The containers: an archive's entries, a NITRO file's blocks, a bank's segments, each
written as a file of its own beside the decoded YAML (<file>.files/), which lists them in order with the numbers
that rebuild the container. Editing a payload file and building puts it back in its place; tree.py decodes
what the payloads hold (graphics, models, maps, scripts) in turn."""

from __future__ import annotations

import re
import struct

from kiloflop.codecs import lz, nitro
from kiloflop.codecs.base import SAFE_NAME, SAFE_PATH, Codec, DataError, items_of
from . import bank, xbb
from .xbb import align_up



def payload(files: dict[str, bytes], name, where: str) -> bytes:
    if not isinstance(name, str) or name not in files:
        raise DataError(f"{where}: no payload file {name!r}")
    return files[name]


class ArchiveFiles(Codec):
    """An XbbFile archive (romdata.xbb) with its entries as files."""

    name = "xbb"
    container = True
    title = "Archive (XbbFile): the entries as files"

    def decode(self, data):
        archive = xbb.decode(data, self.name)
        names = [e.name for e in archive.entries]
        plain = all(n is not None and SAFE_NAME.fullmatch(n) for n in names) and len(set(names)) == len(names)
        entries, files = [], {}
        for i, e in enumerate(archive.entries):
            file = e.name if plain else f"{i:04d}{entry_suffix(e.name)}"
            files[file] = e.data
            entries.append({"name": e.name, "file": file} if e.name is not None else {"key": e.key, "file": file})
        layout = {"type": archive.type, "hash_seed": archive.hash_seed, "align": archive.align, "tail": archive.tail}
        return {"format": self.name, "archive": layout, "entries": entries}, files

    def encode(self, doc, files):
        layout = doc.get("archive")
        if not isinstance(layout, dict):
            raise DataError("`archive:` (type, hash_seed, align, tail) is missing")
        archive = xbb.Archive(type=layout.get("type", 0), hash_seed=layout.get("hash_seed", 0),
                              align=layout.get("align", 4), tail=layout.get("tail", 0))
        for i, e in enumerate(items_of(doc, "entries")):
            if not isinstance(e, dict):
                raise DataError(f"entries[{i}]: a mapping expected")
            archive.entries.append(xbb.Entry(e.get("name"), payload(files, e.get("file"), f"entries[{i}]"),
                                             e.get("key", 0)))
        return xbb.encode(archive)


def entry_suffix(name: str | None) -> str:
    """The file name ending an archive entry's index-named file takes from the entry's name (`0003.kncg` for
    `event_up_hero.kncg`, `0017.ncg` for `tmp/event_up_hero.ncg`), so its format is found by name as a plainly
    named entry's is; `.bin` when the name has no plain one."""
    ext = (name or "").rpartition("/")[2].rpartition(".")[2] if "." in (name or "").rpartition("/")[2] else ""
    return f".{ext}" if ext and SAFE_NAME.fullmatch(ext) else ".bin"


class NitroBlocks(Codec):
    """A NITRO resource file (codecs.nitro) with its blocks as files."""

    name = "nitro"
    container = True
    title = "NITRO resource file: the blocks as files"

    def decode(self, data):
        f = nitro.decode(data, self.name)
        blocks, files = [], {}
        for i, (sig, body) in enumerate(f.blocks):
            file = f"{i}_{sig}.bin"
            files[file] = body
            blocks.append({"signature": sig, "file": file})
        return {"format": self.name, "signature": f.signature, "version": f.version, "offset_table": f.offset_table,
                "blocks": blocks}, files

    def encode(self, doc, files):
        f = nitro.NitroFile(str(doc.get("signature")), doc.get("version", 0x100), bool(doc.get("offset_table")))
        for i, b in enumerate(items_of(doc, "blocks")):
            if not isinstance(b, dict):
                raise DataError(f"blocks[{i}]: a mapping expected")
            f.blocks.append((str(b.get("signature")), payload(files, b.get("file"), f"blocks[{i}]")))
        return nitro.encode(f)


class BankFiles(Codec):
    """A resource bank (romdata.bank) with its segments as files."""

    name = "bank"
    container = True
    title = "Resource bank: the segments as files"

    def decode(self, data):
        segments = bank.decode(data, self.name)
        files = {f"{i:04d}.bin": seg for i, seg in enumerate(segments)}
        return {"format": self.name, "segments": list(files)}, files

    def encode(self, doc, files):
        return bank.encode([payload(files, name, f"segments[{i}]") for i, name in enumerate(items_of(doc, "segments"))])


class LzFile(Codec):
    """An LZ77-compressed file (codecs.lz) with its uncompressed bytes as a file: named after the file without
    its ".l" (the Wi-Fi utility's convention) or its "_LZ.bin" (the player's pictures), else `uncompressed.bin`.
    The decoded file says which of equally long matches the compressor took (`ties`) and the boundary the file is
    padded to with zeros (`pad_to`)."""

    name = "lz"
    container = True
    title = "LZ77-compressed file: the uncompressed bytes as a file"
    TIES = ("nearest", "farthest")

    def decode_as(self, data, name):
        plain, used = lz.decompress(data)
        pad_to = 4 if used < len(data) else 1  # zero bytes after the stream: padded to a 4-byte boundary
        if data[used:].strip(b"\0") or len(data) != (used + pad_to - 1) // pad_to * pad_to:
            raise DataError(f"{self.name}: {len(data) - used} bytes after the stream")
        stream = data[:used]
        for ties in self.TIES:
            if lz.compresses_to(plain, stream, ties == "farthest"):
                break
        else:
            raise DataError(f"{self.name}: a stream neither compressor makes")
        if name.endswith(".l") and len(name) > 2:
            file = name.removesuffix(".l")
        elif name.endswith("_LZ.bin") and len(name) > 7:
            file = name.removesuffix("_LZ.bin") + ".bin"
        else:
            file = "uncompressed.bin"
        return {"format": self.name, "file": file, "ties": ties, "pad_to": pad_to}, {file: plain}

    def decode(self, data):
        return self.decode_as(data, "")

    def encode(self, doc, files):
        ties, pad_to = doc.get("ties", "nearest"), doc.get("pad_to", 1)
        if ties not in self.TIES or pad_to not in (1, 4):
            raise DataError("ties: nearest or farthest; pad_to: 1 or 4")
        out = lz.compress(payload(files, doc.get("file"), "file"), ties == "farthest")
        return out + bytes(-len(out) % pad_to)


class FsArchive(Codec):
    """dwc/utility.bin: the Wi-Fi setup utility's file archive (src/lib/wifi/setup/archive.c, DWCi_ARClInit),
    a file system of its own with its files as files under their paths.

        0x00  CARDRomRegion fnt   {u32 offset, u32 length} of the file name table
        0x08  CARDRomRegion fat   {u32 offset, u32 length} of the allocation table ({u32 start, u32 end} a file)
        0x10  the name table, as a ROM's (FS_LoadArchive): a directory table ({u32 entries' offset, u16 first file
              id, u16 parent, or the directory count for the root}), then each directory's entries: a length byte
              (0x80 set for a subdirectory), the name, a subdirectory's u16 id; a 0 byte ends the list
              then zeros to a 32-byte boundary, the allocation table, zeros to a 32-byte boundary,
              the files in id order, each at a 4-byte boundary with 0xFF bytes before it, 0xFF bytes to the end's
              4-byte boundary

    A directory lists its files (in id order) before its subdirectories (in id order), and the files' ids follow
    the directories' order; the decoded file keeps the files' paths in id order and the directories in id order,
    from which the build lays the archive out again."""

    name = "fs_archive"
    container = True
    title = "File archive (the Wi-Fi utility's): the files under their paths"
    FILE_ALIGN, TABLE_ALIGN = 4, 32

    def decode(self, data):
        if len(data) < 16:
            raise DataError(f"{self.name}: too short")
        fnt_off, fnt_len, fat_off, fat_len = struct.unpack_from("<4I", data, 0)
        if fnt_off != 16 or fat_len % 8 or fat_off + fat_len > len(data):
            raise DataError(f"{self.name}: not a file archive")
        root_entries, _first, count = struct.unpack_from("<IHH", data, fnt_off)
        dirs: list[str] = [""] * count
        paths: dict[int, str] = {}

        def walk(index: int, path: str) -> None:
            at, file_id, _ = struct.unpack_from("<IHH", data, fnt_off + 8 * index)
            at += fnt_off
            while True:
                n = data[at]
                at += 1
                if n == 0:
                    return
                entry = data[at:at + (n & 0x7F)].decode("latin-1")
                at += n & 0x7F
                if n & 0x80:
                    sub = struct.unpack_from("<H", data, at)[0] & 0xFFF
                    at += 2
                    dirs[sub] = path + entry + "/"
                    walk(sub, dirs[sub])
                else:
                    paths[file_id] = path + entry
                    file_id += 1

        walk(0, "")
        fat = [struct.unpack_from("<2I", data, fat_off + 8 * i) for i in range(fat_len // 8)]
        if sorted(paths) != list(range(len(fat))):
            raise DataError(f"{self.name}: the names and the allocation table disagree")
        doc = {"format": self.name, "directories": dirs[1:], "files": [paths[i] for i in range(len(fat))]}
        files = {paths[i]: data[s:e] for i, (s, e) in enumerate(fat)}
        if not all(SAFE_PATH.fullmatch(p) for p in files):
            raise DataError(f"{self.name}: a path is not a plain file name")
        return doc, files

    def encode(self, doc, files):
        dirs = ["", *[str(d) for d in items_of(doc, "directories")]]
        paths = [str(p) for p in items_of(doc, "files")]
        index = {d: i for i, d in enumerate(dirs)}
        if len(index) != len(dirs) or len(set(paths)) != len(paths):
            raise DataError("a directory or file is listed twice")
        own: dict[int, list[str]] = {i: [] for i in range(len(dirs))}
        for p in paths:
            parent = parent_dir(p)
            if parent not in index:
                raise DataError(f"{p}: its directory is not in `directories:`")
            own[index[parent]].append(p.rpartition("/")[2])
        first, next_id = {}, 0
        for i in range(len(dirs)):  # the files' ids follow the directories' order
            first[i] = next_id
            next_id += len(own[i])
        if [p for i in range(len(dirs)) for p in (dirs[i] + n for n in own[i])] != paths:
            raise DataError("the files are not listed directory by directory, in the directories' order")
        lists = []
        for i, d in enumerate(dirs):
            out = bytearray()
            for n in own[i]:
                out += bytes([len(n)]) + n.encode("latin-1")
            for j, sub in enumerate(dirs):
                if j and parent_dir(sub) == d:
                    n = sub.rstrip("/").rpartition("/")[2]
                    out += bytes([0x80 | len(n)]) + n.encode("latin-1") + struct.pack("<H", 0xF000 | j)
            lists.append(bytes(out) + b"\0")
        table = bytearray()
        at = 8 * len(dirs)
        for i, d in enumerate(dirs):
            parent = len(dirs) if i == 0 else 0xF000 | index[parent_dir(d)]
            table += struct.pack("<IHH", at, first[i], parent)
            at += len(lists[i])
        fnt = bytes(table) + b"".join(lists)
        fat_off = align_up(16 + len(fnt), self.TABLE_ALIGN)
        start = align_up(fat_off + 8 * len(paths), self.TABLE_ALIGN)
        body, fat = bytearray(), bytearray()
        for p in paths:
            data = payload(files, p, f"files: {p}")
            body += b"\xff" * (align_up(start + len(body), self.FILE_ALIGN) - start - len(body))
            fat += struct.pack("<II", start + len(body), start + len(body) + len(data))
            body += data
        body += b"\xff" * (align_up(start + len(body), self.FILE_ALIGN) - start - len(body))
        head = struct.pack("<4I", 16, len(fnt), fat_off, len(fat))
        return (head + fnt).ljust(fat_off, b"\0") + bytes(fat).ljust(start - fat_off, b"\0") + bytes(body)


class TextFile(Codec):
    """A text file the ROM ships as it is (the cell animation editor's `_LBLDEFS.h` headers in rom/pics): the file
    itself is the editable form."""

    name = "text"
    page = "README"
    media = True
    title = "Text: the file as it is"

    def decode_as(self, data, name):
        file = name or "text.txt"
        return {"format": self.name, "file": file}, {file: data}

    def decode(self, data):
        return self.decode_as(data, "")

    def encode(self, doc, files):
        return payload(files, doc.get("file"), "file")


def parent_dir(path: str) -> str:
    """The directory holding `path` (a file, or a directory ending in "/"), "" for the root, else ending in "/"."""
    head = path.rstrip("/").rpartition("/")[0]
    return head + "/" if head else ""
