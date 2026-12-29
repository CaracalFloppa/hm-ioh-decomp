/* StructureData.cpp: the island's forage: what grows on each map by season and weather
 * (rom/drop/dropData.bin), and where. */
#include "game/development/StructureData.hpp"

#include <nitro/fx/fx_vec.h>
#include <nitro/mi/memory.h>
#include <string.h>

#include "common/effect_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/forage_types.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_stack.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/math/random.hpp"

// --------------------
// DATA
// --------------------

/* The name of an area's file (forage_filename builds it) and the drop data image. Nothing reads or
 * writes the word between them. */
char forage_filename_buffer[32];
static u32 unk_0216B87C;
void *map_drop_data_image;

/* The areas' file-name prefixes. */
static const char *forage_area_names[FORAGE_FILE_AREAS] = {
    /* MAP_MOUNTAINTOP_AREA */ "peak_",
    /* MAP_MOUNTAIN_AREA */ "mountain_",
    /* MAP_FOREST_AREA */ "forest_",
    /* MAP_WEST_TOWN_AREA */ "ruin1_",
    /* MAP_EAST_TOWN_AREA */ "ruin2_",
    /* MAP_BEACH_AREA */ "seaside_",
    /* MAP_JUNGLE_AREA */ "wild_",
    /* MAP_MEADOW_AREA */ "plain_",
    /* MAP_RANCH_AREA */ "farm_",
    /* MAP_RICE_FIELD_AREA */ "rice_",
};

// --------------------
// CONSTANTS
// --------------------

/* The spawn areas of each forage map (map_forage_random_position). */
#define MOUNTAINTOP_SPAWN_AREAS 3
#define MOUNTAIN_SPAWN_AREAS 3
#define FOREST_SPAWN_AREAS 11
#define WEST_TOWN_SPAWN_AREAS 5
#define EAST_TOWN_SPAWN_AREAS 3
#define BEACH_SPAWN_AREAS 1
#define JUNGLE_SPAWN_AREAS 2

// --------------------
// TYPES
// --------------------

/* Each map's spawn areas, in tenths of a unit: the x and z ranges a new record's position
 * is drawn from (map_forage_random_position). */
struct SpawnArea {
    s16 x_min;
    s16 z_min;
    s16 x_max;
    s16 z_max;
};
/* MAP_MOUNTAINTOP_AREA */
static const SpawnArea map_forage_spawn_areas_mountaintop[MOUNTAINTOP_SPAWN_AREAS] = {
    {-220, 68, 100, 168},
    {-500, 180, -300, 220},
    {-914, 350, -144, 500},
};
/* MAP_MOUNTAIN_AREA */
static const SpawnArea map_forage_spawn_areas_mountain[MOUNTAIN_SPAWN_AREAS] = {
    {600, 1332, 918, 1370},
    {1280, 95, 1395, 300},
    {770, -880, 970, -720},
};
/* MAP_FOREST_AREA */
static const SpawnArea map_forage_spawn_areas_forest[FOREST_SPAWN_AREAS] = {
    {180, -108, 240, 595},      {180, 880, 250, 1200},      {120, 190, 180, 1260},
    {-540, 600, 0, 660},        {450, -985, 800, -900},     {-60, -903, 16, -680},
    {-500, -1264, -246, -1200}, {-940, -1454, -640, -1370}, {978, -1500, 1232, -1450},
    {1300, -1368, 1350, -1250}, {1329, -1200, 1410, -1100},
};
/* MAP_WEST_TOWN_AREA */
static const SpawnArea map_forage_spawn_areas_west_town[WEST_TOWN_SPAWN_AREAS] = {
    {-1480, -860, -1300, -728}, {-880, -980, -700, -840}, {150, -50, 1216, 50},
    {-300, 30, 256, 980},       {1000, 200, 1400, 440},
};
/* MAP_JUNGLE_AREA */
static const SpawnArea map_forage_spawn_areas_jungle[JUNGLE_SPAWN_AREAS] = {
    {20, 200, 720, 500},
    {260, -800, 1000, -460},
};
/* MAP_BEACH_AREA */
static const SpawnArea map_forage_spawn_areas_beach[BEACH_SPAWN_AREAS] = {
    {-1120, -200, -300, -40},
};
/* MAP_EAST_TOWN_AREA */
static const SpawnArea map_forage_spawn_areas_east_town[EAST_TOWN_SPAWN_AREAS] = {
    {-1500, -1126, -415, -850},
    {-1400, -2600, -44, -2450},
    {476, -2568, 1166, -1742},
};

