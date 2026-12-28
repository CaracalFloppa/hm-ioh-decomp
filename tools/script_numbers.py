#!/usr/bin/env python3
"""Every number the game's scripts show a reader, and what says its meaning.

    python tools/script_numbers.py                  # the counts, and the sources with the most bare numbers
    python tools/script_numbers.py --sources 60     # more of them
    python tools/script_numbers.py --source 'PLAYER_ACTION.command'     # one source's values, with chunks
    python tools/script_numbers.py --chunk 2        # one script's numbers
    python tools/script_numbers.py --check          # exit 1 when a table names a stat or an enum there isn't

A script pushes a number for a command's operand, compares a command's result, a stat or an event's argument with it,
lists it as a `switch` case, or keeps it in a variable. This tool runs each script's code over a symbolic stack (the
instructions of script_dis.py, with the values followed), gives every pushed number the place it goes to, and looks up
what the tables say of that place:

- config/script_commands.json: an operand's or a result's `type`;
- config/stat_types.json: the type of each stat's value;
- config/events.json: the type of each event's arguments.

A type is an enum's name, `flags X` (a sum of enum X's bits), `bool`, or `number` with its `unit`; `also` names single
values outside it. An operand whose type another operand decides has `type_from`: {"stat": operand} for the value of a
stat, {"event": operand} for an event's argument, {"bank": operand} for the number of a line in that message bank. A
number is then:

  named     its type is an enum that has a constant of that value, or `also` names it
  boolean   the place holds a yes or no
  unit      the place holds a number of a known unit
  line      the number of a line in the message bank beside it
  no name   its type is an enum without a constant of that value
  bare      nothing says what it is

A handle or a string is compared with 0 only, which is none. A variable that takes more than one meaning keeps none,
but a number of unit `value` (what the script keeps, whatever it is) gives way to any other meaning, and an `item slot`
to the toolbar's ToolbarSlot. A variable no table explains is a yes or no of the script's own when it never holds or
meets anything but 0, 1 and yes-or-no answers, and `unused` when nothing reads it.

Two counts are kept: `carried`, with the meaning followed through variables, comparisons, sums and switches, and
`direct`, which reads only what the command table says of an operand, or of a result it is compared with, by enum (what
an editor shows that does no more). The numbers themselves are the game's data: never commit a listing of them.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

import script_dis as sd

STAT_TYPES = sd.DECOMP / "config" / "stat_types.json"
EVENTS = sd.DECOMP / "config" / "events.json"
INCLUDE = sd.INCLUDE
EVENT_STARTS = re.compile(r"START_EVENT_\d$|PENDING_EVENT_ADD$")
NOT_ENUMS = {"int", "bool", "number", "unknown", "handle", "string", "tenths"}
KINDS = ("named", "boolean", "unit", "line", "no name", "bare")
ASSIGN, ADD_TO, TAKE_FROM = 0x01, 0x02, 0x03
POINTER = {"type": "handle", "also": {"0": "none"}}
YES_OR_NO = {"type": "bool"}
UNREAD = {"type": "number", "unit": "unused"}


# ------------------------------------------------------------------------------------------------------------------
# A script's code as expressions
# ------------------------------------------------------------------------------------------------------------------

class Node:
    """A value on the stack: num (value), var (index), call (row, args), set / change (variable, value), neg, not, step,
    op, logic, cmp, choice, test (args)."""
    __slots__ = ("kind", "value", "args", "row", "at")

    def __init__(self, kind, value=None, args=(), row=None, at=0):
        self.kind, self.value, self.args, self.row, self.at = kind, value, list(args), row, at

    def constant(self) -> int | None:
        if self.kind == "num":
            return self.value
        if self.kind == "neg" and self.args[0].kind == "num":
            return -self.args[0].value
        return None


class Chunk:
    """What a chunk evaluates: `roots` (calls, assignments, tests) and `switches` (expression, case keys, offset)."""

    def __init__(self, raw: bytes, number: int, commands: dict[int, dict]):
        self.number, self.roots, self.switches = number, [], []
        subs = dict(sd.subchunks(raw)) if raw else {}
        self.code = sd.decode(subs["CODE"][4:], number) if "CODE" in subs else []
        jumps = sd.decode_jump(subs["JUMP"], number) if "JUMP" in subs else []
        index = {off: i for i, (off, _op, _v) in enumerate(self.code)}
        saved: dict[int, list[list[Node]]] = collections.defaultdict(list)
        stack: list[Node] | None = []
        skip: set[int] = set()
        for i, (off, op, v) in enumerate(self.code):
            if i in skip:
                continue
            if saved.get(off):
                stack = self.merge(([stack] if stack is not None else []) + saved[off])
            elif stack is None:
                stack = []
            pop = lambda: stack.pop() if stack else Node("unknown", at=off)  # noqa: E731, B023
            if op in (0x17, 0x22, 0x23):
                stack.append(Node("num", v - (1 << 32) if op == 0x17 and v >= 1 << 31 else v, at=off))
            elif op == 0x13:
                stack.append(Node("var", v, at=off))
            elif op == 0x14:
                pop()
            elif op == 0x15:
                stack.append(stack[-1] if stack else Node("unknown", at=off))
            elif op == 0x16:
                self.roots.append(pop())
            elif 0x01 <= op <= 0x06:
                value, var = pop(), pop()
                stack.append(Node("set" if op == ASSIGN else "change", op, [var, value], at=off))
            elif 0x07 <= op <= 0x0D:
                b, a = pop(), pop()
                stack.append(Node("op" if op < 0x0C else "logic", "+-*/%&|"[op - 7], [a, b], at=off))
            elif op in (0x0E, 0x0F, 0x10, 0x11):
                stack.append(Node({0x10: "neg", 0x11: "not"}.get(op, "step"), op, [pop()], at=off))
            elif op == 0x12:
                b, a = pop(), pop()
                # cmp; jXX T; push8 0; jmp E; T: push8 1; E:   (the 0 and the 1 are the test's own)
                tail = self.code[i + 1:i + 5]
                if len(tail) == 4 and tail[0][1] in sd.BRANCHES and index.get(tail[0][2]) == i + 4 \
                        and tail[1][1:] == (0x23, 0) and tail[2][1] == 0x18 and tail[3][1:] == (0x23, 1):
                    skip.update(range(i + 1, i + 5))
                stack.append(Node("cmp", args=[a, b], at=off))
            elif op == 0x18:
                saved[v].append(stack)
                stack = None
            elif op in sd.BRANCHES:
                self.roots.append(Node("test", args=[pop()], at=off))
                saved[v].append(list(stack))
            elif op == 0x21:
                row = commands[v]
                node = Node("call", v, [pop() for _ in row["pops"]], row, off)      # in pop order
                (stack if row["results"] else self.roots).append(node)
            elif op == 0x24:
                self.switches.append((pop(), [k for k, _t in jumps[v][1]], off))
            elif op in (0x1F, 0x20):
                self.roots += stack
                stack = None
        self.roots += stack or []

    @staticmethod
    def merge(states: list[list[Node]]) -> list[Node]:
        out = []
        for level in zip(*states):
            nodes = [n for k, n in enumerate(level) if n not in level[:k]]
            out.append(nodes[0] if len(nodes) == 1 else Node("choice", args=nodes, at=nodes[0].at))
        return out


# ------------------------------------------------------------------------------------------------------------------
# What the tables say
# ------------------------------------------------------------------------------------------------------------------

def enum_of(kind: str | None) -> str | None:
    """The enum a type names (`NpcId`, `flags StoragesBuilt`), or None."""
    name = (kind or "unknown").removeprefix("flags ")
    return None if name in NOT_ENUMS else name


class Tables:
    def __init__(self) -> None:
        self.commands = sd.load_commands()
        self.enums = sd.load_enums()
        self.stats = {k: v for k, v in json.loads(STAT_TYPES.read_text(encoding="utf-8")).items() if k != "_about"}
        self.events = {e["id"]: e.get("args", []) for e in json.loads(EVENTS.read_text(encoding="utf-8"))["events"]}
        self.stat_ids = {}
        text = (INCLUDE / "common" / "game_stat_ids.hpp").read_text(encoding="utf-8")
        for value, name in sd.enum_values(text, "GameStatId").items():
            self.stat_ids[value] = name
        for prefix, enum in sd.STAT_RUNS:           # a run's stats have its first stat's type
            count = len([n for n in sd.enum_values(text, enum).values() if not n.endswith("_COUNT")])
            for first in [v for v, n in self.stat_ids.items() if n.startswith(prefix)]:
                for k in range(count):
                    self.stat_ids.setdefault(first + k, self.stat_ids[first])

    @staticmethod
    def name(row: dict) -> str:
        return row["name"].removeprefix("SCRIPT_CMD_")

    def stat(self, stat: int | None) -> dict:
        return self.stats.get(self.stat_ids.get(stat, ""), {})

    def problems(self) -> list[str]:
        """A stat or an enum a table names that the headers don't have, and a stat without a row."""
        out = [f"stat_types.json: no stat {n}" for n in self.stats if n not in self.stat_ids.values()]
        out += [f"stat_types.json: no row for {n}" for n in sorted(set(self.stat_ids.values()) - set(self.stats))]
        slots = [(f"stat_types.json {n}", s) for n, s in self.stats.items()]
        slots += [(f"events.json event {e} argument {a.get('name')}", a) for e, args in self.events.items() for a in args]
        slots += [(f"{self.name(r)}.{s['name']}", s) for r in self.commands.values() for s in r["pops"] + r["results"]]
        for where, slot in slots:
            enum = enum_of(slot.get("type"))
            if enum and enum not in self.enums:
                out.append(f"{where}: no enum {enum}")
            if slot.get("unit") and slot.get("type") != "number":
                out.append(f"{where}: a unit on a {slot.get('type')}")
        return out


