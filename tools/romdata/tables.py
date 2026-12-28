"""The game tables: each format's decoder and builder, from the code that reads the file (named on each class).
A codec (kiloflop.codecs.base's Codec) turns a file's bytes into a document (plain data for YAML,
kiloflop.codecs.yamlout) and back; `files` carries the payloads a container keeps as files of their own (none
for a table)."""

from __future__ import annotations

from kiloflop.codecs.base import Codec, DataError, items_of
from kiloflop.codecs.yamlout import Note, strip_notes
from . import ids, xbb
from .ids import Flags, Ids
from .layout import Field, Layout, pack, unpack


def trailing(data: bytes, at: int) -> dict:
    """The bytes after the last record no code reads, kept so the file builds back whole."""
    return {"trailing": data[at:].hex()} if at < len(data) else {}


def records_note(i: int, name: str | int | None) -> str:
    return f"{i}" if name is None or name == i else f"{i} {name}"


# --- tables of fixed records ---------------------------------------------------------------------------------------

class RecordTable(Codec):
    """`count` (a u32 or s16, or none: as many records as the file holds), then the records."""

    def __init__(self, name: str, title: str, layout: Layout, count: str | None = "u32",
                 row_names: Ids | None = None, page: str = ""):
        self.page = page
        self.name, self.title, self.layout, self.count, self.row_names = name, title, layout, count, row_names
        self.layouts = (layout,)

    def decode(self, data):
        at = 0
        if self.count:
            n = unpack(self.count, data, 0, self.name)
            at = len(pack(self.count, 0, ""))
        else:
            n = len(data) // self.layout.size
        records = []
        for i in range(n):
            label = self.row_names.show(i) if self.row_names else None
            records.append(Note(self.layout.decode(data, at), records_note(i, label)))
            at += self.layout.size
        return {"format": self.name, "records": records, **trailing(data, at)}, {}

    def encode(self, doc, files):
        rows = items_of(doc, "records")
        out = bytearray(pack(self.count, len(rows), "records") if self.count else b"")
        for i, row in enumerate(rows):
            out += self.layout.encode(row, f"records[{i}]")
        return bytes(out) + bytes.fromhex(doc.get("trailing", ""))


class IdList(Codec):
    """A list of the assets book (rom/shisan): s16 count, then count s16 ids in the order the screen shows them."""

    def __init__(self, name: str, title: str, key: str, values: Ids):
        self.name, self.title, self.key, self.values = name, title, key, values

    def decode(self, data):
        n = unpack("s16", data, 0, self.name)
        shown = [self.values.show(unpack("s16", data, 2 + 2 * i, self.name)) for i in range(n)]
        return {"format": self.name, self.key: shown, **trailing(data, 2 + 2 * n)}, {}

    def encode(self, doc, files):
        values = items_of(doc, self.key)
        out = bytearray(pack("s16", len(values), self.key))
        for i, v in enumerate(values):
            out += pack("s16", self.values.parse(v, f"{self.key}[{i}]"), f"{self.key}[{i}]")
        return bytes(out) + bytes.fromhex(doc.get("trailing", ""))


# --- rom/item, rom/fish, rom/shop ------------------------------------------------------------------------------------

ITEM_RECORD = Layout("ItemRecord", [
    Field("name", "char", 0x1F),
    Field("decay_class", "u8"),
    Field("sell_price", "s32"),
    Field("ship_value", "s32"),
    Field("stamina", "s32"),
    Field("fullness", "s32"),
    Field("discardable", "u8"),
    Field("eat_kind", "u8"),
    Field("dish", "u8"),
    Field("unk_33", "u8"),
], header=("common/include/game/items/ItemDataBase.hpp", "ItemRecord"))

