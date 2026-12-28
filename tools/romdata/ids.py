"""Names for the numbers in the data files: the decomp's own enums, read from common/include, so a decoded file
says ITEM_TURNIP or NPC_VAUGHN where the binary has 0x2a or 3, and the build reads either form back."""

from __future__ import annotations

import functools
import re
from pathlib import Path

from kiloflop.codecs.base import DataError

DECOMP = Path(__file__).resolve().parents[2]
INCLUDE = DECOMP / "common" / "include"


@functools.cache
def enum_values(header: str, enum: str) -> dict[str, int]:
    """The enumerators of `enum` in common/include/`header`, in order: name -> value. Values are integer literals,
    an earlier enumerator's name, or none (the previous value + 1)."""
    text = (INCLUDE / header).read_text(encoding="utf-8")
    m = re.search(r"\benum\s+" + re.escape(enum) + r"\s*(?::\s*\w+\s*)?\{(.*?)\}", text, re.S)
    if m is None:
        raise DataError(f"no enum {enum} in common/include/{header}")
    body = re.sub(r"/\*.*?\*/|//[^\n]*", "", m.group(1), flags=re.S)
    values: dict[str, int] = {}
    nxt = 0
    for part in body.split(","):
        part = part.strip()
        if not part:
            continue
        name, _, expr = (s.strip() for s in part.partition("="))
        if expr:
            expr = expr.strip("()")
            nxt = values[expr] if expr in values else int(expr, 0)
        values[name] = nxt
        nxt += 1
    return values


class Ids:
    """A value's names: decode shows the name of a value that has one (the first enumerator with that value),
    build takes the name or the number."""

    def __init__(self, label: str, by_name: dict[str, int]):
        self.label = label
        self.by_name = dict(by_name)
        self.by_value: dict[int, str] = {}
        for name, value in by_name.items():
            self.by_value.setdefault(value, name)

    @classmethod
    def enum(cls, header: str, enum: str, prefix: str = "") -> Ids:
        """The enumerators of `enum` that start with `prefix`."""
        values = enum_values(header, enum)
        return cls(f"{enum} ({header})", {n: v for n, v in values.items() if n.startswith(prefix)})

    def show(self, value: int) -> int | str:
        return self.by_value.get(value, value)

    def parse(self, value: int | str, where: str) -> int:
        if isinstance(value, bool):
            raise DataError(f"{where}: {value!r} is not a number or a {self.label} name")
        if isinstance(value, int):
            return value
        if value in self.by_name:
            return self.by_name[value]
        raise DataError(f"{where}: {value!r} is not a {self.label} name")


class Flags:
    """A bit mask's names: decode lists the names of the set bits when every set bit has one (else the number),
    build takes the list or the number."""

    def __init__(self, label: str, by_name: dict[str, int]):
        self.label = label
        self.by_name = dict(by_name)

    @classmethod
    def enum(cls, header: str, enum: str, prefix: str = "") -> Flags:
        values = enum_values(header, enum)
        return cls(f"{enum} ({header})", {n: v for n, v in values.items() if n.startswith(prefix)})

    def show(self, value: int) -> int | list[str]:
        names = [n for n, bit in self.by_name.items() if value & bit]
        if sum(self.by_name[n] for n in names) != value:
            return value
        return names

    def parse(self, value: int | list[str], where: str) -> int:
        if isinstance(value, int) and not isinstance(value, bool):
            return value
        if not isinstance(value, list):
            raise DataError(f"{where}: {value!r} is not a number or a list of {self.label} names")
        out = 0
        for name in value:
            if name not in self.by_name:
                raise DataError(f"{where}: {name!r} is not a {self.label} name")
            out |= self.by_name[name]
        return out


def items() -> Ids:
    """Item ids (ItemDataBase's records): ITEM_<name>, common/include/common/item_ids.hpp."""
    return Ids.enum("common/item_ids.hpp", "ItemId", "ITEM_")


def npcs() -> Ids:
    """Character ids (inhabitants, inhabitant records): NPC_<English name>, common/include/common/npc_ids.hpp."""
    return Ids.enum("common/npc_ids.hpp", "NpcId", "NPC_")
