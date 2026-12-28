#!/usr/bin/env python3
"""Script.bin's scripts as text and back: a disassembler that names every command call and its arguments, and an
assembler that turns the text back into the same bytes.

    python tools/script_dis.py --check              # every chunk: text and back, byte for byte; the arguments shown
    python tools/script_dis.py 759                  # print chunk 759
    python tools/script_dis.py --out build/scripts  # one .s file per chunk (never commit them: game data)
    python tools/script_dis.py --assemble build/scripts --to build/Script.bin

The file is the game's (ioh/extract/files/rom/script/Script.bin, from your ROM): nothing this tool prints or
writes may be committed.

Script.bin (DSFarmScriptPlayer::start_event; docs/systems/script-vm.md): a u32 count, count u32 chunk offsets (chunk i
ends where i + 1 starts; the last one may be empty), then the chunks. A chunk is RIFF "SCR " (its size counts the
whole chunk, the 8-byte header too) with CODE (u32 code size + the code), JUMP (the `switch` tables) and "STR "
subchunks. ScriptVm::parse moves from subchunk to subchunk by each one's size as written and reads their words
whole, so each is a multiple of 4 bytes long, its padding counted in its size. JUMP: u32 n, n u32 block
offsets from byte 4, then the blocks {u32 count, u32 default target (0xFFFFFFFF none), count (u32 key, u32 target)}
in key order. Every retail STR table is empty.

The instructions (ScriptVm::execute): one opcode byte (bit 7 = relative operand, which no retail script uses) and an
operand of 0, 1, 2 or 4 bytes. The command call `call` (0x21) names its command from enum ScriptCommand and, from
config/script_commands.json, each argument the code before it pushed: its name and,
for a constant of an enum of the headers, the constant's name (ITEM_TURNIP, FACING_DOWN .., EXPRESSION_HAPPY ..).
The text form:

    .chunk 759
    .code
    L_0000: push8   3
            push16  21
            call    TEXT_SHOW_TYPED                 ; bank = 3 MSG_..., id = 21
            jeq     L_0040
            switch  0
            end
    .jump 0 default L_0040
            case 1 L_0012
    .strings 0
    .end

Labels are code offsets (L_<hex>; L_END is the code's end). A line's `;` comment is ignored by the assembler, so the way
back to the bytes says nothing about it: --check also follows the stack along every path (`wrong_values`) and compares
each argument shown with what the call takes. A `?` is an argument that was pushed before a label.

What the game can run (`limits`; --check holds retail to it, --assemble refuses a Script.bin that breaks it): a chunk
of at most SEGMENT_MAX bytes (the player's 19,456-byte buffer less the header ScriptVm::parse reads past the end),
subchunks a multiple of 4 long, a JUMP subchunk wherever there is a `switch`, each switch's table number below the
JUMP count, and each table's cases in key order (the switch's binary search). docs/systems/script-vm.md, For modders.
"""

from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from pathlib import Path

DECOMP = Path(__file__).resolve().parents[1]
SCRIPT_BIN = DECOMP / "ioh" / "extract" / "files" / "rom" / "script" / "Script.bin"
TABLE = DECOMP / "config" / "script_commands.json"
INCLUDE = DECOMP / "common" / "include"
IDS = DECOMP / "common" / "include" / "common"
BOUND = re.compile(r"_(?:COUNT|MAX|NUM|LAST|END)$")      # a constant that ends an enum

