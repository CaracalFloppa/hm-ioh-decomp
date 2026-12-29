/* StructureData.hpp: the island's forage: its records, how much grows, where. */
#ifndef IOH_STRUCTUREDATA_HPP
#define IOH_STRUCTUREDATA_HPP

#include "common/fx.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"
#include "game/field/crop_data.hpp"

/* The forage tables' sizes, by field map (map_forage_record_count; GameState's MapForageTables),
 * and the number of maps with files of their own in dropData.bin (forage_area_names). */
#define FORAGE_MOUNTAINTOP_RECORDS 11
#define FORAGE_MOUNTAIN_RECORDS 99
#define FORAGE_FOREST_RECORDS 125
#define FORAGE_WEST_TOWN_RECORDS 60
#define FORAGE_EAST_TOWN_RECORDS 83
#define FORAGE_BEACH_RECORDS 25
#define FORAGE_JUNGLE_RECORDS 135
#define FORAGE_FILE_AREAS (MAP_RICE_FIELD_AREA + 1)

/* forage_weather_column's columns: a season's first day, then the day's weather (Winter's snow in
 * the rain columns). */
enum ForageWeatherColumn {
    FORAGE_COLUMN_FIRST_DAY,
    FORAGE_COLUMN_SUNNY,
    FORAGE_COLUMN_CLEAR,
    FORAGE_COLUMN_CLOUDY,
    FORAGE_COLUMN_RAIN,    /* Winter: snow */
    FORAGE_COLUMN_DRIZZLE, /* Winter: blizzard */
    FORAGE_COLUMN_TYPHOON,
    FORAGE_COLUMNS
};
#define FORAGE_COLUMNS_WINTER FORAGE_COLUMN_TYPHOON /* no typhoon column */

/* The columns of an area's start.bin, two halfwords per forage type: the entry
 * map_forage_quota_roll reads with `start_file` set, and the type's cap (map_forage_type_cap's low
 * byte). */
enum ForageStartColumn { FORAGE_START_QUOTA, FORAGE_START_CAP, FORAGE_START_COLUMNS };

/* One map-forage record: one pickup placed on the field. GameState::forage_tables has a table for
 * each forage map. The grades become the pickup's; the size grows by 10 a day up to 200
 * (MapForageRecord::grow). */
struct MapForageRecord {
    /* The table walks: `records` is one map's table (GameState::forage_table_at(map)), `count` its
     * record count (map_forage_record_count). */
    static bool spawn(MapForageRecord *records, int forage_type, int count, int map);
    static void grow(MapForageRecord *records, int count, int unused);
    static void clear_all(MapForageRecord *records, int count, int unused);
    static bool clear(MapForageRecord *records, int index, int unused);

    s32 type;    /* -1 = empty; the forage type (ForageType, game/field/forage_types.hpp) */
    VecFx32 pos; /* the record's field position */
    u8 quality;
    u8 size;
    u8 freshness;
    u8 count; /* the amount left (ForageManager::break_hit) */
};
IOH_CHECK_OFFSET(MapForageRecord, pos, 0x04);
IOH_CHECK_OFFSET(MapForageRecord, size, 0x11);
IOH_CHECK_OFFSET(MapForageRecord, count, 0x13);
IOH_CHECK_SIZE(MapForageRecord, 0x14);

/* The drop data image (rom/drop/dropData.bin) and how much forage it allows. */
void map_drop_data_load(void);
void map_drop_data_free(void);
int map_forage_quota_roll(int forage_type, int map, int start_file);
int map_forage_type_cap(int forage_type, int map);
int forage_weather_column(void);
char *forage_filename(int map, int start_file);
void map_forage_random_position(int map, VecFx32 *out);

/* The map-forage records and the forage types. */
int map_forage_record_count(int map);
CropType map_forage_type_crop_type(int forage_type);
int map_forage_type_item_id(int forage_type);
int map_forage_type_effect(int forage_type);
MapForageRecord *map_forage_record(int index, MapId map);
bool map_forage_type_sickle_cuts(int type);

#endif
