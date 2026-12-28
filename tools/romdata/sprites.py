"""Where the sprites lie in a picture that has no size of its own. The character block (graphics.py) only holds their
pixels, sprite after sprite; how wide and high each one is stands in the cells (NCER, cells.py) of the file beside
the picture.

A cell's OAM names its sprite by a character number. The sprite's pixels start at that number times the unit of the
block's mapping (32, 64 or 128 bytes), counted from the cell's place in the VRAM transfer data if the file has any.
A sprite that ends inside a unit is followed by 0xCC bytes up to the next one."""

from __future__ import annotations

from kiloflop.codecs import nitro
from kiloflop.codecs.base import DataError

from .cells import SIZES, CellBank

PADDING = 0xCC
PICTURE_WIDTH = 256                 # a row of sprites ends here, unless a single one is wider
COMPRESSED = "_LZ.bin"              # the ending of the player's pictures, whose cells are not compressed
UNITS = {0x10: 32, 0x100010: 64, 0x200010: 128}  # GXOBJVRamModeChar -> bytes a character number counts


def width_height(size, where: str = "size") -> tuple[int, int]:
    if size not in SIZES:
        raise DataError(f"{where}: one of {', '.join(SIZES)}")
    width, height = size.split("x")
    return int(width), int(height)


def byte_count(size: str, bits: int, where: str = "size") -> int:
    width, height = width_height(size, where)
    return width * height * bits // 8


def padded(length: int, unit: int) -> int:
    return -(-length // unit) * unit


def sizes_in(cells_file: bytes, pixels: bytes, bits: int, mapping: int) -> list[str] | None:
    """The size of each sprite in `pixels` (the block's bytes), in their order, or None if the cells don't lay out all
    of them, each with one size."""
    unit = UNITS.get(mapping)
    bank = dict(nitro.decode(cells_file).blocks).get("KBEC")
    if unit is None or bank is None:
        return None
    found = set()
    for note in CellBank().decode(bank)[0]["cells"]:
        cell = note.value
        start = cell.get("vram", [0])[0]
        for oam in cell["oams"]:
            if "attr" in oam or oam.get("colors", 16) != 1 << bits:
                return None
            found.add((start + oam["char"] * unit, oam["size"]))
    end, sizes = 0, []
    for start, size in sorted(found):
        if start != padded(end, unit) or pixels[end:start].strip(bytes([PADDING])):
            return None
        end = start + byte_count(size, bits)
        sizes.append(size)
    if not sizes or len(pixels) != padded(end, unit) or pixels[end:].strip(bytes([PADDING])):
        return None
    return sizes


def places(sizes: list[str]) -> tuple[int, int, list[tuple[int, int, int, int]]]:
    """The picture's width and height, and each sprite's x, y, width and height in it: from left to right, in rows as
    high as their highest sprite."""
    boxes, x, y, row_height, picture_width = [], 0, 0, 0, 0
    for index, size in enumerate(sizes):
        width, height = width_height(size, f"sprites[{index}]")
        if x + width > PICTURE_WIDTH:
            x, y, row_height = 0, y + row_height, 0
        boxes.append((x, y, width, height))
        x += width
        row_height = max(row_height, height)
        picture_width = max(picture_width, x)
    return picture_width, y + row_height, boxes


# --- Which cells belong to which picture --------------------------------------------------------------------------

def cells_beside(files: dict[str, bytes]) -> dict[str, bytes]:
    """For the pictures among an archive's files, the NCER file that goes with each: the one of the same name, and for
    those without one, the first of the NCER files left goes with the first picture left, and so on."""
    cells = {name: data for name, data in files.items() if data[:4] == b"RECN"}
    by_stem = {stem(name): name for name in cells}
    pairs, left = {}, []
    for name, data in files.items():
        is_picture = data[:4] == b"RGCN" or name.endswith(COMPRESSED)
        if is_picture and stem(name) in by_stem:
            pairs[name] = by_stem[stem(name)]
        elif is_without_size(data):
            left.append(name)
    taken = set(pairs.values())
    cells_left = [name for name in cells if name not in taken]
    if len(cells_left) == len(left):
        pairs |= zip(left, cells_left)
    return {name: cells[partner] for name, partner in pairs.items()}


def stem(name: str) -> str:
    return name.removesuffix(COMPRESSED) if name.endswith(COMPRESSED) else name.rpartition(".")[0]


def is_without_size(data: bytes) -> bool:
    return data[:4] == b"RGCN" and any(signature == "RAHC" and block[:4] == b"\xFF" * 4
                                       for signature, block in nitro.decode(data).blocks)