// --------------------
// FUNCTIONS
// --------------------

/* Load rom/drop/dropData.bin into the drop data image. */
void map_drop_data_load(void)
{
    File file;

    map_drop_data_image = file.load_all("rom/drop/dropData.bin");
}

/* Free the drop data image. */
void map_drop_data_free(void)
{
    delete[] static_cast<u8 *>(map_drop_data_image);
}

/* The number of map-forage records in the table of `map`. */
int map_forage_record_count(int map)
{
    switch (map) {
    case MAP_MOUNTAINTOP_AREA:
        return FORAGE_MOUNTAINTOP_RECORDS;
    case MAP_MOUNTAIN_AREA:
        return FORAGE_MOUNTAIN_RECORDS;
    case MAP_FOREST_AREA:
        return FORAGE_FOREST_RECORDS;
    case MAP_WEST_TOWN_AREA:
        return FORAGE_WEST_TOWN_RECORDS;
    case MAP_EAST_TOWN_AREA:
        return FORAGE_EAST_TOWN_RECORDS;
    case MAP_BEACH_AREA:
        return FORAGE_BEACH_RECORDS;
    case MAP_JUNGLE_AREA:
        return FORAGE_JUNGLE_RECORDS;
    case MAP_MEADOW_AREA:
        return 0;
    }
    return 0;
}

/* Spawn a record of `forage_type` in the first empty slot of `map`'s table, at a random point of
 * the map's spawn areas, more than 6 units from the records before the next empty one (after
 * `count` + 1 failed tries the slot is emptied again); true when placed. */
bool MapForageRecord::spawn(MapForageRecord *records, int forage_type, int count, int map)
{
    VecFx32 pos;
    int i;
    int j;
    int tries;
    bool too_close;

    for (i = 0; i < count; ++i) {
        MapForageRecord *slot = &records[i];
        if (slot->type != -1)
            continue;
        /* BUG: type is set before the distance scan, so the scan also tests this slot's own old
         * position, which clear and clear_all leave at (0, 0, 0): nothing spawns within 6 units
         * of the map origin, a strip of West Town's fourth spawn area. */
        slot->type = forage_type;
        tries = 0;
        for (;;) {
            map_forage_random_position(map, &pos);
            too_close = false;
            for (j = 0; j < count; ++j) {
                const MapForageRecord *other = &records[j];
                /* BUG: the scan stops at the first empty record, but picking forage up empties a
                 * record and nothing closes the gap, so records past it go unchecked and new
                 * forage can land on or right beside old. */
                if (other->type == -1)
                    break;
                if (VEC_Distance(&pos, &other->pos) <= FX32_CONST(6)) {
                    too_close = true;
                    break;
                }
            }
            if (!too_close)
                break;
            if (tries++ >= count) {
                slot->type = -1;
                return false;
            }
        }
        slot->pos = pos;
        /* FORAGE_WEEDS2 is not in this test, so it gets a flower's quality, size and freshness;
         * ForageManager::pickup zeroes them again (types up to FORAGE_STUMP). */
        if (slot->type == FORAGE_WEEDS1 ||
            (unsigned int)slot->type - FORAGE_STONE <= FORAGE_ROCK - FORAGE_STONE) {
            slot->quality = 0;
            slot->size = 0;
            slot->freshness = 0;
            /* the hits it takes (ForageManager::break_hit) */
            switch (slot->type) {
            case FORAGE_STUMP:
                slot->count = 6;
                break;
            case FORAGE_BIG_STONE:
                slot->count = 3;
                break;
            case FORAGE_ROCK:
                slot->count = 6;
                break;
            default:
                slot->count = 1;
                break;
            }
        } else {
            slot->quality = rand_range(170, 200);
            slot->size = 100;
            slot->freshness = ITEM_GRADE_MAX;
            slot->count = 1;
        }
        return true;
    }
    return false;
}