# ScriptVm::execute's opcodes: mnemonic, operand bytes (signed for push8 / push16).
OPCODES = {
    0x00: ("nop", 0), 0x01: ("setvar", 0), 0x02: ("addvar", 0), 0x03: ("subvar", 0), 0x04: ("mulvar", 0),
    0x05: ("divvar", 0), 0x06: ("modvar", 0), 0x07: ("add", 0), 0x08: ("sub", 0), 0x09: ("mul", 0),
    0x0A: ("div", 0), 0x0B: ("mod", 0), 0x0C: ("land", 0), 0x0D: ("lor", 0), 0x0E: ("inc", 0), 0x0F: ("dec", 0),
    0x10: ("neg", 0), 0x11: ("not", 0), 0x12: ("cmp", 0), 0x13: ("pushvar", 4), 0x14: ("popvar", 4),
    0x15: ("dup", 0), 0x16: ("drop", 0), 0x17: ("push32", 4), 0x18: ("jmp", 4), 0x19: ("jlt", 4),
    0x1A: ("jle", 4), 0x1B: ("jeq", 4), 0x1C: ("jne", 4), 0x1D: ("jge", 4), 0x1E: ("jgt", 4),
    0x1F: ("jmpstack", 0), 0x20: ("end", 0), 0x21: ("call", 4), 0x22: ("push16", 2), 0x23: ("push8", 1),
    0x24: ("switch", 4),
}
MNEMONIC = {name: op for op, (name, _w) in OPCODES.items()}
BRANCHES = {0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E}
NO_DEFAULT = 0xFFFFFFFF
# DSFarmScriptPlayer's script_buffer_size (19,456) less one 8-byte subchunk header: parse reads one header past a
# chunk's end, and only inside the buffer is that header the cleared buffer's zeros.
SEGMENT_MAX = 19456 - 8
# The ID types whose constants a call's arguments are shown by, and the header and enum that hold them.
ID_HEADERS = {
    "ItemId": ("item_ids.hpp", "ItemId"), "NpcId": ("npc_ids.hpp", "NpcId"), "EventId": ("event_ids.hpp", "EventId"),
    "MapId": ("map_ids.hpp", "MapId"), "GameStatId": ("game_stat_ids.hpp", "GameStatId"),
    "MessageBank": ("message_ids.hpp", "MessageBank"),
    "SceneId": ("../game/field/scene_request.hpp", "SceneId"),
}


class FormatError(Exception):
    pass


# ------------------------------------------------------------------------------------------------------------------
# The container and the chunks
# ------------------------------------------------------------------------------------------------------------------

def split_container(data: bytes) -> list[bytes]:
    count = struct.unpack_from("<I", data, 0)[0]
    offsets = list(struct.unpack_from(f"<{count}I", data, 4))
    return [data[offsets[i]:offsets[i + 1] if i + 1 < count else len(data)] for i in range(count)]


def join_container(chunks: list[bytes]) -> bytes:
    pos, offsets = 4 + 4 * len(chunks), []
    for raw in chunks:
        offsets.append(pos)
        pos += len(raw)
    return struct.pack(f"<I{len(chunks)}I", len(chunks), *offsets) + b"".join(chunks)


def subchunks(raw: bytes) -> list[tuple[str, bytes]]:
    if raw[:4] != b"RIFF" or raw[8:12] != b"SCR ":
        raise FormatError(f"not a RIFF SCR chunk: {raw[:12]!r}")
    if struct.unpack_from("<I", raw, 4)[0] != len(raw):
        raise FormatError("the RIFF size is not the chunk's")
    out, p = [], 12
    while p < len(raw):
        if p + 8 > len(raw):
            raise FormatError("a subchunk header runs past the chunk (a size that is not the padded payload's)")
        tag, size = raw[p:p + 4].decode("latin1"), struct.unpack_from("<I", raw, p + 4)[0]
        out.append((tag, raw[p + 8:p + 8 + size]))
        p += 8 + size
    if p != len(raw):
        raise FormatError("the last subchunk overruns the chunk")
    return out


def join_subchunks(subs: list[tuple[str, bytes]]) -> bytes:
    """The chunk: each payload padded with zeros to a multiple of 4, the padding counted in its size."""
    body = bytearray(b"SCR ")
    for tag, payload in subs:
        padded = payload + b"\0" * (-len(payload) % 4)
        body += tag.encode("latin1") + struct.pack("<I", len(padded)) + padded
    return b"RIFF" + struct.pack("<I", 8 + len(body)) + bytes(body)


