"""The script bank's chunks (rom/script/Script.bin, a resource bank: romdata.bank) as text: each chunk, a RIFF
"SCR " file, decodes to its assembly text with tools/script_dis.py (the disassembler and assembler of the script
VM's code, docs/systems/script-vm.md), which builds it back byte for byte."""

from __future__ import annotations

import functools
import re

from kiloflop.codecs.base import Codec, DataError


def is_script(data: bytes) -> bool:
    return data[:4] == b"RIFF" and data[8:12] == b"SCR "


@functools.cache
def tables():
    """script_dis (in tools/, beside this package) and its command and id tables, loaded once."""
    import script_dis  # tools/ is on the path of every tool that imports romdata

    commands = script_dis.load_commands()
    by_name = {r["name"].removeprefix("SCRIPT_CMD_"): n for n, r in commands.items()}
    return script_dis, commands, by_name, script_dis.load_ids()


class ScriptChunk(Codec):
    name = "script"
    page = "bank"
    media = True
    title = "Script: a chunk as assembly text"

    def decode_as(self, data, name):
        m = re.fullmatch(r"0*(\d+)\.bin", name)
        chunk = int(m.group(1)) if m else 0
        dis, commands, _by_name, ids = tables()
        file = f"{chunk:04d}.s"
        try:
            text = dis.disassemble(data, chunk, commands, ids)
        except dis.FormatError as e:
            raise DataError(f"{self.name}: {e}") from e
        return {"format": self.name, "file": file}, {file: text.encode("utf-8")}

    def decode(self, data):
        return self.decode_as(data, "")

    def encode(self, doc, files):
        name = doc.get("file")
        if name not in files:
            raise DataError(f"file: no script text {name!r}")
        dis, _commands, by_name, _ids = tables()
        try:
            _chunk, raw = dis.assemble(files[name].decode("utf-8"), by_name)
        except (dis.FormatError, UnicodeDecodeError, KeyError, ValueError) as e:
            raise DataError(f"{name}: {e}") from e
        return raw