/* Today's season. */
static inline int today_season()
{
    GameDate date;
    game_date_get(&date);
    return date.season;
}

/* One entry of an area's file: `base` pieces of a forage type, and up to `random_extra` more. */
struct ForageQuota {
    u8 base;
    u8 random_extra;
};

/* How many pieces of a forage type may stand on the map today, by season and weather (at the start
 * of a game: by the start file). */
int map_forage_quota_roll(int forage_type, int map, int start_file)
{
    char name[32];
    int step; /* the columns of a season's table */
    int idx;
    int quota;

    int season = today_season();
    XbbTable handle(map_drop_data_image);
    strncpy(name, forage_filename(map, start_file), 0x20);
    unsigned char *file_data =
        new ("StructureData.cpp(446)") unsigned char[handle.size_by_name(name)];
    void *data = handle.data_by_name(name);
    MI_CpuCopy8(data, file_data, (int)handle.size_by_name(name));
    if (start_file != 0) {
        idx = forage_type * FORAGE_START_COLUMNS;
    } else {
        switch (season) {
        case SEASON_SPRING:
            step = FORAGE_COLUMNS;
            break;
        case SEASON_SUMMER:
            step = FORAGE_COLUMNS;
            break;
        case SEASON_FALL:
            step = FORAGE_COLUMNS;
            break;
        case SEASON_WINTER:
            step = FORAGE_COLUMNS_WINTER;
            break;
        }
        idx = forage_type * step;
        idx += forage_weather_column();
    }
    ForageQuota *quotas = reinterpret_cast<ForageQuota *>(file_data);
    /* rand_up_to includes its bound: an entry gives base .. base + random_extra. */
    if (quotas[idx].random_extra == 0)
        quota = quotas[idx].base;
    else
        quota = quotas[idx].base + rand_up_to(quotas[idx].random_extra);
    delete[] file_data;
    return quota;
}

/* The most pieces of forage type `forage_type` that `map` may hold: its FORAGE_START_CAP entry in
 * the map's start file. The Ranch and the rice paddy have no cap: 0xFFFF. */
int map_forage_type_cap(int forage_type, int map)
{
    char name[32];

    if (map == MAP_RANCH_AREA || map == MAP_RICE_FIELD_AREA)
        return 0xffff;
    today_season(); /* read, but this lookup has no season column */
    XbbTable handle(map_drop_data_image);
    strncpy(name, forage_filename(map, 1), 0x20);
    unsigned char *file_data =
        new ("StructureData.cpp(509)") unsigned char[handle.size_by_name(name)];
    void *data = handle.data_by_name(name);
    MI_CpuCopy8(data, file_data, (int)handle.size_by_name(name));
    int cap = file_data[(forage_type * FORAGE_START_COLUMNS + FORAGE_START_CAP) * sizeof(u16)];
    delete[] file_data;
    return cap;
}

/* Today's column in an area's season file (0 on a season's first day, else by the weather, with
 * winter's own mapping). */
int forage_weather_column(void)
{
    GameDate date;
    signed char season;
    signed char day;
    int weather;

    game_date_get(&date);
    season = date.season;
    day = date.day;
    weather = weather_get(0);

    if (season == SEASON_WINTER) {
        if (day == 0)
            return FORAGE_COLUMN_FIRST_DAY;
        switch (weather) {
        case WEATHER_SUNNY:
            return FORAGE_COLUMN_SUNNY;
        case WEATHER_CLEAR:
            return FORAGE_COLUMN_CLEAR;
        case WEATHER_CLOUDY:
            return FORAGE_COLUMN_CLOUDY;
        case WEATHER_SNOW:
            return FORAGE_COLUMN_RAIN;
        case WEATHER_BLIZZARD:
            return FORAGE_COLUMN_DRIZZLE;
        }
    } else {
        if (day == 0)
            return FORAGE_COLUMN_FIRST_DAY;
        switch (weather) {
        case WEATHER_SUNNY:
            return FORAGE_COLUMN_SUNNY;
        case WEATHER_CLEAR:
            return FORAGE_COLUMN_CLEAR;
        case WEATHER_CLOUDY:
            return FORAGE_COLUMN_CLOUDY;
        case WEATHER_RAIN:
            return FORAGE_COLUMN_RAIN;
        case WEATHER_DRIZZLE:
            return FORAGE_COLUMN_DRIZZLE;
        case WEATHER_TYPHOON:
            return FORAGE_COLUMN_TYPHOON;
        }
    }
    return 0;
}