def limits(raw: bytes, chunk: int) -> list[str]:
    """What in one chunk the game cannot run as written (empty: nothing)."""
    if not raw:
        return []
    out = []
    if len(raw) > SEGMENT_MAX:
        out.append(f"chunk {chunk}: {len(raw):,} bytes, over {SEGMENT_MAX:,}")
    if len(raw) < 12 or struct.unpack_from("<I", raw, 4)[0] != len(raw):
        out.append(f"chunk {chunk}: the RIFF size is not the chunk's length")
        return out
    p, subs = 12, {}
    while p + 8 <= len(raw):
        tag, size = raw[p:p + 4].decode("latin1"), struct.unpack_from("<I", raw, p + 4)[0]
        if size % 4:
            out.append(f"chunk {chunk}: subchunk {tag!r} is {size} bytes, not a multiple of 4")
        subs.setdefault(tag, raw[p + 8:p + 8 + size])
        p += 8 + size
    if p != len(raw):
        out.append(f"chunk {chunk}: the subchunks do not end at the chunk's end")
    if "CODE" not in subs:
        return out + [f"chunk {chunk}: no CODE subchunk"]
    switches = [(o, v) for o, op, v in decode(subs["CODE"][4:], chunk) if op == 0x24]
    tables = decode_jump(subs["JUMP"], chunk) if "JUMP" in subs else None
    for o, v in switches:
        if tables is None:
            out.append(f"chunk {chunk}: switch at +0x{o:X} with no JUMP subchunk")
        elif not 0 <= v < len(tables):
            out.append(f"chunk {chunk}: switch at +0x{o:X} uses table {v} of {len(tables)}")
    for k, (_default, pairs) in enumerate(tables or []):
        keys = [key for key, _t in pairs]
        if keys != sorted(keys):
            out.append(f"chunk {chunk}: JUMP table {k}'s cases are not in key order")
    return out


# ------------------------------------------------------------------------------------------------------------------
# Names: the command table and the ID constants
# ------------------------------------------------------------------------------------------------------------------

def load_commands() -> dict[int, dict]:
    return {r["number"]: r for r in json.loads(TABLE.read_text(encoding="utf-8"))["commands"]}


def enum_values(text: str, enum: str) -> dict[int, str]:
    """An enum's values in a header's text: value -> its first constant."""
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    m = re.search(r"\benum\s+" + enum + r"\s*(?::\s*\w+\s*)?\{([^{}]*)\}", text)
    names: dict[int, str] = {}
    if m:
        value = -1
        for item in m.group(1).split(","):
            im = re.match(r"\s*([A-Z_][A-Z0-9_]*)\s*(?:=\s*(-?(?:0x[0-9A-Fa-f]+|\d+)))?\s*$", item)
            if not im:
                continue
            value = int(im.group(2), 0) if im.group(2) else value + 1
            names.setdefault(value, im.group(1))
    return names


# The runs of game stats the code reads as a base constant plus an offset enum (game_stat_ids.hpp): each base of the
# prefix starts a run, one stat for each constant of the enum (its _COUNT left out). A stat of a run is shown as
# `BASE + OFFSET`, the run's first one too (`STAT_HEART_EVENTS_MARK + HEART_PURPLE_SEEN`).
STAT_RUNS = (("STAT_HEART_EVENTS_", "HeartEventFlag"), ("STAT_RIVAL_EVENTS_", "RivalCoupleFlag"),
             ("STAT_RIVAL_DAYS_", "RivalCouple"))


def stat_run_names(text: str, stats: dict[int, str]) -> dict[int, str]:
    """The run stats' names, `BASE + OFFSET`, for the stats no constant of their own names."""
    out: dict[int, str] = {}
    for prefix, enum in STAT_RUNS:
        offsets = {k: v for k, v in enum_values(text, enum).items() if not v.endswith("_COUNT")}
        for base, name in stats.items():
            if not name.startswith(prefix):
                continue
            for k, offset in offsets.items():
                if k == 0 or base + k not in stats:
                    out[base + k] = f"{name} + {offset}"
    return out


def load_ids() -> dict[str, dict[int, str]]:
    """Per ID type: value -> constant name (the first constant of a value); a game stat of a run (STAT_RUNS) by its
    run's base and offset."""
    out: dict[str, dict[int, str]] = {}
    for idtype, (header, enum) in ID_HEADERS.items():
        text = (IDS / header).read_text(encoding="utf-8")
        out[idtype] = enum_values(text, enum)
        if idtype == "GameStatId":
            out[idtype].update(stat_run_names(text, out[idtype]))
    return out


