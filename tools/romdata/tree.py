"""A file decoded all the way down: a container's payloads are decoded in turn when a format covers them (an
archive entry that is a NITRO file, the LZ77 file inside the Wi-Fi utility's archive, the sound archive's wave
archives), so what is left of a file is YAML, the editable files the formats write (pictures, sounds, text) and
the payloads no format decodes yet, which stay bytes (a payload that is text, such as the build lists some archives
carry, is editable as it is).

On disk a decoded file is `<name>.yaml` and, beside it, `<name>.files/` with its payloads: a payload is the file of
its own name there, or, when it was decoded, `<payload>.yaml` and `<payload>.files/` in the same form. Building
reads a payload from its file when there is one, else builds it from its YAML, so a decoded payload can be swapped
for its raw bytes (delete the YAML and its folder, put the file in its place).

Every payload a format decodes is proven when it is decoded: written as YAML text, read back and built, it must give
the payload's bytes, or the decode fails, except where a format only guesses from the
bytes (an LZ77 stream outside the utility's ".l" files), where a payload that does not round-trip stays bytes."""

from __future__ import annotations

import shutil
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

import yaml

from kiloflop.codecs import yamlout
from kiloflop.codecs.base import Codec, DataError

from . import sprites
from .graphics import CharacterBlock

# libyaml's parser where PyYAML has it (its wheels do), else PyYAML's own: the same documents, read faster.
LOADER = getattr(yaml, "CSafeLoader", yaml.SafeLoader)


@dataclass
class Node:
    """A decoded file: its codec, its document, its payloads (bytes, or a decoded Node), and the bytes it was
    decoded from."""

    codec: Codec
    doc: dict
    files: dict[str, "bytes | Node"] = field(default_factory=dict)
    source: bytes = b""

    @property
    def size(self) -> int:
        return len(self.source)

    def raw(self) -> int:
        """The bytes left undecoded: payloads no format decodes (a format's own editable files are decoded, but for
        those it names `.raw`, bytes it keeps as they are),
        counted in this file's bytes: where the payloads hold more bytes than the file (a compressed file), each
        counts its share."""
        from . import formats

        total = held = 0
        for name, v in self.files.items():
            held += v.size if isinstance(v, Node) else len(v)
            if isinstance(v, Node):
                total += v.raw()
            elif (not self.codec.media or name.endswith(".raw")) and not formats.is_text(v, name):
                total += len(v)
        return total * self.size // held if held > self.size else total

    def editable(self) -> int:
        return self.size - self.raw()


def read_back(codec: Codec, doc: dict, files: Mapping[str, bytes], where: str) -> bytes:
    """`doc` written as YAML text, read back and built: what a decoded file that nobody edited builds to."""
    back = yaml.load(yamlout.dump(doc), Loader=LOADER)
    try:
        return codec.encode(back, files)
    except DataError as e:
        raise DataError(f"{where}: {e}") from e


def decode(codec: Codec, data: bytes, where: str = "", cells_file: bytes | None = None) -> Node:
    """`data` decoded by `codec`, then each payload by the format that covers it (romdata.formats.inner_codec).
    `cells_file` is the NCER file that goes with a picture (cells_of finds that of a file in the ROM)."""
    from . import formats  # formats imports the codecs, which do not import this module

    if isinstance(codec, CharacterBlock):
        doc, side = codec.decode_with_cells(data, cells_file)
    else:
        doc, side = codec.decode_as(data, where.rsplit("/", 1)[-1]) if where else codec.decode(data)
    beside = {} if codec.media else sprites.cells_beside(side)
    node = Node(codec, doc, {}, data)
    for name, payload in side.items():
        node.files[name] = payload
        if codec.media:
            continue
        found = formats.inner_codec(name, payload)
        if found is None:
            continue
        inner, strict = found
        here = f"{where}/{name}" if where else name
        try:
            sub = decode(inner, payload, here, beside.get(name, cells_file))
            built = read_back(inner, sub.doc, {n: v.source if isinstance(v, Node) else v
                                                 for n, v in sub.files.items()}, here)
            if built != payload:
                raise DataError(f"{here}: {inner.name} builds {len(built)} bytes that differ from the "
                                f"{len(payload)} it was decoded from")
        except DataError:
            if strict:
                raise
            continue
        node.files[name] = sub
    return node