/* A forage type's field look as a crop type (ForageType -> CropType), -1 for none. */
CropType map_forage_type_crop_type(int forage_type)
{
    switch (forage_type) {
    case FORAGE_WEEDS1:
        return CROP_WEEDS1;
    case FORAGE_WEEDS2:
        return CROP_WEEDS2;
    case FORAGE_STONE:
        return CROP_STONE;
    case FORAGE_BRANCH:
        return CROP_BRANCH;
    case FORAGE_STUMP:
        return CROP_STUMP;
    case FORAGE_BIG_STONE:
        return CROP_BIG_STONE;
    case FORAGE_ROCK:
        return CROP_ROCK;
    case FORAGE_MOON_DROP:
        return CROP_NONE;
    case FORAGE_PINKCAT_FLOWER:
        return CROP_NONE;
    case FORAGE_BLUE_MAGIC_FLOWER:
        return CROP_NONE;
    case FORAGE_RED_MAGIC_FLOWER:
        return CROP_NONE;
    case FORAGE_TOYFLOWER:
        return CROP_NONE;
    case FORAGE_BLUE_GRASS:
        return CROP_NONE;
    case FORAGE_GREEN_GRASS:
        return CROP_NONE;
    case FORAGE_RED_GRASS:
        return CROP_NONE;
    case FORAGE_YELLOW_GRASS:
        return CROP_NONE;
    case FORAGE_ORANGE_GRASS:
        return CROP_NONE;
    case FORAGE_PURPLE_GRASS:
        return CROP_NONE;
    case FORAGE_INDIGO_GRASS:
        return CROP_NONE;
    case FORAGE_WHITE_GRASS:
        return CROP_NONE;
    case FORAGE_SHIITAKE:
        return CROP_SHIITAKE;
    case FORAGE_MATSUTAKE:
        return CROP_MATSUTAKE;
    case FORAGE_TOADSTOOL:
        return CROP_TOADSTOOL;
    case FORAGE_NIGHT_UNTILL:
        return CROP_NONE;
    case FORAGE_NIGHT_LUMBER_BREAK:
        return CROP_NONE;
    case FORAGE_NIGHT_TREE_FELL:
        return CROP_NONE;
    default:
        return CROP_NONE;
    }
}

/* A forage type's item id (the pickup's ItemStack::item_id; Structure draws its item.bin icon). */
int map_forage_type_item_id(int forage_type)
{
    switch (forage_type) {
    case FORAGE_WEEDS1:
        return ITEM_WEEDS;
    case FORAGE_WEEDS2:
        return ITEM_WEEDS_2;
    case FORAGE_STONE:
        return ITEM_STONE;
    case FORAGE_BRANCH:
        return ITEM_BRANCH;
    case FORAGE_STUMP:
        return -1;
    case FORAGE_BIG_STONE:
        return -1;
    case FORAGE_ROCK:
        return -1;
    case FORAGE_MOON_DROP:
        return ITEM_MOON_DROP;
    case FORAGE_PINKCAT_FLOWER:
        return ITEM_PINKCAT_FLOWER;
    case FORAGE_BLUE_MAGIC_FLOWER:
        return ITEM_BLUE_MAGIC_FLOWER;
    case FORAGE_RED_MAGIC_FLOWER:
        return ITEM_RED_MAGIC_FLOWER;
    case FORAGE_TOYFLOWER:
        return ITEM_TOYFLOWER;
    case FORAGE_BLUE_GRASS:
        return ITEM_BLUE_GRASS;
    case FORAGE_GREEN_GRASS:
        return ITEM_GREEN_GRASS;
    case FORAGE_RED_GRASS:
        return ITEM_RED_GRASS;
    case FORAGE_YELLOW_GRASS:
        return ITEM_YELLOW_GRASS;
    case FORAGE_ORANGE_GRASS:
        return ITEM_ORANGE_GRASS;
    case FORAGE_PURPLE_GRASS:
        return ITEM_PURPLE_GRASS;
    case FORAGE_INDIGO_GRASS:
        return ITEM_INDIGO_GRASS;
    case FORAGE_WHITE_GRASS:
        return ITEM_WHITE_GRASS;
    case FORAGE_SHIITAKE:
        return ITEM_SHIITAKE;
    case FORAGE_MATSUTAKE:
        return ITEM_MATSUTAKE;
    case FORAGE_TOADSTOOL:
        return ITEM_TOADSTOOL;
    case FORAGE_NIGHT_UNTILL:
        return -1;
    case FORAGE_NIGHT_LUMBER_BREAK:
        return -1;
    case FORAGE_NIGHT_TREE_FELL:
        return -1;
    default:
        return -1;
    }
}