def load_enums() -> dict[str, dict[int, str]]:
    """Per enum of the headers: value -> its first constant that is no bound; the ID types as load_ids has them, and
    the sound labels (SoundLabel), which are #defines."""
    out: dict[str, dict[int, str]] = {}
    for path in sorted(INCLUDE.rglob("*.h*"), key=lambda path: path.parts):
        text = re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(errors="replace"), flags=re.S)
        for m in re.finditer(r"\benum\s+(\w+)\s*(?::\s*\w+\s*)?\{([^{}]*)\}", text):
            values = enum_values(f"enum {m.group(1)} {{{m.group(2)}\n}};", m.group(1))
            if values:
                out.setdefault(m.group(1), {k: v for k, v in values.items() if not BOUND.search(v)})
    out["SoundLabel"] = {}
    sounds = (INCLUDE / "common" / "sound_labels.hpp").read_text(encoding="utf-8")
    for m in re.finditer(r"^\s*#\s*define\s+((?:SEQ|STRM)_\w+)\s+(\d+|0x[0-9A-Fa-f]+)", sounds, re.M):
        out["SoundLabel"].setdefault(int(m.group(2), 0), m.group(1))
    out.update({k: dict(v) for k, v in load_ids().items()})
    return out


# ------------------------------------------------------------------------------------------------------------------
# Disassembly
# ------------------------------------------------------------------------------------------------------------------

def decode(code: bytes, chunk: int) -> list[tuple[int, int, int | None]]:
    """The instructions: (offset, opcode byte, operand)."""
    out, p = [], 0
    while p < len(code):
        op = code[p]
        if op & 0x80:
            raise FormatError(f"chunk {chunk}: +0x{p:X} has a relative operand (no retail script does)")
        if op not in OPCODES:
            raise FormatError(f"chunk {chunk}: +0x{p:X} opcode 0x{op:02X} is not one ScriptVm::execute takes")
        width = OPCODES[op][1]
        if p + 1 + width > len(code):
            raise FormatError(f"chunk {chunk}: +0x{p:X} runs past the code")
        fmt = {0: None, 1: "<b", 2: "<h", 4: "<I"}[width]
        out.append((p, op, struct.unpack_from(fmt, code, p + 1)[0] if fmt else None))
        p += 1 + width
    return out


def decode_jump(payload: bytes, chunk: int) -> list[tuple[int, list[tuple[int, int]]]]:
    """The switch tables: [(default target, [(key, target)])]; they must lie back to back from the offset table."""
    n = struct.unpack_from("<I", payload, 0)[0]
    offsets = struct.unpack_from(f"<{n}I", payload, 4)
    blocks, pos = [], 4 * n
    for i, off in enumerate(offsets):
        if off != pos:
            raise FormatError(f"chunk {chunk}: JUMP block {i} is not where the one before it ends")
        count, default = struct.unpack_from("<II", payload, 4 + off)
        pairs = [struct.unpack_from("<iI", payload, 4 + off + 8 + 8 * k) for k in range(count)]
        blocks.append((default, pairs))
        pos += 8 + 8 * count
    if 4 + pos != len(payload):
        raise FormatError(f"chunk {chunk}: JUMP has {len(payload) - 4 - pos} bytes after its blocks")
    return blocks


def label(target: int, code_len: int, starts: set[int]) -> str:
    if target == code_len:
        return "L_END"
    if target in starts:
        return f"L_{target:04X}"
    raise FormatError(f"a branch to 0x{target:X} is not an instruction")


def result_word(slot: dict) -> str:
    """What a listing calls a result: its enum, `bool`, a number's unit, else its C type."""
    return slot.get("unit") or slot.get("type") or slot["ctype"]


def show_value(value: int | str, idtype: str | None, ids: dict[str, dict[int, str]]) -> str:
    if not isinstance(value, int):
        return value
    name = ids.get(idtype or "", {}).get(value)
    return f"{value} {name}" if name else str(value)


