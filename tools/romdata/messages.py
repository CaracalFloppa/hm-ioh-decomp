"""The message bank, rom/mes/MessageDataUS.bin: a resource bank (romdata.bank) of 128 subfiles, read by
MessageManager::text_load (src/system/text/MessageManager.cpp). A subfile:

    u16 count
    u16 offsets[count + 1]   message i's text runs from offsets[i] to offsets[i + 1] (MessageSegmentHeader)
    u16 ids[count]           text_get searches them for the id it is asked for
    the texts, each NUL-terminated, then zero bytes to a multiple of four

A decoded bank lists each subfile's messages as {id, text}; the text is the bytes without the NUL, one character
per byte (the game's own codes, @n, @p .., stay as they are). The game's text comes from your ROM: it stays in the
decoded tree and is never part of this repository. rom/mes/ItemMessage.bin is one subfile of the same form, in
Shift-JIS, its texts without NULs."""

from __future__ import annotations

import struct

from kiloflop.codecs.base import Codec, DataError, items_of
from kiloflop.codecs.yamlout import Note
from . import bank
from .layout import TEXT_ENCODING


def decode_text(raw: bytes, encoding: str):
    """`raw` as text in `encoding` when it encodes back to the same bytes, else {hex: ...}."""
    try:
        text = raw.decode(encoding)
        if text.encode(encoding) == raw:
            return text
    except UnicodeError:
        pass
    return {"hex": raw.hex()}


def encode_text(value, encoding: str, where: str) -> bytes:
    if isinstance(value, dict) and set(value) == {"hex"}:
        return bytes.fromhex(value["hex"])
    if not isinstance(value, str):
        raise DataError(f"{where}: text or {{hex: ..}} expected")
    try:
        return value.encode(encoding)
    except UnicodeEncodeError as e:
        raise DataError(f"{where}: a character {encoding} cannot write") from e


def decode_subfile(seg: bytes, where: str, terminated: bool = True, encoding: str = TEXT_ENCODING) -> list[dict]:
    """A subfile's messages; `terminated`: each text ends in a NUL (the message bank), else they abut
    (ItemMessage.bin)."""
    if len(seg) < 2:
        raise DataError(f"{where}: too short")
    n = struct.unpack_from("<H", seg, 0)[0]
    head = 2 + 4 * n + 2
    if head > len(seg):
        raise DataError(f"{where}: {n} messages run past the end")
    offsets = struct.unpack_from(f"<{n + 1}H", seg, 2)
    ids = struct.unpack_from(f"<{n}H", seg, 4 + 2 * n)
    out = []
    for i in range(n):
        raw = seg[head + offsets[i]:head + offsets[i + 1]]
        if terminated:
            if not raw.endswith(b"\0") or b"\0" in raw[:-1]:
                raise DataError(f"{where}: message {i} is not one NUL-terminated text")
            raw = raw[:-1]
        out.append({"id": ids[i], "text": decode_text(raw, encoding)})
    return out


def encode_subfile(messages: list, where: str, terminated: bool = True, encoding: str = TEXT_ENCODING) -> bytes:
    texts, ids = bytearray(), []
    offsets = [0]
    for i, m in enumerate(messages):
        if not isinstance(m, dict) or not isinstance(m.get("id"), int) or "text" not in m:
            raise DataError(f"{where}[{i}]: {{id: <number>, text: <text>}} expected")
        raw = encode_text(m["text"], encoding, f"{where}[{i}]")
        if terminated and b"\0" in raw:
            raise DataError(f"{where}[{i}]: the text holds a NUL")
        texts += raw + (b"\0" if terminated else b"")
        offsets.append(len(texts))
        ids.append(m["id"])
    if len(texts) > 0xFFFF or not all(0 <= i <= 0xFFFF for i in ids):
        raise DataError(f"{where}: the offsets and ids are u16: at most 65,535 bytes of text, ids 0..65535")
    out = struct.pack(f"<H{len(offsets)}H{len(ids)}H", len(ids), *offsets, *ids) + texts
    return bytes(out) + (bytes(-len(out) % 4) if terminated else b"")


class MessageBank(Codec):
    name = "MessageData"
    title = "Text: the message bank"

    def decode(self, data):
        subfiles = []
        for i, seg in enumerate(bank.decode(data, self.name)):
            messages = decode_subfile(seg, f"subfile {i}")
            if encode_subfile(messages, f"subfile {i}") != seg:
                raise DataError(f"{self.name}: subfile {i} does not build back the same")
            subfiles.append(Note({"messages": messages}, f"subfile {i}"))
        return {"format": self.name, "subfiles": subfiles}, {}

    def encode(self, doc, files):
        segs = []
        for i, sub in enumerate(items_of(doc, "subfiles")):
            if not isinstance(sub, dict):
                raise DataError(f"subfiles[{i}]: a mapping with `messages:` expected")
            segs.append(encode_subfile(items_of(sub, "messages"), f"subfiles[{i}].messages"))
        return bank.encode(segs)


class ItemMessages(Codec):
    """rom/mes/ItemMessage.bin: one subfile of the message form whose texts abut, with no NUL and no padding, in
    Shift-JIS: the Japanese item names and descriptions, left on the US cartridge (no code in the decomp names it)."""

    name = "ItemMessage"
    page = "MessageData"
    title = "Text: the Japanese item text"

    def decode(self, data):
        messages = decode_subfile(data, self.name, terminated=False, encoding="cp932")
        if encode_subfile(messages, self.name, terminated=False, encoding="cp932") != data:
            raise DataError(f"{self.name}: the file does not build back the same")
        return {"format": self.name, "messages": messages}, {}

    def encode(self, doc, files):
        return encode_subfile(items_of(doc, "messages"), "messages", terminated=False, encoding="cp932")
