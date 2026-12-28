"""Records as the decomp's structs describe them: a Layout is the fields of one record in file order, each with
the struct member it is (the header check proves the names and offsets agree), and the names its values take.

Values decode to plain YAML: numbers, the enum name of an id (romdata.ids), a list of flag names, text for a
`char` array. A `char` array decodes to its text when every byte after the first NUL is zero, else to
{hex: <every byte>}, so a file decodes and builds back byte for byte whatever it holds."""

from __future__ import annotations

import re
import struct
from dataclasses import dataclass

from kiloflop.codecs.base import DataError
from .ids import DECOMP, Flags, Ids

SCALARS = {"u8": "B", "s8": "b", "u16": "H", "s16": "h", "u32": "I", "s32": "i"}
TEXT_ENCODING = "latin-1"  # one character per byte: every byte value decodes and encodes back


@dataclass(frozen=True)
class Field:
    """One member: `type` a scalar (u8 .. s32), "char" (text) or "bytes" (raw: the hex of its bytes up to the last
    non-zero one, the rest zeros, so an all-zero field is ""); `count` the array length (for char and bytes, the
    byte count). `member` is the header struct's name for it when the file's name
    differs (an unk_ member the data shows the meaning of); `values` names its values (Ids) or bits (Flags)."""

    name: str
    type: str
    count: int = 1
    values: Ids | Flags | None = None
    member: str | None = None
    note: str = ""

    @property
    def size(self) -> int:
        if self.type in ("char", "bytes"):
            return self.count
        return struct.calcsize("<" + SCALARS[self.type]) * self.count


class Layout:
    """A record's fields in file order, packed (no implicit padding: a pad member is a field). `header` names the
    struct it mirrors, (its file, a path from the repository's root, and the struct's name), for check_header."""

    def __init__(self, name: str, fields: list[Field], header: tuple[str, str] | None = None,
                 offsets_match: bool = True):
        self.name = name
        self.fields = fields
        self.header = header
        self.offsets_match = offsets_match  # False: the file packs the members the struct aligns (a disk form)
        self.offsets: list[int] = []
        at = 0
        for f in fields:
            self.offsets.append(at)
            at += f.size
        self.size = at

    def decode(self, data: bytes, at: int = 0) -> dict:
        if at + self.size > len(data):
            raise DataError(f"{self.name}: a record at 0x{at:x} runs past the end (0x{len(data):x})")
        out: dict = {}
        for f, off in zip(self.fields, self.offsets):
            raw = data[at + off:at + off + f.size]
            out[f.name] = decode_field(f, raw)
        return out

    def encode(self, record: dict, where: str) -> bytes:
        if not isinstance(record, dict):
            raise DataError(f"{where}: a {self.name} record is a mapping of its fields")
        unknown = [k for k in record if k not in {f.name for f in self.fields}]
        if unknown:
            raise DataError(f"{where}: {self.name} has no field {', '.join(map(str, unknown))}")
        out = bytearray()
        for f in self.fields:
            if f.name not in record:
                raise DataError(f"{where}: {self.name}.{f.name} is missing")
            out += encode_field(f, record[f.name], f"{where}.{f.name}")
        return bytes(out)


def decode_field(f: Field, raw: bytes):
    if f.type == "char":
        text, nul, rest = raw.partition(b"\0")
        if rest.strip(b"\0") or (not nul and len(text) != f.count):
            return {"hex": raw.hex()}
        return text.decode(TEXT_ENCODING)
    if f.type == "bytes":
        return raw.rstrip(b"\0").hex()  # the bytes up to the last non-zero one; the rest are zeros
    values = list(struct.unpack("<" + SCALARS[f.type] * f.count, raw))
    if f.values is not None:
        values = [f.values.show(v) for v in values]
    return values[0] if f.count == 1 else values


