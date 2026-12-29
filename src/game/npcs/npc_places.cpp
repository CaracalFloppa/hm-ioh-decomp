/* npc_places.cpp: the place id of each map index and two small class tables. An inhabitant's
 * schedule names places; InhabitantManager turns them into map indices here. */
#include "game/npcs/npc_places.hpp"

#include "common/game_stat_ids.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/calendar/weather.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/schedule.hpp"

// --------------------
// DATA
// --------------------

/* GameState::marriage_state (0 single, 1 married to the player, 2 to the rival) as a schedule's
 * class. */
static const int marriage_classes[] = {0, 1, 2};
static const int weather_classes[WEATHER_COUNT] = {
    /* WEATHER_SUNNY */ SCHEDULE_WEATHER_FAIR,
    /* WEATHER_CLEAR */ SCHEDULE_WEATHER_FAIR,
    /* WEATHER_CLOUDY */ SCHEDULE_WEATHER_FAIR,
    /* WEATHER_RAIN */ SCHEDULE_WEATHER_WET,
    /* WEATHER_DRIZZLE */ SCHEDULE_WEATHER_WET,
    /* WEATHER_SNOW */ SCHEDULE_WEATHER_WET,
    /* WEATHER_TYPHOON */ SCHEDULE_WEATHER_STORM,
    /* WEATHER_BLIZZARD */ SCHEDULE_WEATHER_STORM,
};
IOH_CHECK_COUNT(weather_classes, WEATHER_COUNT);
/* The place id of each map index (-1 none). All sizes of the player's house have one place, and so
 * do those of the Inn, those of the Hotel, and the mine's maps. */
static const int map_places[MAP_COUNT] = {
    /* MAP_MOUNTAINTOP_AREA */ 0,
    /* MAP_MOUNTAIN_AREA */ 1,
    /* MAP_FOREST_AREA */ 2,
    /* MAP_WEST_TOWN_AREA */ 3,
    /* MAP_EAST_TOWN_AREA */ 4,
    /* MAP_BEACH_AREA */ 5,
    /* MAP_JUNGLE_AREA */ 6,
    /* MAP_MEADOW_AREA */ 7,
    /* MAP_RANCH_AREA */ 8,
    /* MAP_RICE_FIELD_AREA */ 9,
    /* MAP_CHURCH_ROOM */ 10,
    /* MAP_WITCH_ROOM */ 11,
    /* MAP_INN_SMALL_ROOM */ 12,
    /* MAP_INN_LARGE_ROOM */ 12,
    /* MAP_INNAGUA01_ROOM */ 13,
    /* MAP_INNAGUB01_ROOM */ 14,
    /* MAP_INNAGUC01_ROOM */ 15,
    /* MAP_INNAGUD01_ROOM */ 16,
    /* MAP_CHEN_SHOP_ROOM */ 17,
    /* MAP_TARO_HOUSE_ROOM */ 18,
    /* MAP_CARPENTER_ROOM */ 19,
    /* MAP_ANIMAL_STORE_ROOM */ 20,
    /* MAP_RICH01_ROOM */ 21,
    /* MAP_RICH02_ROOM */ 22,
    /* MAP_RICHUP_ROOM */ 23,
    /* MAP_GOURMET_ROOM */ 24,
    /* MAP_IDOL_ROOM */ 25,
    /* MAP_DINER_ROOM */ 26,
    /* MAP_CAFE_ROOM */ 27,
    /* MAP_HOTEL_SMALL_ROOM */ 28,
    /* MAP_HOTEL_LARGE_ROOM */ 28,
    /* MAP_INNBGUA_ROOM */ 29,
    /* MAP_INNBGUB_ROOM */ 30,
    /* MAP_INNBGUC_ROOM */ 31,
    /* MAP_INNBGUD_ROOM */ 32,
    /* MAP_INNBGUE_ROOM */ 33,
    /* MAP_FISHER_ROOM */ 34,
    /* MAP_TENT_ROOM */ 35,
    /* MAP_MY01_ROOM */ NPC_PLACE_MY_ROOMS,
    /* MAP_MY02_ROOM */ NPC_PLACE_MY_ROOMS,
    /* MAP_MY03_ROOM */ NPC_PLACE_MY_ROOMS,
    /* MAP_MY04_ROOM */ NPC_PLACE_MY_ROOMS,
    /* MAP_STABLE_ROOM */ -1,           // no place
    /* MAP_BARN_SMALL_ROOM */ -1,       // no place
    /* MAP_BARN_MEDIUM_ROOM */ -1,      // no place
    /* MAP_BARN_XL_ROOM */ -1,          // no place
    /* MAP_COOP_SMALL_ROOM */ -1,       // no place
    /* MAP_COOP_MEDIUM_ROOM */ -1,      // no place
    /* MAP_COOP_XL_ROOM */ -1,          // no place
    /* MAP_MAKER_SHED_SMALL_ROOM */ -1, // no place
    /* MAP_MAKER_SHED_XL_ROOM */ -1,    // no place
    /* MAP_GREENHOUSE_SMALL_ROOM */ -1, // no place
    /* MAP_GREENHOUSE_XL_ROOM */ -1,    // no place
    /* MAP_MINEA_ROOM */ NPC_PLACE_MINE,
    /* MAP_MINEB_ROOM */ NPC_PLACE_MINE,
    /* MAP_MINEC_ROOM */ NPC_PLACE_MINE,
    /* MAP_MINED_ROOM */ NPC_PLACE_MINE,
    /* MAP_MINEE_ROOM */ NPC_PLACE_MINE,
    /* MAP_OPENING */ NPC_PLACE_PLAYER_HOUSE,
};
IOH_CHECK_COUNT(map_places, MAP_COUNT);

// --------------------
// FUNCTIONS
// --------------------

/* The map index of place `place`; NPC_PLACE_PLAYER_HOUSE picks the house of the house's size. Of
 * several maps with one place (NPC_PLACE_MY_ROOMS, the Inn, the Hotel, the mine) it is always the
 * first. -1 when there is none. */
int npc_place_map_get(int place)
{
    int i;

    if (place == NPC_PLACE_PLAYER_HOUSE) {
        switch (GameState::instance()->stat_get(STAT_HOUSE_SIZE)) {
        case HOUSE_SIZE_SMALL:
            return MAP_MY01_ROOM;
        case HOUSE_SIZE_MEDIUM:
            return MAP_MY02_ROOM;
        case HOUSE_SIZE_LARGE:
            return MAP_MY03_ROOM;
        case HOUSE_SIZE_XL:
            return MAP_MY04_ROOM;
        }
        return -1;
    }
    for (i = 0; i < MAP_COUNT; i++) {
        if (map_places[i] == place)
            return i;
    }
    return -1;
}

int npc_map_place_get(MapId map)
{
    return map_places[map];
}

int npc_weather_class_get(int index)
{
    return weather_classes[index];
}

int npc_marriage_class_get(CoupleState marriage_state)
{
    return marriage_classes[marriage_state];
}