def disassemble(raw: bytes, chunk: int, commands: dict[int, dict], ids: dict[str, dict[int, str]],
                stats: dict | None = None) -> str:
    lines = [f".chunk {chunk}"]
    if not raw:
        return "\n".join(lines + [".empty", ".end"]) + "\n"
    subs = subchunks(raw)
    code_payload = next((p for t, p in subs if t == "CODE"), b"")
    code = code_payload[4:]
    insns = decode(code, chunk)
    starts = {off for off, _op, _v in insns}
    targets = {v for _o, op, v in insns if op in BRANCHES}
    jumps = []
    for tag, payload in subs:
        if tag == "JUMP":
            jumps = decode_jump(payload, chunk)
            for default, pairs in jumps:
                targets |= {t for _k, t in pairs} | ({default} if default != NO_DEFAULT else set())
    for tag, payload in subs:
        if tag == "CODE":
            if struct.unpack_from("<I", payload, 0)[0] != len(code):
                lines.append(f".code_size {struct.unpack_from('<I', payload, 0)[0]}")
            lines.append(".code")
            stack: list[tuple[int | str, int]] = []      # (value or description, offset of the push)
            for off, op, v in insns:
                if off in targets:
                    stack = []                                # a branch target: what is on the stack is unknown
                name = OPCODES[op][0]
                text = f"{f'L_{off:04X}:' if off in targets else '':<8}{name:<8}"
                comment = ""
                if op in BRANCHES:
                    text += label(v, len(code), starts)
                elif op == 0x21:
                    row = commands.get(v)
                    if row is None:
                        text += f"0x{v:X}"
                        comment = "not a command"
                        stack = []
                    else:
                        text += row["name"].removeprefix("SCRIPT_CMD_")
                        pops = row["pops"]
                        count = row["pop_count"] if isinstance(row["pop_count"], int) else len(pops)
                        args = []
                        for k, p in enumerate(pops[:count]):
                            value = stack.pop()[0] if stack else "?"
                            idtype = p.get("type")
                            args.append((p["name"], show_value(value, idtype, ids), idtype or p["ctype"]))
                            if stats is not None:
                                stats["args"] += 1
                                stats["known"] += isinstance(value, int)
                        comment = ", ".join(f"{n} = {val}" for n, val, _t in reversed(args))
                        comment = comment.strip()
                        for res in row["results"]:
                            stack.append((res["name"], off))
                            comment = f"{comment} -> {result_word(res)} {res['name']}".strip()
                        if stats is not None:
                            stats["calls"] += 1
                elif op == 0x24:
                    text += str(v)
                    if stack:
                        stack.pop()
                elif v is not None:
                    text += str(v)
                # The stack's other effects, for the call arguments: constants and variables known, results named.
                if op in (0x17, 0x22, 0x23):
                    stack.append((v, off))
                elif op == 0x13:
                    stack.append((f"var{v}", off))
                elif op == 0x15:
                    stack.append(stack[-1] if stack else ("?", off))
                elif op in (0x14, 0x16, 0x1F) or op in BRANCHES - {0x18}:
                    stack = stack[:-1]
                elif 0x07 <= op <= 0x09 and len(stack) >= 2 and all(isinstance(e[0], int) for e in stack[-2:]):
                    a, b = stack[-2][0], stack[-1][0]
                    stack = stack[:-2] + [({0x07: a + b, 0x08: a - b, 0x09: a * b}[op], off)]
                elif op in (0x0E, 0x0F, 0x10) and stack and isinstance(stack[-1][0], int):
                    a = stack[-1][0]
                    stack = stack[:-1] + [({0x0E: a + 1, 0x0F: a - 1, 0x10: -a}[op], off)]
                elif 0x01 <= op <= 0x0D or op == 0x12:
                    stack = stack[:-2] + [("(expr)", off)]
                elif 0x0E <= op <= 0x11:
                    stack = stack[:-1] + [("(expr)", off)]
                lines.append(f"{text:<44}; {comment}" if comment else text.rstrip())
                if stats is not None:
                    stats["insns"] += 1
        elif tag == "JUMP":
            for i, (default, pairs) in enumerate(jumps):
                lines.append(f".jump {i} default " + ("none" if default == NO_DEFAULT else label(default, len(code), starts)))
                lines += [f"        case {k} {label(t, len(code), starts)}" for k, t in pairs]
            if not jumps:
                lines.append(".jump_tables 0")
        elif tag == "STR ":
            if payload == b"\0\0\0\0":
                lines.append(".strings 0")
            else:
                lines.append(f".str_raw {payload.hex()}")
        else:
            lines.append(f".sub {tag!r} {payload.hex()}")
    return "\n".join(lines + [".end"]) + "\n"


