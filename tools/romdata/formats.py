"""Every data file the tools decode, by its path under the extracted ROM's files/ (ioh/extract/files): the game
tables and the message bank field by field, then the containers (archives, NITRO files, banks) by what they hold."""

from __future__ import annotations

import fnmatch
import re

from kiloflop.codecs import g3d, lz, nitro, sound
from kiloflop.codecs.base import Codec
from . import anims, bank, cells, ids, models, script, tables, utility, xbb
from .cells import KnceFile
from .fonts import FontCodes, FontGlyphs, FontGlyphsHuffman, RawPalette
from .graphics import CharacterBlock, Labels, NcAttributes, NcCharacters, NcText, PaletteBlock, RawCharacters, Screen
from .containers import ArchiveFiles, BankFiles, FsArchive, LzFile, NitroBlocks, TextFile
from .maps import AtrFile, MapObjectBank, MapObjectIndex
from .messages import ItemMessages, MessageBank
from .tables import IdList, MineRolls, RecordTable

SHISAN_ITEMS = "Assets book: its lists"

# Exact paths first, then patterns (fnmatch, first match wins).
CODECS: dict[str, Codec] = {
    "rom/item/ItemDataBaseU.bin": RecordTable("ItemDataBase", "Items: the item catalog", tables.ITEM_RECORD,
                                              row_names=ids.items()),
    "rom/fish/FishDataBaseU.bin": RecordTable("FishDataBase", "Fishing: the fish table", tables.FISH_RECORD),
    "rom/shop/ShopMainMenuU.bin": RecordTable("ShopMainMenu", "Shops: the stock lines", tables.SHOP_STOCK_ENTRY,
                                              row_names=ids.Ids.enum("game/shops/ShopMain.hpp", "ShopStockIndex"),
                                              page="shop_menus"),
    "rom/shop/ShopEnlargeMenuU.bin": RecordTable("ShopEnlargeMenu", "Shops: the enlargements",
                                                 tables.SHOP_ENLARGE_RECORD,
                                                 row_names=ids.Ids.enum("game/shops/shop_enlarge_row.hpp",
                                                                        "ShopEnlargeEntry"), page="shop_menus"),
    "rom/cooking/cookstuff.bin": RecordTable("cookstuff", "Cooking: the recipes' base ingredients",
                                             tables.RECIPE_SLOTS, count=None, page="cooking"),
    "rom/cooking/cooktopping.bin": tables.CookToppings(),
    "rom/crop/cropData.bin": tables.CropData(),
    "rom/mine/mine_bury.bin": MineRolls("mine_bury", tables.BURY_BRACKETS, "find"),
    "rom/mine/mine_break.bin": MineRolls("mine_break", tables.BREAK_BRACKETS, "ore kind"),
    "rom/mine/mine_rock.bin": MineRolls("mine_rock", tables.BREAK_BRACKETS, "rocks"),
    "rom/schedule/schedule.xbb": tables.Schedules(),
    "rom/schedule/action_pattern.xbb": tables.ActionPatterns(),
    "rom/schedule/appear/appear.xbb": tables.Appearances(),
    "rom/schedule/build/build.xbb": tables.BuildSchedules(),
    "rom/drop/dropData.bin": tables.DropData(),
    "rom/shisan/inhabitant.bin": IdList("shisan_list", SHISAN_ITEMS, "npcs", ids.npcs()),
    "rom/mes/MessageDataUS.bin": MessageBank(),
    "rom/mes/ItemMessage.bin": ItemMessages(),
    "dwc/utility.bin": FsArchive(),
    "rom/font/FontIndex.bin": FontGlyphs(16, 16, "FontIndex.png"),
    "rom/font/FontIndex2.bin": FontGlyphs(8, 16, "FontIndex2.png"),
    "rom/font/FontIndex.bin_huff": FontGlyphsHuffman(16, 16, "FontIndex.png"),
    "rom/font/FontIndex2.bin_huff": FontGlyphsHuffman(8, 16, "FontIndex2.png"),
    "rom/font/font2x2.bin": FontCodes(),
    "rom/font/font1x2.bin": FontCodes(),
}
PALETTE = RawPalette()
MAP_BANK = MapObjectBank()
PATTERNS: list[tuple[str, Codec]] = [
    ("rom/shisan/*.bin", IdList("shisan_list", SHISAN_ITEMS, "items", ids.items())),
    ("rom/maps/*.atr", AtrFile()),
    ("rom/maps/*.lot", AtrFile()),
    ("rom/maps/*.idx", MapObjectIndex()),
    *((f"rom/maps/*.{ext}", MAP_BANK) for ext in ("bin", "ltr", "dr", "dra", "wna", "cha", "txa", "mta")),
    ("rom/pics/*.h", TextFile()),
    ("rom/*.kncl", PALETTE),
]
ARCHIVE, NITRO, BANK = ArchiveFiles(), NitroBlocks(), BankFiles()
SDAT, LZ = sound.SoundArchive(), LzFile()
SWAR, STRM, SBNK, SSEQ = sound.WaveArchive(), sound.Stream(), sound.InstrumentBank(), sound.Sequence()
SSAR = sound.SequenceArchive()
CHAR_BLOCK, PALETTE_BLOCK = CharacterBlock(), PaletteBlock()
SCRIPT = script.ScriptChunk()
TEXTURES = g3d.TextureBlock()
CHARS, SCREEN, LABELS = RawCharacters(), Screen(), Labels()
NC_CHARS, NC_ATTRS, NC_TEXT = NcCharacters(), NcAttributes(), NcText()
CELLS, CELL_ANIMS = cells.CellBank(), cells.AnimBank()
USER_EXT, CHAR_POS, PALETTE_INDEX = cells.UserExtension(), cells.CharacterPosition(), cells.PaletteCompress()
KNCE, UTILITY_CELLS = cells.KnceFile(), cells.UtilityCells()
BMG, NFTR = utility.Bmg(), utility.Nftr()
MODELS, PATTERN_ANIMS = models.ModelSet(), anims.PatternAnims()
JOINT_ANIMS, TEX_SRT_ANIMS, MAT_COLOR_ANIMS = anims.JointAnims(), anims.TexSrtAnims(), anims.MatColorAnims()
# The banks among the files without a signature (the maps' banks have their own codec): the script bank, the item
# pictures.
BANK_PATTERNS = ["rom/script/Script.bin", "rom/pics/item/item.bin"]