class Reader:
    """One script's meanings: each variable's from everything it is set from, compared with and passed as. A meaning is
    the table's entry (its `type`, `unit`, `also`)."""

    def __init__(self, chunk: Chunk, tables: Tables, carried: bool):
        self.chunk, self.tables, self.carried = chunk, tables, carried
        self.vars: dict[int, dict[str, dict]] = collections.defaultdict(dict)
        self.origins: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)
        self.found: list[dict] = []
        self.done: set[int] = set()
        nodes = self.every()
        self.own = self.own_flags(nodes) if carried else {}
        for _ in range(6 if carried else 1):
            before = sum(len(v) for v in self.vars.values())
            for node in nodes:
                self.learn(node)
            if before == sum(len(v) for v in self.vars.values()):
                break
        for root in chunk.roots:
            self.read(root, None, "a value nothing uses")
        for expr, keys, off in chunk.switches:
            self.read(expr, None, "switch")
            for key in keys:
                self.note(key, self.of(expr), "switch " + self.source(expr), off)

    def every(self) -> list[Node]:
        stack, seen, out = list(self.chunk.roots) + [e for e, _k, _o in self.chunk.switches], set(), []
        while stack:
            node = stack.pop()
            if id(node) not in seen:
                seen.add(id(node))
                out.append(node)
                stack += node.args
        return out

    def own_flags(self, nodes: list[Node]) -> dict[int, dict]:
        """The variables whose every number says what they are: a yes or no of the script's own, or never read."""
        held, read = collections.defaultdict(list), set()
        for expr, keys, _off in self.chunk.switches:
            if expr.kind == "var":
                held[expr.value] += keys
        for node in nodes:
            if node.kind == "var":
                read.add(node.value)
            if node.kind in ("set", "change") and node.args[0].kind == "num":
                held[node.args[0].value].append(node.args[1] if node.kind == "set" else None)
            elif node.kind in ("cmp", "call", "op", "neg", "step"):
                for a in node.args:
                    if a.kind == "var":
                        others = [b for b in node.args if b is not a]
                        held[a.value] += others if node.kind == "cmp" else [None]

        def yes_or_no(x: Node | int | None) -> bool:
            if isinstance(x, Node):
                if x.kind == "choice":
                    return all(map(yes_or_no, x.args))
                return x.constant() in (0, 1) or x.kind in ("cmp", "not", "logic")
            return x in (0, 1)
        out = {v: YES_OR_NO for v, all_held in held.items() if v in read and all(map(yes_or_no, all_held))}
        return out | {v: UNREAD for v in held if v not in read}

    def of_var(self, var: int) -> dict | None:
        got = list(self.vars.get(var, {}).values())
        if len(got) > 1:
            got = [g for g in got if g.get("unit") != "value"]
        if len(got) == 2 and any(g["type"] == "ToolbarSlot" for g in got):
            got = [g for g in got if g.get("unit") != "item slot"]
        if len(got) == 1:
            return got[0]
        return None if got else self.own.get(var)

    def known(self, slot: dict | None) -> dict | None:
        """The entry when it says something at this level."""
        kind = (slot or {}).get("type", "unknown")
        if self.carried and kind == "unknown" and (slot or {}).get("ctype") in ("handle", "string"):
            return POINTER
        if kind in ("unknown", "int"):
            return None
        return slot if self.carried or enum_of(kind) else None

    def slot(self, call: Node, k: int) -> dict:
        """Operand k's (pop order) entry, `type_from` followed."""
        pops = call.row["pops"]
        slot = pops[k]
        source = slot.get("type_from")
        if not source or not self.carried:
            return slot
        kind, operand = next(iter(source.items()))
        decider = next((a.constant() for p, a in zip(pops, call.args) if p["name"] == operand), None)
        if kind == "stat":
            return self.tables.stat(decider)
        if kind == "event":
            args = self.tables.events.get(decider, [])
            return args[slot["index"]] if slot["index"] < len(args) else {}
        return slot

    def of(self, node: Node) -> dict | None:
        """What a value means."""
        if node.kind == "var":
            return self.of_var(node.value)
        if node.kind == "call":
            result = node.row["results"][0]
            source = result.get("type_from") if self.carried else None
            if source and "stat" in source:
                return self.known(self.tables.stat(node.args[0].constant()))
            if source and "own_event" in source:
                args, k = self.tables.events.get(self.chunk.number, []), node.args[0].constant()
                return self.known(args[k]) if k is not None and 0 <= k < len(args) else None
            return self.known(result)
        if not self.carried:
            return None
        if node.kind in ("cmp", "not", "logic"):
            return {"type": "bool"}
        if node.kind in ("neg", "step"):
            return self.of(node.args[0])
        if node.kind in ("set", "choice"):
            return next((g for g in map(self.of, reversed(node.args)) if g), None)
        if node.kind == "op":
            a, b = map(self.of, node.args)
            if node.value in "+-":
                return a or b
            return a if a and a.get("unit") else {"type": "number", "unit": "count"} if a else None
        return None

    def learn(self, node: Node) -> None:
        def add(target: Node, got: dict | None) -> None:
            if target.kind == "var" and got:
                kinds, key = self.vars[target.value], got["type"] + got.get("unit", "")
                also = {**got.get("also", {}), **kinds.get(key, {}).get("also", {})}
                kinds[key] = {**got, "also": also} if also else got
            elif target.kind == "choice" and self.carried:
                for a in target.args:
                    add(a, got)
        if node.kind == "call":
            for k, arg in enumerate(node.args):
                add(arg, self.known(self.slot(node, k)))
        elif node.kind == "set" and node.args[0].kind == "num":
            var, value = Node("var", node.args[0].value), node.args[1]
            if self.carried or value.kind == "call":
                add(var, self.of(value))
            if self.carried and value.kind in ("var", "choice"):
                add(value, self.of(var))
            for v in value.args if value.kind == "choice" else [value]:
                if v.kind == "call":
                    self.origins[var.value][self.source(v)] += 1
        elif node.kind == "change" and self.carried and node.args[0].kind == "num":
            add(Node("var", node.args[0].value), self.of(node.args[1]))     # what is added says what the sum is
        elif node.kind == "cmp" and self.carried:
            a, b = node.args
            for x, y in ((a, b), (b, a)):
                if x.kind == "var" and not self.vars.get(x.value) and x.value not in self.own:
                    add(x, self.of(y))

    def source(self, node: Node) -> str:
        """The words a value is reported under."""
        if node.kind == "call":
            name, first = self.tables.name(node.row), node.args[0].constant() if node.args else None
            if name == "STAT_GET":
                return self.tables.enums["GameStatId"].get(first, "a stat worked out")
            if name == "GET_EVENT_ARG":
                return f"argument {first} of {self.tables.enums['EventId'].get(self.chunk.number)}"
            return name + "()"
        if node.kind == "var":
            origin = self.origins.get(node.value)
            return origin.most_common(1)[0][0] if origin else "a variable"
        if node.kind in ("cmp", "not", "logic"):
            return "a yes or no"
        for a in node.args[1:] if node.kind in ("set", "change") else node.args:
            got = self.source(a)
            if got not in ("a number", "a variable"):
                return got
        return "a number" if node.kind == "num" else "a variable"

    # --- the numbers

    def note(self, value: int, got: dict | None, where: str, at: int) -> None:
        shown, enum = None, enum_of((got or {}).get("type"))
        if got is None:
            kind = "bare"
        elif str(value) in got.get("also", {}):
            kind, shown = "named", got["also"][str(value)]
        elif enum:
            constants = self.tables.enums.get(enum, {})
            shown = constants.get(value)
            if shown is None and got["type"].startswith("flags ") and value > 0:
                bits = [constants.get(1 << b) for b in range(value.bit_length()) if value >> b & 1]
                shown = " + ".join(bits) if all(bits) else None
            kind = "named" if shown else "no name"
        elif got["type"] == "handle":
            kind = "bare"
        elif got["type"] == "bool":
            kind = "boolean" if value in (0, 1) else "no name"
        else:
            kind = "line" if got.get("unit") == "line" else "unit"
        self.found.append({"chunk": self.chunk.number, "at": at, "value": value, "where": where, "kind": kind,
                           "means": got, "name": shown})

    def read(self, node: Node, got: dict | None, where: str) -> None:
        """Notes every number under `node`, which goes to a place of meaning `got` called `where`."""
        if node.constant() is not None:
            num = node if node.kind == "num" else node.args[0]
            if num.at not in self.done:
                self.done.add(num.at)
                self.note(node.constant(), got, where, num.at)
            return
        if ("node", id(node)) in self.done:
            return
        self.done.add(("node", id(node)))
        if node.kind == "call":
            self.read_call(node)
        elif node.kind in ("set", "change"):
            var, value = node.args
            known = Node("var", var.value) if var.kind == "num" else None
            if known is None:
                self.read(var, None, "a variable's number worked out")
            origin = self.source(known) if known else "a variable"
            label = "a variable set" if origin == "a variable" else "kept for " + origin
            m = self.of(known) if known else None
            if node.kind == "change" and node.value not in (ADD_TO, TAKE_FROM):
                m = {"type": "number", "unit": "factor"} if m else None
            self.read(value, m, label)
        elif node.kind == "cmp":
            a, b = node.args
            self.read(a, self.of(b), "compared with " + self.source(b))
            self.read(b, self.of(a), "compared with " + self.source(a))
        elif node.kind == "op":
            a, b = node.args
            whole = got or self.of(node)
            lead = "sum with "
            if node.value not in "+-":
                whole, lead = {"type": "number", "unit": "factor"} if self.carried and whole else None, "factor of "
            for x, y in ((a, b), (b, a)):
                self.read(x, whole if x.constant() is not None or node.value in "+-" else None, lead + self.source(y))
        elif node.kind in ("not", "logic", "test"):
            for a in node.args:
                self.read(a, {"type": "bool"} if self.carried else None, "a yes or no")
        else:
            for a in node.args:
                self.read(a, got, where)

    def read_call(self, node: Node) -> None:
        name, pops = self.tables.name(node.row), node.row["pops"]
        for k, arg in enumerate(node.args):
            label = f"{name}.{pops[k]['name']}"
            if name in ("STAT_SET", "STAT_ADD") and k == 0:
                label = f"{name} {self.tables.enums['GameStatId'].get(node.args[1].constant(), 'a stat worked out')}"
            elif EVENT_STARTS.search(name) and k < len(pops) - 1:
                label += f" of {self.tables.enums['EventId'].get(node.args[-1].constant(), 'an event worked out')}"
            self.read(arg, self.known(self.slot(node, k)), label)