FISH_RECORD = Layout("FishSpecies", [
    Field("name", "char", 0x12, note="the fish's name (species_name)"),
    Field("kind", "u8"),
    Field("size_min", "u8"),
    Field("size_max", "u8"),
    Field("water_mask", "u8", values=Flags.enum("game/fishing/FishDataBase.hpp", "FishWater", "FISH_WATER_")),
    Field("season_mask", "u8"),
    Field("rarity", "u8"),
], header=("common/include/game/fishing/FishDataBase.hpp", "FishSpecies"))

SHOP_STOCK_ENTRY = Layout("ShopStockEntry", [
    Field("name", "char", 0x20),
    Field("unk_20", "u8", 3),
    Field("category", "u8"),
    Field("price", "s32"),
    Field("material_count", "s32"),
    Field("materials_price", "s32"),
], header=("common/include/game/shops/ShopMain.hpp", "ShopStockEntry"))

SHOP_ENLARGE_RECORD = Layout("ShopEnlargeRecord", [
    Field("label", "char", 0x24),
    Field("material_count", "s32"),
    Field("prices", "s32", 5),
], header=("common/include/game/shops/shop_enlarge_row.hpp", "ShopEnlargeRecord"))


# --- rom/cooking -----------------------------------------------------------------------------------------------------

RECIPE_SLOTS = Layout("cookstuff record", [
    Field("item", "u16", values=ids.items(), note="the dish's item id; cook_recipe_slots_read skips it"),
    Field("slots", "s16", 6, values=ids.items(), note="the base ingredients, -1 after the last"),
], header=("common/include/game/cooking/CookUtil.hpp", "CookStuffRecord"))

COOK_TOPPING = Layout("CookTopping", [
    Field("item", "s16", values=ids.items()),
    Field("stamina", "s16"),
    Field("fullness", "s16"),
], header=("common/include/game/cooking/CookUtil.hpp", "CookTopping"))


def recipe_dish(index: int) -> int | None:
    """The dish whose recipe index (GameState::recipe_index) is `index`."""
    salad, failed = (ids.items().by_name[n] for n in ("ITEM_SALAD", "ITEM_FAILED_DISH"))
    if 0 <= index < failed - salad:
        return index + salad
    dairy = ("ITEM_MAYONNAISE", "ITEM_YOGURT", "ITEM_BUTTER")
    return ids.items().by_name[dairy[index - (failed - salad)]] if 0 <= index - (failed - salad) < len(dairy) else None


class CookToppings(Codec):
    """rom/cooking/cooktopping.bin, read by cook_toppings_load (CookUtil.cpp): u16 count, u16 offsets[count + 1]
    (dish i's records run from offsets[i] to offsets[i + 1]), then the 6-byte CookTopping records. A dish's first
    record is its base (the dish itself, its Stamina and Fullness), the others the toppings it takes."""

    name = "cooktopping"
    page = "cooking"
    title = "Cooking: the dishes' base effects and toppings"
    layouts = (COOK_TOPPING,)

    def decode(self, data):
        n = unpack("u16", data, 0, self.name)
        offsets = [unpack("u16", data, 2 + 2 * i, self.name) for i in range(n + 1)]
        dishes = []
        for i in range(n):
            if (offsets[i + 1] - offsets[i]) % COOK_TOPPING.size:
                raise DataError(f"{self.name}: dish {i}'s records are not whole")
            recs = [COOK_TOPPING.decode(data, at) for at in range(offsets[i], offsets[i + 1], COOK_TOPPING.size)]
            dish = recipe_dish(i)
            dishes.append(Note({"records": recs}, records_note(i, None if dish is None else ids.items().show(dish))))
        built = self.encode({"dishes": [d.value for d in dishes]}, {})
        if built != data[:len(built)]:
            raise DataError(f"{self.name}: the offsets are not the records' running total")
        return {"format": self.name, "dishes": dishes, **trailing(data, len(built))}, {}

    def encode(self, doc, files):
        dishes = items_of(doc, "dishes")
        body = bytearray()
        offsets = []
        start = 2 + 2 * (len(dishes) + 1)
        for i, dish in enumerate(dishes):
            offsets.append(start + len(body))
            if not isinstance(dish, dict):
                raise DataError(f"dishes[{i}]: a mapping with `records:` expected")
            for j, rec in enumerate(items_of(dish, "records")):
                body += COOK_TOPPING.encode(rec, f"dishes[{i}].records[{j}]")
        offsets.append(start + len(body))
        out = bytearray(pack("u16", len(dishes), "dishes"))
        for off in offsets:
            out += pack("u16", off, "the file (over 64 KiB)")
        return bytes(out + body) + bytes.fromhex(doc.get("trailing", ""))