def codec_for(path: str, data: bytes | None = None) -> Codec | None:
    """The codec of the file at `path` (relative to files/, '/'-separated), or None. A table's codec goes by the
    path alone; a container's needs the file's bytes (`data`), whose signature or shape it checks."""
    if path in CODECS:
        return CODECS[path]
    for pattern, codec in PATTERNS:
        if fnmatch.fnmatchcase(path, pattern):
            return codec
    if data is None:
        return None
    if xbb.is_archive(data):
        return ARCHIVE
    if nitro.is_nitro(data):
        return NITRO
    if data[:4] == sound.SIGNATURE:
        return SDAT
    if any(fnmatch.fnmatchcase(path, p) for p in BANK_PATTERNS) and bank.is_bank(data):
        return BANK
    return None


def all_codecs() -> list[Codec]:
    seen: dict[int, Codec] = {}
    for codec in [*CODECS.values(), *(c for _p, c in PATTERNS), ARCHIVE, NITRO, BANK, *INNER]:
        seen.setdefault(id(codec), codec)
    return list(seen.values())


# The formats of payloads (an archive's entries, a NITRO file's blocks, the sound archive's files ...), which
# romdata.tree decodes in turn: what inner_codec picks from.
INNER: list[Codec] = [ARCHIVE, NITRO, SDAT, LZ, PALETTE, SWAR, STRM, SBNK, SSEQ, CHAR_BLOCK, PALETTE_BLOCK, SCRIPT, TEXTURES, CHARS, SCREEN, LABELS,
                     CELLS, CELL_ANIMS, USER_EXT, CHAR_POS, PALETTE_INDEX, MODELS, PATTERN_ANIMS,
                     JOINT_ANIMS, TEX_SRT_ANIMS, MAT_COLOR_ANIMS, NC_CHARS, NC_ATTRS, NC_TEXT,
                     KNCE, UTILITY_CELLS, BMG, NFTR, SSAR]
