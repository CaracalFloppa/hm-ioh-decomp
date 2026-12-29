/* npc_places.hpp: the place id of each map index (an inhabitant's schedule names places) and
 * the weather and marriage-state class tables. */
#ifndef IOH_NPC_PLACES_HPP
#define IOH_NPC_PLACES_HPP

#include "game/game_state/game_state.hpp"

/* The schedule places the code names: the player's house at its current size (npc_place_map_get
 * turns it into MAP_MY01_ROOM .. MAP_MY04_ROOM by STAT_HOUSE_SIZE; the other places come from
 * map_places), the place of the house's maps and the mine's. */
enum NpcPlace {
    NPC_PLACE_MY_ROOMS = 0x24,     /* npc_map_place_get of MAP_MY01_ROOM .. MAP_MY04_ROOM */
    NPC_PLACE_PLAYER_HOUSE = 0x25, /* whoever is here sleeps (InhabitantManager::spawn_scheduled) */
    NPC_PLACE_MINE = 0x26,         /* npc_map_place_get of the mine's floors */
};

int npc_place_map_get(int place); /* -1 none */
int npc_map_place_get(MapId map);
/* `index` is a Weather. */
int npc_weather_class_get(int index);
int npc_marriage_class_get(CoupleState marriage_state); /* the identity */

#endif /* IOH_NPC_PLACES_HPP */
