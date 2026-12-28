"""The resource bank: a file of numbered segments, the decomp's ResourceBank (common/include/system/filesystem/resource_bank.hpp,
src/system/filesystem/resource_bank.cpp), the form of the message banks, Script.bin and the maps' files.

    0x00  u32 count
    0x04  u32 offsets[count]   segment i starts at offsets[i]
          the segments back to back; the last runs to the end of the file (ResourceBank::size)

A bank is rebuilt from its segments alone; decode refuses a file whose segments are not back to back from the end
of the offset table."""

from __future__ import annotations

import struct

from kiloflop.codecs.base import DataError


def encode(segments: list[bytes]) -> bytes:
    at = 4 + 4 * len(segments)
    offsets = []
    for seg in segments:
        offsets.append(at)
        at += len(seg)
    return struct.pack(f"<I{len(segments)}I", len(segments), *offsets) + b"".join(segments)


def decode(data: bytes, where: str = "") -> list[bytes]:
    if len(data) < 4:
        raise DataError(f"{where}: too short for a bank")
    count = struct.unpack_from("<I", data, 0)[0]
    if 4 + 4 * count > len(data) or (count == 0 and len(data) != 4):
        raise DataError(f"{where}: not a bank ({count} segments)")
    offsets = list(struct.unpack_from(f"<{count}I", data, 4)) + [len(data)]
    if offsets[0] != 4 + 4 * count or offsets != sorted(offsets):
        raise DataError(f"{where}: the segments are not back to back")
    return [data[offsets[i]:offsets[i + 1]] for i in range(count)]


def is_bank(data: bytes) -> bool:
    try:
        decode(data)
    except DataError:
        return False
    return True