# ------------------------------------------------------------------------------------------------------------------

def census(tables: Tables, data: bytes) -> dict[str, list[dict]]:
    chunks = [Chunk(raw, i, tables.commands) for i, raw in enumerate(sd.split_container(data))]
    return {level: [r for c in chunks for r in Reader(c, tables, level == "carried").found]
            for level in ("direct", "carried")}


def place_class(where: str) -> str:
    """The class a place belongs to: operand, stat, event argument, compared, switch, sum, variable."""
    if where.startswith(("STAT_SET ", "STAT_ADD ")):
        return "a stat's new value"
    if EVENT_STARTS.search(where.split(".")[0]):
        return "an event's argument"
    if where.startswith("compared"):
        return "compared with a stat" if "STAT_" in where or "a stat " in where else "compared with a result"
    for lead, name in (("switch", "a switch's case"), ("sum", "a sum or factor"), ("factor", "a sum or factor"),
                       ("kept", "kept in a variable"), ("a variable", "kept in a variable"), ("a yes", "a yes or no")):
        if where.startswith(lead):
            return name
    return "an operand" if "." in where else "other"


def print_counts(found: dict[str, list[dict]]) -> None:
    for level, rows in found.items():
        classes: dict[str, collections.Counter] = collections.defaultdict(collections.Counter)
        for r in rows:
            classes[place_class(r["where"])][r["kind"]] += 1
            classes["all"][r["kind"]] += 1
        print(f"{level}: {len(rows):,} numbers")
        print(f"  {'':24}" + "".join(f"{k:>10}" for k in KINDS))
        for name, c in sorted(classes.items(), key=lambda kv: (kv[0] == "all", -kv[1]["bare"])):
            print(f"  {name:24}" + "".join(f"{c[k]:>10,}" for k in KINDS))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--file", type=Path, default=sd.SCRIPT_BIN, help="Script.bin (default: the extract's)")
    ap.add_argument("--sources", type=int, default=20, help="how many sources to list")
    ap.add_argument("--source", help="list one source's values (the words --sources prints)")
    ap.add_argument("--chunk", type=int, help="list one script's numbers")
    ap.add_argument("--level", choices=("direct", "carried"), default="carried")
    ap.add_argument("--check", action="store_true", help="the tables name only stats and enums the headers have")
    args = ap.parse_args()
    tables = Tables()
    if args.check:
        problems = tables.problems()
        print("\n".join(problems) or f"[script_numbers] ok: {len(tables.stats)} stats, "
              f"{sum(map(bool, tables.events.values()))} events with arguments, every type a header's")
        return bool(problems)
    if not args.file.is_file():
        print(f"[script_numbers] {args.file} is missing (extract the ROM first)")
        return 1
    found = census(tables, args.file.read_bytes())
    rows = found[args.level]
    if args.chunk is not None:
        for r in sorted((r for r in rows if r["chunk"] == args.chunk), key=lambda r: r["at"]):
            unit = (r["means"] or {}).get("unit") or (r["means"] or {}).get("type") or ""
            print(f"+0x{r['at']:04X} {r['value']:>8} {r['kind']:8} {r['name'] or unit}  [{r['where']}]")
    elif args.source:
        hits = collections.defaultdict(list)
        for r in rows:
            if r["where"] == args.source:
                hits[r["value"], r["kind"], r["name"]].append(r["chunk"])
        for (value, kind, name), chunks in sorted(hits.items(), key=lambda kv: kv[0][0]):
            seen = sorted(set(chunks))
            print(f"{value:>8} {kind:8} {name or '':40} x{len(chunks):<5} in {seen[:12]}{' ..' if len(seen) > 12 else ''}")
    else:
        print_counts(found)
        left = collections.Counter(r["where"] for r in rows if r["kind"] in ("bare", "no name"))
        print(f"\n{args.level}: the sources with the most numbers nothing names, of {len(left):,}")
        for where, count in left.most_common(args.sources):
            print(f"  {count:>6,}  {where}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