/* `forage_type`'s effect (the EffectManager id spawned where it is taken). */
int map_forage_type_effect(int forage_type)
{
    int effect_types[FORAGE_TYPE_COUNT] = {
        /* FORAGE_WEEDS1 */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_WEEDS2 */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_STONE */ EFFECT_BREAK_STONE,
        /* FORAGE_BRANCH */ EFFECT_BREAK_BRANCH,
        /* FORAGE_STUMP */ EFFECT_BREAK_STUMP_L,
        /* FORAGE_BIG_STONE */ EFFECT_BREAK_BIG_STONE,
        /* FORAGE_ROCK */ EFFECT_BREAK_ROCK,
        /* FORAGE_MOON_DROP */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_PINKCAT_FLOWER */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_BLUE_MAGIC_FLOWER */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_RED_MAGIC_FLOWER */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_TOYFLOWER */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_BLUE_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_GREEN_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_RED_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_YELLOW_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_ORANGE_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_PURPLE_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_INDIGO_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_WHITE_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_SHIITAKE */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_MATSUTAKE */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_TOADSTOOL */ EFFECT_SICKLE_SWING_GLASS,
        /* FORAGE_NIGHT_UNTILL */ -1,       // no effect
        /* FORAGE_NIGHT_LUMBER_BREAK */ -1, // no effect
        /* FORAGE_NIGHT_TREE_FELL */ -1,    // no effect
    };
    IOH_CHECK_COUNT(effect_types, FORAGE_TYPE_COUNT);

    return effect_types[forage_type];
}

/* The address of map-forage record `index` of the table of `map`. */
MapForageRecord *map_forage_record(int index, MapId map)
{
    map_forage_record_count(map); /* result unused: index is not checked */
    return GameState::instance()->forage_table_at(map) + index;
}

/* The weeds, flowers, grasses and mushrooms, not the stones, branches and stumps. */
#define SICKLE_CUT_FORAGE                                                                          \
    (1 << FORAGE_WEEDS1 | 1 << FORAGE_WEEDS2 |                                                     \
     ((1 << (FORAGE_TOADSTOOL + 1)) - (1 << FORAGE_MOON_DROP)))

/* Whether the sickle cuts forage type `type` (PlayerToolSwing::sickle_update tests it before
 * consuming the record). */
bool map_forage_type_sickle_cuts(int type)
{
    bool result = false;

    if ((unsigned int)type > FORAGE_TOADSTOOL) {
        result = false;
    } else {
        if (SICKLE_CUT_FORAGE & (1 << type))
            result = true;
    }
    return result;
}

/* Age the records (+10 a day, capped at 200). `unused` (the table index its
 * caller passes) is not read. */
void MapForageRecord::grow(MapForageRecord *records, int count, int unused)
{
    int i;

    for (i = 0; i < count; i++, records++) {
        if (records->type != -1) {
            records->size = records->size + 10;
            if (records->size > 200)
                records->size = ITEM_GRADE_MAX;
        }
    }
}

