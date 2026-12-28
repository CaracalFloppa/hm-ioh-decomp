/* The forage on each of the outdoor maps: placed at a new game, then aged and refilled every
 * day, and all new in each season. */
#include "game/field/map_forage_tables.hpp"

#include "common/map_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/development/StructureData.hpp"
#include "game/field/forage_types.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

inline void GameState::forage_tables_clear()
{
    MapForageRecord::clear_all(forage_tables.mountaintop, FORAGE_MOUNTAINTOP_RECORDS,
                               MAP_MOUNTAINTOP_AREA);
    MapForageRecord::clear_all(forage_tables.mountain, FORAGE_MOUNTAIN_RECORDS, MAP_MOUNTAIN_AREA);
    MapForageRecord::clear_all(forage_tables.forest, FORAGE_FOREST_RECORDS, MAP_FOREST_AREA);
    MapForageRecord::clear_all(forage_tables.west_town, FORAGE_WEST_TOWN_RECORDS,
                               MAP_WEST_TOWN_AREA);
    MapForageRecord::clear_all(forage_tables.east_town, FORAGE_EAST_TOWN_RECORDS,
                               MAP_EAST_TOWN_AREA);
    MapForageRecord::clear_all(forage_tables.beach, FORAGE_BEACH_RECORDS, MAP_BEACH_AREA);
    MapForageRecord::clear_all(forage_tables.jungle, FORAGE_JUNGLE_RECORDS, MAP_JUNGLE_AREA);
}

void GameState::forage_tables_reset()
{
    forage_tables_clear();
    map_forage_place_new_game();
}

/* A map's forage table, or null: the meadow, the ranch and the rice field have none. */
MapForageRecord *GameState::forage_table_at(int map)
{
    switch (map) {
    case MAP_MOUNTAINTOP_AREA:
        return forage_tables.mountaintop;
    case MAP_MOUNTAIN_AREA:
        return forage_tables.mountain;
    case MAP_FOREST_AREA:
        return forage_tables.forest;
    case MAP_WEST_TOWN_AREA:
        return forage_tables.west_town;
    case MAP_EAST_TOWN_AREA:
        return forage_tables.east_town;
    case MAP_BEACH_AREA:
        return forage_tables.beach;
    case MAP_JUNGLE_AREA:
        return forage_tables.jungle;
    }
    return 0;
}

void GameState::map_forage_place_new_game()
{
    map_forage_place(true);
}

void GameState::forage_tables_age_day()
{
    int i;

    for (i = 0; i <= MAP_MEADOW_AREA; i++) {
        MapForageRecord::grow(forage_table_at(i), map_forage_record_count(i), i);
    }
}

/* The day's new forage. A season's first day starts from empty tables. */
void GameState::forage_tables_new_day()
{
    GameDate today;

    game_date_get(&today);
    if (today.day == 0) {
        forage_tables_clear();
    }
    map_forage_place(false);
}

/* Place the day's forage on every map: of each kind as many as the day's quota says, up to the
 * most the map may hold. */
void map_forage_place(bool new_game)
{
    int quota[FORAGE_TYPE_COUNT];
    int cap[FORAGE_TYPE_COUNT];
    int counts[FORAGE_TYPE_COUNT];
    int map;
    int i;
    int type;
    bool done;
    bool placed;
    int record_index;

    map_drop_data_load();
    for (map = 0; map <= MAP_MEADOW_AREA; map++) {
        for (i = 0; i < FORAGE_TYPE_COUNT; i++) {
            quota[i] = map_forage_quota_roll(i, map, new_game);
            cap[i] = map_forage_type_cap(i, map);
            counts[i] = 0;
        }
        for (record_index = 0; record_index < map_forage_record_count(map); record_index++) {
            MapForageRecord *records = GameState::instance()->forage_table_at(map);
            int present_type = records[record_index].type;
            if (present_type != -1)
                counts[present_type]++;
        }
        do {
            for (type = 0; type < FORAGE_TYPE_COUNT; type++) {
                placed = false;
                /* the night's damage is no forage (Ground::debris_place) */
                if ((unsigned int)(type - FORAGE_NIGHT_UNTILL) <=
                    FORAGE_NIGHT_TREE_FELL - FORAGE_NIGHT_UNTILL) {
                    quota[type] = 0;
                    continue;
                }
                if (counts[type] >= cap[type]) {
                    counts[type] = cap[type];
                } else if (quota[type] > 0) {
                    placed = MapForageRecord::spawn(GameState::instance()->forage_table_at(map),
                                                    type, map_forage_record_count(map), map);
                    counts[type]++;
                }
                if (placed) {
                    if (quota[type] > 0)
                        quota[type]--;
                } else {
                    quota[type] = 0;
                }
            }
            done = true;
            for (type = 0; type < FORAGE_TYPE_COUNT; type++) {
                if (quota[type] != 0)
                    done = false;
            }
        } while (!done);
    }
    map_drop_data_free();
}