# The sound archive's files by their signature; a NITRO file's blocks by the name its codec gives them.
SOUND_FILES = {b"SWAR": SWAR, b"STRM": STRM, b"SBNK": SBNK, b"SSEQ": SSEQ, b"SSAR": SSAR}
BLOCKS = {"RAHC": CHAR_BLOCK, "TTLP": PALETTE_BLOCK, "TEX0": TEXTURES, "LBAL": LABELS, "KBEC": CELLS,
          "KNBA": CELL_ANIMS, "TXEU": USER_EXT, "SOPC": CHAR_POS, "PMCP": PALETTE_INDEX, "MDL0": MODELS,
          "PAT0": PATTERN_ANIMS, "JNT0": JOINT_ANIMS, "SRT0": TEX_SRT_ANIMS, "MAT0": MAT_COLOR_ANIMS,
          "CHAR": NC_CHARS, "ATTR": NC_ATTRS, "LINK": NC_TEXT, "CMNT": NC_TEXT}


def inner_codec(name: str, data: bytes) -> tuple[Codec, bool] | None:
    """The format of a container's payload `name` (its bytes `data`), and whether the payload must decode (a
    signature or the container's own naming says what it is) or only may (a guess from the bytes)."""
    if xbb.is_archive(data):
        return ARCHIVE, True
    if nitro.is_nitro(data):
        return NITRO, True
    if data[:4] == sound.SIGNATURE:
        return SDAT, True
    if data[:4] in SOUND_FILES:
        return SOUND_FILES[data[:4]], True
    if script.is_script(data):
        return SCRIPT, True
    if data[:4] == KnceFile.MAGIC:
        return KNCE, True
    if name.endswith(".nce"):
        return UTILITY_CELLS, True
    if data[:8] == utility.Bmg.MAGIC:
        return BMG, True
    if data[:4] == utility.Nftr.SIGNATURE:
        return NFTR, True
    block = re.fullmatch(r"\d+_([A-Z0-9]{4})\.bin", name)
    if block and block.group(1) in BLOCKS:
        return BLOCKS[block.group(1)], True
    if name.endswith((".kncl", ".ncl", ".plt")) and len(data) % 2 == 0:
        return PALETTE, True
    # The graphics with no header (graphics.RawCharacters, graphics.Screen), by their names.
    if name.endswith((".kncg", ".ncg", ".char")) and data and len(data) % 32 == 0 or \
            name.endswith(".knch") and data[:4] == RawCharacters.KNCH:
        return CHARS, True
    if name.endswith((".knsc", ".nsc")) and data and len(data) % 2 == 0:
        return SCREEN, True
    if name.endswith(".l") and data[:1] == bytes([lz.TYPE]):
        return LZ, True
    if data[:1] == bytes([lz.TYPE]) and len(data) >= 8 and len(data) < (data[1] | data[2] << 8 | data[3] << 16):
        return LZ, False
    return None


def codec_named(name) -> Codec | None:
    """The codec whose decoded files say `format: <name>` (a payload's YAML names its format)."""
    for codec in all_codecs():
        if codec.name == name:
            return codec
    return None


TEXT_CONTROLS = set("\t\r\n\x0c\x1a")


# Payloads that are never text, whatever their bytes look like: graphics (screens, characters, cells, palettes).
BINARY_KINDS = {"knsc", "kncg", "knch", "kncl", "knce", "nsc", "ncg", "ncl", "nce"}


def is_text(data: bytes, name: str = "") -> bool:
    """Whether a payload is text a text editor opens as it is: lines (it has a line end) of ASCII, or Shift-JIS
    for at most a tenth of its bytes, and no control bytes but tabs, line ends, form feeds and an end-of-file mark:
    the build lists and makefiles the console archives carry. (Screen data, two bytes a cell, can read as
    Shift-JIS, but has no lines.)"""
    if name.rsplit(".", 1)[-1].lower() in BINARY_KINDS:
        return False
    if not data or b"\0" in data or b"\n" not in data or sum(b >= 0x80 for b in data) * 10 > len(data):
        return False
    try:
        text = data.decode("cp932")
    except UnicodeDecodeError:
        return False
    return all(c.isprintable() or c in TEXT_CONTROLS for c in text)