def cells_of(files: Path, path: str) -> bytes | None:
    """The NCER file that goes with the picture at `path` in the ROM's folder `files`: the one of the same name."""
    cells = (files / path).with_suffix(".NCER")
    return cells.read_bytes() if path.endswith(".NCBR") and cells.is_file() else None


def encode(node: Node) -> bytes:
    """The bytes `node` builds to, its decoded payloads built first (each document as its YAML reads back)."""
    files = {n: encode(v) if isinstance(v, Node) else v for n, v in node.files.items()}
    return read_back(node.codec, node.doc, files, node.codec.name)


# --- on disk ------------------------------------------------------------------------------------------------------

def files_dir(yaml_path: Path) -> Path:
    """<name>.yaml's payload folder, <name>.files."""
    return yaml_path.with_name(yaml_path.name.removesuffix(".yaml") + ".files")


def inner_header(name: str, codec: Codec) -> str:
    return (f"{name}: {codec.title}\nFormat: docs/formats/{codec.doc_page()}.md. A payload of the file this folder "
            f"belongs to; it builds back with it. Comments are for reading only.\n")


def write(node: Node, yaml_path: Path, header: str) -> None:
    yaml_path.parent.mkdir(parents=True, exist_ok=True)
    yaml_path.write_text(yamlout.dump(node.doc, header), encoding="utf-8", newline="\n")
    fdir = files_dir(yaml_path)
    if fdir.is_dir():
        shutil.rmtree(fdir)  # a payload no longer in the file must not build back in
    for name, v in node.files.items():
        if isinstance(v, Node):
            write(v, fdir / (name + ".yaml"), inner_header(name, v.codec))
        else:
            out = fdir / name
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(v)


class DiskFiles(Mapping):
    """A payload folder as the codecs read it: name -> bytes, from the file or built from its YAML."""

    def __init__(self, fdir: Path):
        self.fdir = fdir

    def __getitem__(self, name: str) -> bytes:
        if not isinstance(name, str) or not name or name.startswith("/") or ".." in Path(name).parts:
            raise KeyError(name)
        p = self.fdir / name
        if p.is_file():
            return p.read_bytes()
        y = self.fdir / (name + ".yaml")
        if y.is_file():
            return build(y)
        raise KeyError(name)

    def __contains__(self, name) -> bool:
        try:
            self[name]
        except KeyError:
            return False
        return True

    def __iter__(self):
        return iter(())

    def __len__(self) -> int:
        return 0


def build(yaml_path: Path, codec: Codec | None = None) -> bytes:
    """The bytes the decoded file at `yaml_path` builds to. `codec` is the file's (by its path under files/); a
    payload's comes from its `format:` line."""
    from . import formats

    try:
        doc = yaml.safe_load(yaml_path.read_text(encoding="utf-8"))
    except yaml.YAMLError as e:
        mark = getattr(e, "problem_mark", None)
        loc = f":{mark.line + 1}:{mark.column + 1}" if mark is not None else ""
        detail = getattr(e, "problem", None) or str(e)
        raise DataError(f"{yaml_path}{loc}: invalid YAML: {detail}") from e
    if not isinstance(doc, dict):
        raise DataError(f"{yaml_path}: not a decoded file")
    if codec is None:
        codec = formats.codec_named(doc.get("format"))
        if codec is None:
            raise DataError(f"{yaml_path}: no format {doc.get('format')!r}")
    elif doc.get("format") != codec.name:
        raise DataError(f"{yaml_path.name} is not a `format: {codec.name}` file")
    try:
        return codec.encode(doc, DiskFiles(files_dir(yaml_path)))
    except DataError as e:
        raise DataError(f"{yaml_path}: {e}") from e
