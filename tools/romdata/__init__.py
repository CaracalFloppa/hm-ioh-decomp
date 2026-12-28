"""The game's data files as readable source: decode a file of your own extracted ROM to YAML and build it
back byte for byte (tools/rom_data.py is the command line, docs/formats/ the format pages). The DS's own formats
(the NITRO container, LZ77 and Huffman compression, the 3D files' dictionaries and textures, the sound archive,
WAV and PNG, the YAML writer) are Kiloflop's, in its `codecs`; these are the game's, built on them.

    layout.py      records described by the decomp's structs: fields, ids and flag names, the header check
    ids.py         the decomp's enums (item, npc, crop, forage ids) read from common/include: name-the-numbers values
    tables.py      the game tables: items, fish, shops, cooking, crops, the mine rolls, the record lists, and the
                   tables kept in archives (schedules, action patterns, appearances, the building schedule, drops)
    messages.py    the message bank (MessageDataUS.bin) and the Japanese item text (ItemMessage.bin): tooling
                   only, the game's text stays local
    maps.py        the maps' files: collision triangles and locators (ATR: .atr, .lot, the .ltr segments), the
                   object banks, the object index (.idx)
    xbb.py         the game's archive, XbbFile (".xbb" and others, system/filesystem/xbb_file.hpp)
    bank.py        the resource bank, ResourceBank (the message bank, Script.bin, the maps' files)
    containers.py  archives, NITRO files and banks with their payloads as files; the LZ77 files, the Wi-Fi
                   utility's file archive, text files
    graphics.py    the 2D NITRO files' pictures and palettes; NITRO-CHARACTER's character files (NCCG)
    sprites.py     the sizes of the sprites in a picture that has none of its own, from the cells beside it
    cells.py       the 2D NITRO files' cells and cell animations, and their small blocks; the game's streamed OBJ
                   animations (.knce), the Wi-Fi utility's cells (.nce)
    models.py      the 3D models: nodes, materials, shapes; render commands and display lists as text
    anims.py       the 3D animations
    script.py      the script bank's chunks as assembly text (tools/script_dis.py)
    fonts.py       the font's glyphs and codes (and their Huffman-compressed copies), raw palettes
    utility.py     the Wi-Fi setup utility's messages (BMG) and fonts (NFTR)
    formats.py     every covered file, by its path under files/ (and, for a container, its contents); the
                   payloads' formats
    tree.py        a file decoded all the way down: each payload a format covers decoded in turn, on disk too
"""
from functools import cache
from pathlib import Path

from kiloflop.game import Game

# For Kiloflop's `data` check, which calls the two functions below: what the formats read besides their own code.
READS = ("common/include/*", "config/script_commands.json", "tools/script_dis.py")


@cache
def rom_files() -> Path:
    """The folder with the files of your own unpacked ROM."""
    return Game.load(Path(__file__).resolve().parents[2]).unpacked_rom / "files"


def round_trip(path: str, data: bytes) -> bytes:
    """A file decoded all the way down, written as YAML, read back and built. `path` is its path under files/."""
    from . import formats, tree

    codec = formats.codec_for(path, data)
    if codec is None:
        raise ValueError("no format covers it")
    node = tree.decode(codec, data, path, tree.cells_of(rom_files(), path))
    payloads = {name: part.source if isinstance(part, tree.Node) else part for name, part in node.files.items()}
    return tree.read_back(codec, node.doc, payloads, path)


def layout_problems() -> list[str]:
    """Where the formats' records differ from the structs in common/include they are described by."""
    from . import formats, layout

    return [problem for codec in formats.all_codecs() for record in codec.layouts
            for problem in layout.check_header(record)]