/* Empty all `count` records (`unused`, the map the callers pass, is not read). */
void MapForageRecord::clear_all(MapForageRecord *records, int count, int unused)
{
    int i;

    for (i = 0; i < count; i++) {
        records[i].type = -1;
        records[i].pos.x = 0;
        records[i].pos.y = 0;
        records[i].pos.z = 0;
        records[i].quality = 0;
        records[i].size = 0;
        records[i].freshness = 0;
        records[i].count = 0;
    }
}

/* Empty record `index` (`unused`, the table index the callers pass, is not read). */
bool MapForageRecord::clear(MapForageRecord *records, int index, int unused)
{
    records[index].type = -1;
    records[index].pos.x = 0;
    records[index].pos.y = 0;
    records[index].pos.z = 0;
    records[index].quality = 0;
    records[index].size = 0;
    records[index].freshness = 0;
    records[index].count = 0;
    return false;
}

/* The name of an area's file for today's season (or its start file), in the name buffer. */
char *forage_filename(int map, int start_file)
{
    GameDate date;
    int season;

    game_date_get(&date);
    season = date.season;
    strncpy(forage_filename_buffer, forage_area_names[map], 0x20);
    if (start_file != 0) {
        strncat(forage_filename_buffer, "start.bin", 9);
    } else {
        switch (season) {
        case SEASON_SPRING:
            strncat(forage_filename_buffer, "spring.bin", 10);
            break;
        case SEASON_SUMMER:
            strncat(forage_filename_buffer, "summer.bin", 10);
            break;
        case SEASON_FALL:
            strncat(forage_filename_buffer, "autumn.bin", 10);
            break;
        case SEASON_WINTER:
            strncat(forage_filename_buffer, "winter.bin", 10);
            break;
        }
    }
    return forage_filename_buffer;
}

/* A random position in one of the spawn areas of `map`: x and z drawn from the area's
 * ranges (tenths of a unit, offset by 5000 for the unsigned draw), y 0. */
void map_forage_random_position(int map, VecFx32 *out)
{
    const SpawnArea *areas;
    int count;
    int idx;
    float x;
    float z;
    float scaled;

    switch (map) {
    case MAP_MOUNTAINTOP_AREA:
        areas = map_forage_spawn_areas_mountaintop;
        count = MOUNTAINTOP_SPAWN_AREAS;
        break;
    case MAP_MOUNTAIN_AREA:
        areas = map_forage_spawn_areas_mountain;
        count = MOUNTAIN_SPAWN_AREAS;
        break;
    case MAP_FOREST_AREA:
        areas = map_forage_spawn_areas_forest;
        count = FOREST_SPAWN_AREAS;
        break;
    case MAP_WEST_TOWN_AREA:
        areas = map_forage_spawn_areas_west_town;
        count = WEST_TOWN_SPAWN_AREAS;
        break;
    case MAP_EAST_TOWN_AREA:
        areas = map_forage_spawn_areas_east_town;
        count = EAST_TOWN_SPAWN_AREAS;
        break;
    case MAP_BEACH_AREA:
        areas = map_forage_spawn_areas_beach;
        count = BEACH_SPAWN_AREAS;
        break;
    case MAP_JUNGLE_AREA:
        areas = map_forage_spawn_areas_jungle;
        count = JUNGLE_SPAWN_AREAS;
        break;
    }
    /* rand_up_to includes its bound, so idx still covers every area. */
    count -= 1;
    /* Every area has the same odds whatever its size, so forage packs densest in the small
     * areas. */
    idx = rand_up_to(count);
    x = rand_range(areas[idx].x_min + 5000, areas[idx].x_max + 5000);
    z = rand_range(areas[idx].z_min + 5000, areas[idx].z_max + 5000);
    x = x - 5000.0f;
    z = z - 5000.0f;
    x = x / 10.0f;
    z = z / 10.0f;
    out->x = FX_F32_TO_FX32(x);
    out->y = 0;
    out->z = FX_F32_TO_FX32(z);
}

/* One word, three spaces and a NUL; no code reads it. */
static const u32 s_unk_020ccf78[] = {0x00202020};