# --- rom/crop --------------------------------------------------------------------------------------------------------

CROP_MARKER = 0x99
CROP_TYPES = Ids.enum("game/field/crop_data.hpp", "CropType", "CROP_")
CROP_STAGE_ROW = Layout("CropStageRow", [
    Field("days", "u8"),
    Field("sun_min", "u8"),
    Field("water_min", "u8"),
    Field("sun_max", "u8"),
    Field("water_max", "u8"),
    Field("sprites", "u8"),
], header=("src/game/field/crop_data.cpp", "CropStageRow"))


class CropData(Codec):
    """rom/crop/cropData.bin, read by crop_block_select (crop_data.cpp): one CropBlock per crop type, in type order:
    the 0x99 marker, two bytes no code reads (CropBlock::type, the type's number, then CropBlock::category), the
    s8 stage count, the CropStageRow stages, and the s8 regrow stage (the stage a harvest leaves, -1 none)."""

    name = "cropData"
    title = "Crops: growth stages"
    layouts = (CROP_STAGE_ROW,)

    def decode(self, data):
        crops = []
        at = 0
        while at < len(data) and data[at] == CROP_MARKER:
            n = unpack("s8", data, at + 3, self.name)
            stages = [CROP_STAGE_ROW.decode(data, at + 4 + CROP_STAGE_ROW.size * k) for k in range(n)]
            end = at + 4 + CROP_STAGE_ROW.size * n
            crops.append(Note({
                "type": CROP_TYPES.show(data[at + 1]),
                "category": data[at + 2],
                "stages": stages,
                "regrow_stage": unpack("s8", data, end, self.name),
            }, records_note(len(crops), CROP_TYPES.show(len(crops)))))
            at = end + 1
        return {"format": self.name, "crops": crops, **trailing(data, at)}, {}

    def encode(self, doc, files):
        out = bytearray()
        for i, crop in enumerate(items_of(doc, "crops")):
            where = f"crops[{i}]"
            if not isinstance(crop, dict):
                raise DataError(f"{where}: a mapping expected")
            stages = items_of(crop, "stages")
            out += bytes([CROP_MARKER]) + pack("u8", CROP_TYPES.parse(crop.get("type"), f"{where}.type"), where)
            out += pack("u8", crop.get("category"), f"{where}.category") + pack("s8", len(stages), where)
            for k, row in enumerate(stages):
                out += CROP_STAGE_ROW.encode(row, f"{where}.stages[{k}]")
            out += pack("s8", crop.get("regrow_stage"), f"{where}.regrow_stage")
        return bytes(out) + bytes.fromhex(doc.get("trailing", ""))


# --- rom/mine --------------------------------------------------------------------------------------------------------

# mine_tables.cpp's floor brackets (mine_bury_range_table, mine_break_range_table): a row's pairs by floor.
BURY_BRACKETS = [(0, 0), (1, 24), (25, 25), (26, 49), (50, 50), (51, 74), (75, 75), (76, 99), (100, 100), (101, 124),
                 (125, 125), (126, 149), (150, 150), (151, 174), (175, 175), (176, 199), (200, 200), (201, 224),
                 (225, 225), (226, 249), (250, 250), (251, 254), (255, 255)]
