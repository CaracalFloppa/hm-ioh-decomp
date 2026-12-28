"""Edit the game's data files as text and pictures, and build them back into a ROM.

    python tools/rom_data.py list                   every data file, and what kind of file it is
    python tools/rom_data.py decode [PATH ...]      your ROM's data files -> decoded/, as YAML, PNG, WAV and text
    python tools/rom_data.py rom                    the game with your edited files -> build/ioh-data.nds
    python tools/rom_data.py rom --built-code       the same, with the code that `ninja rom` last built

PATH is a file's path in the ROM, such as rom/item/ItemDataBaseU.bin. docs/formats/ describes every format.

`decode` gives each file it writes the time of the ROM's file that it came from, and each folder too. A file with another
time is one you edited. Only those are built again; everything else goes into the ROM as it was.
"""
from __future__ import annotations

import argparse
import os
import shutil
from concurrent.futures import ProcessPoolExecutor
from functools import partial
from pathlib import Path

import yaml
from kiloflop.build.rom import fill_in_checksums
from kiloflop.codecs.base import DataError
from kiloflop.errors import UserError, run
from kiloflop.game import Game
from kiloflop.tools import dsd_path, run_program
from romdata import formats, tree


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list")
    decode_arguments = commands.add_parser("decode")
    decode_arguments.add_argument("paths", nargs="*", metavar="PATH")
    decode_arguments.add_argument("--force", action="store_true", help="also replace the files you edited")
    commands.add_parser("rom").add_argument("--built-code", action="store_true")
    arguments = parser.parse_args()

    game = Game.find()
    files, decoded = game.unpacked_rom / "files", game.root / "decoded"
    if not files.is_dir():
        raise UserError(f"There is no unpacked ROM in {game.unpacked_rom}.",
                        "Run `kiloflop setup PATH` with the path of your own dump.")
    if arguments.command == "list":
        for path in data_files(files):
            print(f"{path:48} {codec_of(files, path).title}")
    elif arguments.command == "decode":
        decode(files, decoded, arguments.paths, arguments.force)
    else:
        build_rom(game, files, decoded, arguments.built_code)


def codec_of(files: Path, path: str):
    return formats.codec_for(path, (files / path).read_bytes())


def data_files(files: Path) -> list[str]:
    paths = sorted(path.relative_to(files).as_posix() for path in files.rglob("*") if path.is_file())
    return [path for path in paths if codec_of(files, path) is not None]


def yaml_of(decoded: Path, path: str) -> Path:
    return decoded / f"{path}.yaml"


def parts_of(yaml_file: Path) -> list[Path]:
    """All that a decoded file consists of: its YAML, and the folder of its parts with everything in it."""
    folder = tree.files_dir(yaml_file)
    return [yaml_file, *([folder, *folder.rglob("*")] if folder.is_dir() else [])]


def is_edited(files: Path, decoded: Path, path: str) -> bool:
    yaml_file = yaml_of(decoded, path)
    if not yaml_file.exists():
        return False
    # In whole seconds: not every disk keeps more.
    original = int((files / path).stat().st_mtime)
    return any(int(part.stat().st_mtime) != original for part in parts_of(yaml_file))


def decode(files: Path, decoded: Path, paths: list[str], force: bool) -> None:
    known = data_files(files)
    if unknown := [path for path in paths if path not in known]:
        raise UserError(f"{unknown[0]} is not one of the ROM's data files.",
                        "`python tools/rom_data.py list` shows their paths.")
    paths = paths or known
    if not force and (edited := [path for path in paths if is_edited(files, decoded, path)]):
        raise UserError(f"You edited {', '.join(edited[:5])}{' and others' if len(edited) > 5 else ''}. Decoding would "
                        "replace that with what the ROM has.", "Add --force if that is what you want.")
    with ProcessPoolExecutor() as pool:
        list(pool.map(partial(decode_file, files, decoded), paths, chunksize=8))
    print(f"{len(paths)} files are in {decoded}.")


def decode_file(files: Path, decoded: Path, path: str) -> None:
    codec = codec_of(files, path)
    yaml_file = yaml_of(decoded, path)
    tree.write(tree.decode(codec, (files / path).read_bytes(), path, tree.cells_of(files, path)), yaml_file,
               f"{path}: {codec.title}\nFormat: docs/formats/{codec.doc_page()}.md. Comments are for reading only.\n")
    time = int((files / path).stat().st_mtime)
    for part in reversed(parts_of(yaml_file)):          # a folder after what is in it
        os.utime(part, (time, time))


def build_rom(game: Game, files: Path, decoded: Path, built_code: bool) -> None:
    edited = [path for path in data_files(files) if is_edited(files, decoded, path)]
    work = game.build / "data"
    shutil.rmtree(work, ignore_errors=True)
    copy_as_links(files, work / "files")
    for path in edited:
        try:
            contents = tree.build(yaml_of(decoded, path), codec_of(files, path))
        except DataError as error:
            raise UserError(str(error)) from error
        target = work / "files" / path
        target.unlink()                                 # first, because it is a link to the ROM's file
        target.write_bytes(contents)
        print(f"Built {path}")

    code = game.build / "link/build/rom_config.yaml" if built_code else game.unpacked_rom / "config.yaml"
    if not code.is_file():
        raise UserError(f"{code} does not exist.", "Run `ninja rom` first: it builds the game's code.")
    config = work / "rom_config.yaml"
    settings = with_full_paths(yaml.safe_load(code.read_text(encoding="utf-8")), code.parent)
    config.write_text(yaml.safe_dump({**settings, "files_dir": str(work / "files")}), encoding="utf-8")
    rom = game.build / f"{game.name}-data.nds"
    run_program(dsd_path(game.toolchain), "rom", "build", "--config", config, "--rom", rom)
    contents = bytearray(rom.read_bytes())
    fill_in_checksums(contents, game.read_rom())
    rom.write_bytes(contents)
    print(f"{rom} " + ("is the original game, byte for byte." if contents == game.read_rom() else
                       f"is ready, with {len(edited)} edited data file{'' if len(edited) == 1 else 's'}."))


def copy_as_links(source: Path, target: Path) -> None:
    """A copy of a folder that takes no space: each file is another name for the one in `source`."""
    try:
        shutil.copytree(source, target, copy_function=os.link)
    except OSError:                                     # this disk has no such links
        shutil.rmtree(target, ignore_errors=True)
        shutil.copytree(source, target)


def with_full_paths(settings: dict, folder: Path) -> dict:
    """dsd takes the paths in its config as relative to the config's own folder, and ours is in another one."""
    def full(value):
        if isinstance(value, dict):
            return {key: full(item) for key, item in value.items()}
        return str(folder / value) if isinstance(value, str) and (folder / value).exists() else value
    return full(settings)


if __name__ == "__main__":
    run(main)