def stack_values(raw: bytes, chunk: int, commands: dict[int, dict]) -> dict[int, list[set[int | str]]]:
    """What each command call takes, by its offset: per argument, the last pushed first, every value that some path
    through the code leaves there, in disassemble's words (a number, `var3`, a result's name, `(expr)`)."""
    subs = dict(subchunks(raw))
    insns = decode(subs["CODE"][4:], chunk)
    jumps = decode_jump(subs["JUMP"], chunk) if "JUMP" in subs else []
    index = {off: i for i, (off, _op, _v) in enumerate(insns)}
    states: dict[int, tuple[frozenset, ...]] = {0: ()}     # the stack before each instruction
    taken: dict[int, list[set[int | str]]] = {}
    todo = [0]

    def flow(i: int, stack: list[frozenset]) -> None:
        if i >= len(insns):
            return
        new, old = tuple(stack), states.get(i)
        if old is not None:             # paths meet: compare from the top, as a few scripts leave a result behind
            depth = min(len(old), len(new))
            new = tuple(a | b for a, b in zip(old[len(old) - depth:], new[len(new) - depth:]))
        if new != old:
            states[i] = new
            todo.append(i)

    def fold(op: int, args: list[frozenset]) -> int | str:
        numbers = [next(iter(a)) for a in args if len(a) == 1 and isinstance(next(iter(a)), int)]
        if len(numbers) != len(args):
            return "(expr)"
        if len(numbers) == 2:
            a, b = numbers
            return {0x07: a + b, 0x08: a - b, 0x09: a * b}.get(op, "(expr)")
        return {0x0E: numbers[0] + 1, 0x0F: numbers[0] - 1, 0x10: -numbers[0]}.get(op, "(expr)")

    while todo:
        i = todo.pop()
        stack = list(states[i])
        off, op, v = insns[i]
        pop = lambda: stack.pop() if stack else frozenset("?")  # noqa: E731, B023
        if op in (0x17, 0x22, 0x23):
            stack.append(frozenset([v]))
        elif op == 0x13:
            stack.append(frozenset([f"var{v}"]))
        elif op == 0x15:
            top = pop()
            stack += [top, top]
        elif op in (0x14, 0x16):
            pop()
        elif 0x01 <= op <= 0x0D or op == 0x12:
            b, a = pop(), pop()
            stack.append(frozenset([fold(op, [a, b])]))
        elif 0x0E <= op <= 0x11:
            stack.append(frozenset([fold(op, [pop()])]))
        elif op in BRANCHES:
            if op != 0x18:
                pop()
            flow(index.get(v, len(insns)), stack)
            if op == 0x18:
                continue
        elif op == 0x24:
            pop()
            default, pairs = jumps[v]
            for target in {t for _k, t in pairs} | ({default} - {NO_DEFAULT}):
                flow(index.get(target, len(insns)), stack)
            continue
        elif op in (0x1F, 0x20):
            continue
        elif op == 0x21:
            row = commands[v]
            args = taken.setdefault(off, [set() for _ in row["pops"]])
            for values in args:
                values |= pop()
            stack += [frozenset([res["name"]]) for res in row["results"]]
        flow(i + 1, stack)
    return taken


def wrong_values(text: str, raw: bytes, chunk: int, commands: dict[int, dict]) -> list[str]:
    """The arguments in a chunk's text that are not what the call takes when the script runs."""
    if not raw:
        return []
    out = []
    lines = text.splitlines()
    first = lines.index(".code") + 1
    taken = stack_values(raw, chunk, commands)
    for (off, op, v), line in zip(decode(dict(subchunks(raw))["CODE"][4:], chunk), lines[first:]):
        if op != 0x21 or off not in taken or not commands[v]["pops"]:
            continue
        pops = commands[v]["pops"]
        shape = ", ".join(re.escape(p["name"]) + " = (.*?)" for p in reversed(pops))
        m = re.search(f"; {shape}(?: -> .*)?$", line)
        if not m:
            out.append(f"chunk {chunk}: +0x{off:X} does not show its arguments: {line.strip()}")
            continue
        for p, shown, values in zip(pops, reversed(m.groups()), taken[off]):
            number = re.match(r"-?\d+(?= |$)", shown)
            value = int(number.group()) if number else shown
            if value not in ("?", "(expr)") and values != {value}:
                real = " or ".join(sorted(map(str, values)))
                out.append(f"chunk {chunk}: +0x{off:X} shows {p['name']} = {shown}, but takes {real}")
    return out