def encode_field(f: Field, value, where: str) -> bytes:
    if f.type == "char":
        if isinstance(value, dict) and set(value) == {"hex"}:
            raw = bytes.fromhex(value["hex"])
            if len(raw) != f.count:
                raise DataError(f"{where}: {len(raw)} bytes of hex, the field holds {f.count}")
            return raw
        if not isinstance(value, str):
            raise DataError(f"{where}: text or {{hex: ..}} expected, not {value!r}")
        try:
            raw = value.encode(TEXT_ENCODING)
        except UnicodeEncodeError as e:
            raise DataError(f"{where}: {value!r} has a character outside one byte") from e
        if len(raw) > f.count:
            raise DataError(f"{where}: {value!r} is {len(raw)} bytes, the field holds {f.count}")
        return raw.ljust(f.count, b"\0")
    if f.type == "bytes":
        try:
            raw = bytes.fromhex(str(value))
        except ValueError as e:
            raise DataError(f"{where}: {value!r} is not hex") from e
        if len(raw) > f.count:
            raise DataError(f"{where}: {len(raw)} bytes of hex, the field holds {f.count}")
        return raw.ljust(f.count, b"\0")
    values = value if f.count > 1 else [value]
    if not isinstance(values, list) or len(values) != f.count:
        raise DataError(f"{where}: {f.count} values expected, not {value!r}")
    out = bytearray()
    for i, v in enumerate(values):
        w = f"{where}[{i}]" if f.count > 1 else where
        if f.values is not None:
            v = f.values.parse(v, w)
        out += pack(f.type, v, w)
    return bytes(out)


def pack(kind: str, value, where: str) -> bytes:
    if isinstance(value, bool) or not isinstance(value, int):
        raise DataError(f"{where}: {value!r} is not a number")
    try:
        return struct.pack("<" + SCALARS[kind], value)
    except struct.error as e:
        raise DataError(f"{where}: {value} does not fit a {kind}") from e


def unpack(kind: str, data: bytes, at: int, where: str = "") -> int:
    size = struct.calcsize("<" + SCALARS[kind])
    if at + size > len(data):
        raise DataError(f"{where or kind}: reading 0x{at:x} runs past the end (0x{len(data):x})")
    return struct.unpack_from("<" + SCALARS[kind], data, at)[0]


# --- the header check: the layouts against the decomp's structs ---------------------------------------------------

def struct_members(header: str, name: str) -> list[tuple[int | None, str]]:
    """The members of struct / union `name` in `header` (a path from the repository's root), in order: (the offset the header's
    IOH_CHECK_OFFSET(name, member, offset) holds it at, or None, member name). An anonymous inner struct's members
    are the outer one's."""
    text = (DECOMP / header).read_text(encoding="utf-8")
    m = re.search(r"\b(?:struct|union|class)\s+" + re.escape(name) + r"\b[^;{]*\{", text)
    if m is None:
        raise DataError(f"no struct {name} in {header}")
    depth, i = 1, m.end()
    while depth:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
    body = text[m.end():i - 1]
    members = []
    declaration = re.compile(r"(?:const\s+)?(?:(?:unsigned|signed)\s+)?[A-Za-z_][\w:<>]*\s+([^;]*)$")
    # The offsets the build holds the members at (a check that fails to compile when the layout moves).
    checked = {m.group(1): int(m.group(2), 0) for m in re.finditer(
        r"\bIOH_CHECK_OFFSET\(\s*" + re.escape(name) + r"\s*,\s*(\w+)\s*,\s*(0[xX][0-9A-Fa-f]+|\d+)\s*\)", text)}
    # The comments (which may hold a ';') become spaces, then one statement each.
    marked = re.sub(r"/\*.*?\*/|//[^\n]*", " ", body, flags=re.S)
    for statement in marked.split(";"):
        statement = " ".join(statement.split()).split("{")[-1].strip()
        if "(" in statement or statement.startswith("return "):  # a method or its body
            continue
        m = declaration.match(statement)
        if m is None:
            continue
        for declarator in m.group(1).split(","):  # unsigned char lo, hi
            name = re.match(r"\s*\**\s*([A-Za-z_]\w*)", declarator)
            if name:
                members.append((checked.get(name.group(1)), name.group(1)))
    return members


def check_header(layout: Layout) -> list[str]:
    """The ways `layout` disagrees with the struct it names: a field whose member the struct lacks, or (when the
    file keeps the struct's layout) one at another offset than the struct's IOH_CHECK_OFFSET gives."""
    if layout.header is None:
        return []
    header, name = layout.header
    members = struct_members(header, name)
    by_name = {m: off for off, m in members}
    problems = []
    for f, off in zip(layout.fields, layout.offsets):
        member = f.member or f.name
        if member not in by_name:
            problems.append(f"{layout.name}.{f.name}: {name} ({header}) has no member {member}")
        elif layout.offsets_match and by_name[member] is not None and by_name[member] != off:
            problems.append(f"{layout.name}.{f.name}: at 0x{off:x} here, 0x{by_name[member]:x} in {name} ({header})")
    return problems