BREAK_BRACKETS = [(0, 0), (1, 3), (4, 7), (8, 11), (12, 15), (16, 20), (21, 24), (25, 25), (26, 49), (50, 50),
                  (51, 74), (75, 75), (76, 99), (100, 100), (101, 124), (125, 125), (126, 149), (150, 150),
                  (151, 174), (175, 175), (176, 199), (200, 200), (201, 224), (225, 225), (226, 249), (250, 250),
                  (251, 254), (255, 255)]
MINE_ROLL = Layout("MineRoll", [Field("base", "u8"), Field("spread", "u8")], header=("common/include/game/mines/mine.hpp", "MineRoll"))


def bracket_key(lo: int, hi: int) -> str:
    return f"floor {lo}" if lo == hi else f"floors {lo}-{hi}"


class MineRolls(Codec):
    """rom/mine/mine_bury.bin, mine_break.bin, mine_rock.bin, read by mine_bury_roll / mine_break_roll /
    mine_rock_roll (mine_tables.cpp): rows of MineRoll {base, spread} (a roll is base + rand_up_to(spread)), one
    per floor range. Bury: a row per find; break: a row per ore kind; rock: one row."""

    title = "Mine: the floor rolls"
    layouts = (MINE_ROLL,)

    page = "mine"

    def __init__(self, name: str, brackets: list[tuple[int, int]], row: str):
        self.name, self.brackets, self.row = name, brackets, row

    def decode(self, data):
        width = 2 * len(self.brackets)
        rows = []
        for r in range(len(data) // width):
            pairs = {bracket_key(*b): MINE_ROLL.decode(data, r * width + 2 * k) for k, b in enumerate(self.brackets)}
            rows.append(Note(pairs, f"{self.row} {r}"))
        return {"format": self.name, "rows": rows, **trailing(data, len(rows) * width)}, {}

    def encode(self, doc, files):
        out = bytearray()
        keys = [bracket_key(*b) for b in self.brackets]
        for r, row in enumerate(items_of(doc, "rows")):
            if not isinstance(row, dict) or list(row) != keys:
                raise DataError(f"rows[{r}]: the floor brackets are {', '.join(keys)}, in that order")
            for k in keys:
                out += MINE_ROLL.encode(row[k], f"rows[{r}].{k}")
        return bytes(out) + bytes.fromhex(doc.get("trailing", ""))


# --- archives of tables (rom/schedule, rom/drop) ---------------------------------------------------------------------

class ArchiveTable(Codec):
    """An XbbFile archive (romdata.xbb) whose entries are tables: each entry's payload decoded by
    `decode_entry` and built by `encode_entry`; the archive's layout numbers kept beside them."""

    def entry_note(self, index: int, name: str) -> str:
        return f"{index}"

    def decode_entry(self, index: int, name: str, data: bytes) -> dict:
        raise NotImplementedError

    def encode_entry(self, index: int, name: str, entry: dict) -> bytes:
        raise NotImplementedError

    def decode(self, data):
        archive = xbb.decode(data, self.name)
        entries = []
        for i, e in enumerate(archive.entries):
            name, payload = e.name, e.data
            if name is None:
                raise DataError(f"{self.name}: entry {i} has no name")
            body = self.decode_entry(i, name, payload)
            if self.encode_entry(i, name, strip_notes(body)) != payload:
                raise DataError(f"{self.name}: entry {name} does not build back the same")
            entries.append(Note({"name": name, **body}, self.entry_note(i, name)))
        layout = {"type": archive.type, "hash_seed": archive.hash_seed, "align": archive.align, "tail": archive.tail}
        return {"format": self.name, "archive": layout, "entries": entries}, {}

    def encode(self, doc, files):
        layout = doc.get("archive")
        if not isinstance(layout, dict):
            raise DataError("`archive:` (type, hash_seed, align, tail) is missing")
        archive = xbb.Archive(type=layout.get("type", 0), hash_seed=layout.get("hash_seed", 0),
                              align=layout.get("align", 4), tail=layout.get("tail", 0))
        for i, entry in enumerate(items_of(doc, "entries")):
            if not isinstance(entry, dict) or not isinstance(entry.get("name"), str):
                raise DataError(f"entries[{i}]: a mapping with a name expected")
            body = {k: v for k, v in entry.items() if k != "name"}
            archive.entries.append(xbb.Entry(entry["name"], self.encode_entry(i, entry["name"], body)))
        return xbb.encode(archive)


class Reader:
    """Read a packed payload field by field, as the game's loaders do with MI_CpuCopy8."""

    def __init__(self, data: bytes, where: str):
        self.data, self.at, self.where = data, 0, where

    def take(self, kind: str) -> int:
        value = unpack(kind, self.data, self.at, self.where)
        self.at += len(pack(kind, 0, ""))
        return value

    def record(self, layout: Layout) -> dict:
        rec = layout.decode(self.data, self.at)
        self.at += layout.size
        return rec

    def rest(self) -> dict:
        return trailing(self.data, self.at)


SCHEDULE_STEP = Layout("schedule step", [
    Field("hour", "s8", member="time"),
    Field("minute", "s8", member="time"),
    Field("place", "s32"),
    Field("x", "s32"),
    Field("z", "s32"),
    Field("facing", "s8"),
    Field("behavior", "s8"),
], header=("common/include/game/npcs/schedule.hpp", "ScheduleStep"), offsets_match=False)
SCHEDULE_HEAD = Layout("schedule head", [
    Field("day_type", "s8"),
    Field("weather", "s8"),
    Field("marriage", "s8"),
], header=("common/include/game/npcs/schedule.hpp", "Schedule"), offsets_match=False)


def counted(r: Reader, kind: str, layout: Layout) -> list[dict]:
    return [r.record(layout) for _ in range(r.take(kind))]


def put_counted(kind: str, rows: list, layout: Layout, where: str) -> bytes:
    out = bytearray(pack(kind, len(rows), where))
    for i, row in enumerate(rows):
        out += layout.encode(row, f"{where}[{i}]")
    return bytes(out)


class Schedules(ArchiveTable):
    """rom/schedule/schedule.xbb, read by ScheduleLoader::schedules_expand (schedule.cpp): entry i is inhabitant i's
    schedules (the npc ids; 0x67..0x69 and 0x6A..0x6C the two children by growth stage). An entry: s8 count, then
    per schedule its head (day_type, weather, marriage: Schedule), s8 condition count, s32 condition ids, s8
    step count and the 16-byte steps (hour, minute, place, x, z, facing, behavior: ScheduleStep)."""

    name = "schedule"
    title = "Inhabitants: daily schedules"
    layouts = (SCHEDULE_HEAD, SCHEDULE_STEP)

    def entry_note(self, index, name):
        if index >= 0x67:
            stage = (index - 0x67) % 3
            child = ids.npcs().show(13 if index < 0x6A else 14)
            return f"{index} {child} growth stage {stage}"
        return records_note(index, ids.npcs().show(index))

    def decode_entry(self, index, name, data):
        if not data:
            return {"schedules": []}
        r = Reader(data, name)
        schedules = []
        for _ in range(r.take("s8")):
            head = r.record(SCHEDULE_HEAD)
            conditions = [r.take("s32") for _ in range(r.take("s8"))]
            schedules.append({**head, "conditions": conditions, "steps": counted(r, "s8", SCHEDULE_STEP)})
        return {"schedules": schedules, **r.rest()}

    def encode_entry(self, index, name, entry):
        where = name
        schedules = items_of(entry, "schedules")
        if not schedules and "trailing" not in entry:
            return b""
        out = bytearray(pack("s8", len(schedules), where))
        for i, s in enumerate(schedules):
            w = f"{where}.schedules[{i}]"
            if not isinstance(s, dict):
                raise DataError(f"{w}: a mapping expected")
            out += SCHEDULE_HEAD.encode({k: s.get(k) for k in ("day_type", "weather", "marriage")}, w)
            conditions = items_of(s, "conditions")
            out += pack("s8", len(conditions), w) + b"".join(pack("s32", c, f"{w}.conditions") for c in conditions)
            out += put_counted("s8", items_of(s, "steps"), SCHEDULE_STEP, f"{w}.steps")
        return bytes(out) + bytes.fromhex(entry.get("trailing", ""))


ACTION_STEP = Layout("action pattern step", [
    Field("x", "s32"),
    Field("z", "s32"),
    Field("facing", "s8"),
    Field("kind", "s8"),
    Field("param", "s32"),
], header=("common/include/game/npcs/ActionPattern.hpp", "ActionPatternStep"), offsets_match=False)


class ActionPatterns(ArchiveTable):
    """rom/schedule/action_pattern.xbb, read by ActionPattern::load (ActionPattern.cpp): entry i is the pattern
    load(i) reads: an s8 step count, then the 14-byte steps (x, z, facing, kind, param: ActionPatternStep; kind 0
    walk to (x, z), 1 wait param frames, 2 set the pace to param)."""

    name = "action_pattern"
    title = "Inhabitants: action patterns"
    layouts = (ACTION_STEP,)

    def decode_entry(self, index, name, data):
        r = Reader(data, name)
        return {"steps": counted(r, "s8", ACTION_STEP), **r.rest()}

    def encode_entry(self, index, name, entry):
        return put_counted("s8", items_of(entry, "steps"), ACTION_STEP, f"{name}.steps") + \
            bytes.fromhex(entry.get("trailing", ""))


APPEAR_COND = Layout("appearance condition", [
    Field("kind", "s8"),
    Field("op", "s8"),
    Field("operand", "s32"),
], header=("common/include/game/npcs/AppearData.hpp", "AppearCond"), offsets_match=False)
APPEAR_GROUPS = ("arrive_conds", "leave_conds", "return_conds")  # AppearInfo's three condition lists
APPEAR_FIRST = {1: 1, 0: 31}        # AppearData::table_load: entry 1 holds inhabitants 1..30, entry 0 31..100
APPEAR_LAST = {1: 30, 0: 100}


class Appearances(ArchiveTable):
    """rom/schedule/appear/appear.xbb, read by AppearData::table_load (AppearData.cpp): entry 1 (AppearMain.bin)
    holds inhabitants 1..30, entry 0 (AppearCategory.bin) 31..100; per inhabitant three condition lists (AppearInfo's
    arrive_conds, leave_conds, return_conds), each an s8 count and 6-byte conditions (kind, op, operand: AppearCond)."""

    name = "appear"
    title = "Inhabitants: when they appear"
    layouts = (APPEAR_COND,)

    def decode_entry(self, index, name, data):
        r = Reader(data, name)
        inhabitants = []
        for v in range(APPEAR_FIRST[index], APPEAR_LAST[index] + 1):
            groups = {g: counted(r, "s8", APPEAR_COND) for g in APPEAR_GROUPS}
            inhabitants.append(Note(groups, records_note(v, ids.npcs().show(v))))
        return {"inhabitants": inhabitants, **r.rest()}

    def encode_entry(self, index, name, entry):
        where = name
        inhabitants = items_of(entry, "inhabitants")
        want = APPEAR_LAST.get(index, 0) - APPEAR_FIRST.get(index, 1) + 1
        if len(inhabitants) != want:
            raise DataError(f"{where}: {want} inhabitants expected, not {len(inhabitants)}")
        out = bytearray()
        for i, v in enumerate(inhabitants):
            for g in APPEAR_GROUPS:
                out += put_counted("s8", items_of(v, g), APPEAR_COND, f"{where}.inhabitants[{i}].{g}")
        return bytes(out) + bytes.fromhex(entry.get("trailing", ""))


BUILD_ITEM = Layout("building condition", [
    Field("type", "s32"),
    Field("op", "s8"),
    Field("compare_value", "s32"),
], header=("common/include/game/development/BuildSchedule.hpp", "BuildCondition"), offsets_match=False)
BUILD_ENTRIES = 15  # BuildSchedule::load's loop


class BuildSchedules(ArchiveTable):
    """rom/schedule/build/build.xbb, read by BuildSchedule::load (BuildSchedule.cpp): one entry, 15 schedule
    entries of three condition lists (BuildScheduleEntry's list[3]), each an s8 count and 9-byte conditions (type,
    op, compare_value: BuildCondition; the s32 type lands on the u8 member and its neighbors, as retail reads it)."""

    name = "build"
    title = "Development: the building schedule"
    layouts = (BUILD_ITEM,)

    def decode_entry(self, index, name, data):
        r = Reader(data, name)
        entries = [Note({"lists": [counted(r, "s8", BUILD_ITEM) for _ in range(3)]}, f"{e}")
                   for e in range(BUILD_ENTRIES)]
        return {"schedules": entries, **r.rest()}

    def encode_entry(self, index, name, entry):
        where = name
        out = bytearray()
        for i, e in enumerate(items_of(entry, "schedules")):
            lists = items_of(e, "lists") if isinstance(e, dict) else None
            if lists is None or len(lists) != 3:
                raise DataError(f"{where}.schedules[{i}]: three lists expected")
            for k, rows in enumerate(lists):
                out += put_counted("s8", rows, BUILD_ITEM, f"{where}.schedules[{i}].lists[{k}]")
        return bytes(out) + bytes.fromhex(entry.get("trailing", ""))


DROP_PAIR = Layout("drop pair", [Field("base", "u8"), Field("random_extra", "u8")],
                   header=("src/game/development/StructureData.cpp", "ForageQuota"))
FORAGE_TYPES = Ids.enum("game/field/forage_types.hpp", "ForageType", "FORAGE_")
# map_forage_quota_roll's columns: a season file has one per forage_weather_column (0 a season's
# first day), winter's with its own weather; the start file (flag != 0) has the quota and map_forage_type_cap's cap.
DROP_COLUMNS = {
    "start": ("quota", "cap"),
    "winter": ("first_day", "sunny", "clear", "cloudy", "snow", "blizzard"),
    "": ("first_day", "sunny", "clear", "cloudy", "rain", "drizzle", "typhoon"),
}


def drop_columns(name: str) -> tuple[str, ...]:
    for key, columns in DROP_COLUMNS.items():
        if key and name.endswith(f"_{key}.bin"):
            return columns
    return DROP_COLUMNS[""]


class DropData(ArchiveTable):
    """rom/drop/dropData.bin, read by map_forage_quota_roll and map_forage_type_cap (StructureData.cpp): an
    entry per area and season (<area>_<season>.bin, <area>_start.bin), a row per forage type (ForageType) of
    {base, random_extra} pairs, one per column (a roll is base + rand_up_to(random_extra))."""

    name = "dropData"
    title = "Forage: what grows back on each area"
    layouts = (DROP_PAIR,)

    def decode_entry(self, index, name, data):
        columns = drop_columns(name)
        width = 2 * len(columns)
        rows = [Note({c: DROP_PAIR.decode(data, r * width + 2 * k) for k, c in enumerate(columns)},
                     records_note(r, FORAGE_TYPES.show(r))) for r in range(len(data) // width)]
        return {"rows": rows, **trailing(data, len(rows) * width)}

    def encode_entry(self, index, name, entry):
        where = name
        columns = drop_columns(name)
        out = bytearray()
        for r, row in enumerate(items_of(entry, "rows")):
            if not isinstance(row, dict) or tuple(row) != columns:
                raise DataError(f"{where}.rows[{r}]: the columns are {', '.join(columns)}, in that order")
            for c in columns:
                out += DROP_PAIR.encode(row[c], f"{where}.rows[{r}].{c}")
        return bytes(out) + bytes.fromhex(entry.get("trailing", ""))