# ------------------------------------------------------------------------------------------------------------------
# Assembly
# ------------------------------------------------------------------------------------------------------------------

def assemble(text: str, commands_by_name: dict[str, int]) -> tuple[int, bytes]:
    """One chunk's text -> (chunk number, chunk bytes)."""
    lines = [ln.split(";", 1)[0].rstrip() for ln in text.splitlines()]
    lines = [ln for ln in lines if ln.strip()]
    m = re.fullmatch(r"\.chunk (\d+)", lines[0])
    if not m:
        raise FormatError(f"a chunk starts with .chunk: {lines[0]!r}")
    chunk = int(m.group(1))
    if lines[1] == ".empty":
        return chunk, b""
    # First pass: the code's labels.
    insns, labels, pos, code_size = [], {}, 0, None
    subs: list[tuple[str, object]] = []
    jumps: list[list] = []
    section = None
    for ln in lines[1:]:
        if ln == ".end":
            break
        if ln.startswith(".code_size "):
            code_size = int(ln.split()[1])
            continue
        if ln == ".code":
            section = "code"
            subs.append(("CODE", None))
            continue
        if ln.startswith(".jump ") or ln == ".jump_tables 0":
            if section != "jump":
                subs.append(("JUMP", None))
            section = "jump"
            if ln.startswith(".jump "):
                jm = re.fullmatch(r"\.jump (\d+) default (\S+)", ln)
                jumps.append([jm.group(2), []])
            continue
        if ln == ".strings 0":
            subs.append(("STR ", b"\0\0\0\0"))
            continue
        if ln.startswith(".str_raw "):
            subs.append(("STR ", bytes.fromhex(ln.split()[1])))
            continue
        if ln.startswith(".sub "):
            sm = re.fullmatch(r"\.sub '(.{4})' ([0-9a-f]*)", ln)
            subs.append((sm.group(1), bytes.fromhex(sm.group(2))))
            continue
        if section == "jump":
            cm = re.fullmatch(r"\s+case (-?\d+) (\S+)", ln)
            jumps[-1][1].append((int(cm.group(1)), cm.group(2)))
            continue
        lm = re.fullmatch(r"(?:(L_[0-9A-F]+):)?\s+(\w+)\s*(\S*)", ln)
        if not lm:
            raise FormatError(f"chunk {chunk}: cannot read {ln!r}")
        if lm.group(1):
            labels[lm.group(1)] = pos
        op = MNEMONIC[lm.group(2)]
        insns.append((op, lm.group(3)))
        pos += 1 + OPCODES[op][1]
    labels["L_END"] = pos

    def target(name: str) -> int:
        if name not in labels:
            raise FormatError(f"chunk {chunk}: no label {name}")
        return labels[name]

    code = bytearray()
    for op, arg in insns:
        code.append(op)
        width = OPCODES[op][1]
        if not width:
            continue
        if op in BRANCHES:
            value = target(arg)
        elif op == 0x21:
            value = commands_by_name[arg] if arg in commands_by_name else int(arg, 0)
        else:
            value = int(arg, 0)
        code += (value & ((1 << (8 * width)) - 1)).to_bytes(width, "little")
    out = []
    for tag, payload in subs:
        if tag == "CODE":
            payload = struct.pack("<I", len(code) if code_size is None else code_size) + bytes(code)
        elif tag == "JUMP" and payload is None:
            n = len(jumps)
            offsets, blocks, at = [], bytearray(), 4 * n
            for default, pairs in jumps:
                offsets.append(at)
                block = struct.pack("<II", len(pairs), NO_DEFAULT if default == "none" else target(default))
                block += b"".join(struct.pack("<iI", k, target(t)) for k, t in pairs)
                blocks += block
                at += len(block)
            payload = struct.pack(f"<I{n}I", n, *offsets) + bytes(blocks)
        out.append((tag, payload))
    return chunk, join_subchunks(out)


