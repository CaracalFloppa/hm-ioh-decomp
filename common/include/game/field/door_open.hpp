/* Whether a building's door is open now. */
#ifndef IOH_DOOR_OPEN_HPP
#define IOH_DOOR_OPEN_HPP

#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"

/* The island's doors, as SCRIPT_CMD_DOOR_IS_OPEN names them. The NONE ones lead nowhere the game
 * checks; no script asks for them, nor for the mine's. */
enum MapDoor {
    MAP_DOOR_NONE_0 = 0,
    MAP_DOOR_NONE_1 = 1,
    MAP_DOOR_NONE_2 = 2,
    MAP_DOOR_NONE_3 = 3,
    MAP_DOOR_NONE_4 = 4,
    MAP_DOOR_NONE_5 = 5,
    MAP_DOOR_NONE_6 = 6,
    MAP_DOOR_NONE_7 = 7,
    MAP_DOOR_NONE_8 = 8,
    MAP_DOOR_NONE_9 = 9,
    MAP_DOOR_INN = 10,
    MAP_DOOR_TARO_HOUSE = 11,
    MAP_DOOR_MIRABELLE_SHOP = 12,
    MAP_DOOR_GANNON_SHOP = 13,
    MAP_DOOR_CHEN_STORE = 14,
    MAP_DOOR_DINER = 15,
    MAP_DOOR_CAFE = 16,
    MAP_DOOR_MANSION = 17,
    MAP_DOOR_LANNA_HOUSE = 18,
    MAP_DOOR_PIERRE_HOUSE = 19,
    MAP_DOOR_HOTEL = 20,
    MAP_DOOR_CHURCH = 21,
    MAP_DOOR_WITCH_PRINCESS_HOUSE = 22,
    MAP_DOOR_DENNY_HOUSE = 23,
    MAP_DOOR_TENT_LEFT = 24,  /* the tent's left door */
    MAP_DOOR_TENT_RIGHT = 25, /* its right door */
    MAP_DOOR_MINE = 26,
    MAP_DOOR_NONE_27 = 27,
    MAP_DOOR_NONE_28 = 28,
    MAP_DOOR_NONE_29 = 29,
    MAP_DOOR_NONE_30 = 30,
    MAP_DOOR_NONE_31 = 31,
    MAP_DOOR_NONE_32 = 32,
    MAP_DOOR_NONE_33 = 33,
    MAP_DOOR_NONE_34 = 34,
    MAP_DOOR_NONE_35 = 35,
    MAP_DOOR_NONE_36 = 36,
    MAP_DOOR_NONE_37 = 37,
};

/* Starry Night's host opens the door for these hours. */
#define STARRY_NIGHT_START_HOUR 18
#define STARRY_NIGHT_END_HOUR 22
/* until DAY_START_HOUR */
#define DOORS_LOCK_HOUR 23

bool is_door_open(int door);
MapId door_map(int door);
bool map_closed_for_festival(MapId map);
bool map_closed_by_schedule(MapId map);
bool inhabitant_scheduled_in(NpcId inhabitant, MapId map);
bool is_starry_night_host_map(MapId map);

#endif