# ------------------------------------------------------------------------------------------------------------------

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("chunks", nargs="*", type=int, help="chunk numbers to print")
    ap.add_argument("--file", type=Path, default=SCRIPT_BIN, help="Script.bin (default: the extract's)")
    ap.add_argument("--check", action="store_true",
                    help="every chunk: disassemble, assemble, compare the bytes, and the arguments shown with the stack")
    ap.add_argument("--out", type=Path, help="write one <chunk>.s per chunk into this folder")
    ap.add_argument("--assemble", type=Path, help="a folder of <chunk>.s files to build a Script.bin from")
    ap.add_argument("--to", type=Path, help="with --assemble: the Script.bin to write")
    args = ap.parse_args()
    if args.assemble and not args.to:
        ap.error("--assemble needs --to, the Script.bin to write")
    commands = load_commands()
    by_name = {r["name"].removeprefix("SCRIPT_CMD_"): n for n, r in commands.items()}
    if args.assemble:
        files = sorted(args.assemble.glob("*.s"), key=lambda p: int(p.stem))
        built = dict(assemble(p.read_text(encoding="utf-8"), by_name) for p in files)
        if sorted(built) != list(range(len(built))):
            print("[script_dis] the folder's chunks are not 0..n-1")
            return 1
        problems = [x for i in sorted(built) for x in limits(built[i], i)]
        if problems:
            print("[script_dis] the game cannot run these as written (docs/systems/script-vm.md, For modders):")
            for x in problems:
                print(f"  {x}")
            return 1
        args.to.write_bytes(join_container([built[i] for i in range(len(built))]))
        print(f"[script_dis] wrote {args.to}: {len(built)} chunks")
        return 0
    if not args.file.is_file():
        print(f"[script_dis] {args.file} is missing (extract the ROM first)")
        return 1
    data = args.file.read_bytes()
    chunks = split_container(data)
    ids = load_enums()
    if args.check:
        stats = {"insns": 0, "calls": 0, "args": 0, "known": 0}
        built, bad, wrong = [], [], []
        for i, raw in enumerate(chunks):
            text = disassemble(raw, i, commands, ids, stats)
            n, again = assemble(text, by_name)
            if n != i or again != raw:
                bad.append(i)
            built.append(again)
            wrong += wrong_values(text, raw, i, commands)
        unknown = sum(1 for i, raw in enumerate(chunks) if raw
                      for _o, op, v in decode(subchunks(raw)[0][1][4:], i) if op == 0x21 and v not in commands)
        problems = [x for i, raw in enumerate(chunks) for x in limits(raw, i)]
        if bad or join_container(built) != data or unknown or problems:
            print(f"[script_dis] {len(bad)} chunk(s) do not come back byte for byte: {bad[:20]}; "
                  f"{unknown} call(s) of a number no command has; {len(problems)} past the game's limits")
            for x in problems[:20]:
                print(f"  {x}")
            return 1
        if wrong:
            print(f"[script_dis] {len(wrong)} argument(s) are not shown as the game reads them:")
            for x in wrong[:20]:
                print(f"  {x}")
            return 1
        print(f"[script_dis] ok: {len(chunks)} chunks ({len(data):,} B) disassemble and assemble back byte for byte, "
              f"each within the game's limits; "
              f"{stats['insns']:,} instructions, {stats['calls']:,} command calls, every one named; "
              f"{stats['known']:,} of {stats['args']:,} arguments are constants the text names, "
              f"and none is shown wrong")
        return 0
    if args.out:
        args.out.mkdir(parents=True, exist_ok=True)
        for i, raw in enumerate(chunks):
            (args.out / f"{i}.s").write_text(disassemble(raw, i, commands, ids), encoding="utf-8", newline="\n")
        print(f"[script_dis] wrote {len(chunks)} chunks to {args.out}")
        return 0
    if missing := [i for i in args.chunks if not 0 <= i < len(chunks)]:
        ap.error(f"there is no chunk {missing[0]}: they are numbered 0 to {len(chunks) - 1}")
    for i in args.chunks or range(len(chunks)):
        sys.stdout.write(disassemble(chunks[i], i, commands, ids))
    return 0


if __name__ == "__main__":
    sys.exit(main())
