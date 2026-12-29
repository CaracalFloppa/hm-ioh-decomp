/* Whether a building's door is open now. A door leads to a map: a festival shuts every door, and
 * Starry Night only the host's, but for its evening hours; otherwise a door is open while someone
 * who lives or works there is scheduled inside. */
#include "game/field/door_open.hpp"

#include "common/game_stat_ids.hpp"
#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/types.h"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* A door that leads nowhere the game checks is always open. */
bool is_door_open(int door)
{
    MapId map = door_map(door);

    if (map == MAP_NONE)
        return true;
    if (map_closed_for_festival(map))
        return false;
    return !map_closed_by_schedule(map);
}

/* The map behind a door, or -1. The inn, the hotel and the mansion change theirs when they are
 * remodeled. */
MapId door_map(int door)
{
    GameState *game_state = GameState::instance();

    switch (door) {
    case MAP_DOOR_NONE_0:
    case MAP_DOOR_NONE_1:
    case MAP_DOOR_NONE_3:
    case MAP_DOOR_NONE_5:
    case MAP_DOOR_NONE_7:
    case MAP_DOOR_NONE_9:
        return MAP_NONE;
    case MAP_DOOR_MIRABELLE_SHOP:
        return MAP_ANIMAL_STORE_ROOM;
    case MAP_DOOR_TARO_HOUSE:
        return MAP_TARO_HOUSE_ROOM;
    case MAP_DOOR_GANNON_SHOP:
        return MAP_CARPENTER_ROOM;
    case MAP_DOOR_INN:
        switch (game_state->stat_get(STAT_INN_STAGE)) {
        case DEVELOPMENT_NOT_BUILT:
            return MAP_NONE;
        case DEVELOPMENT_BUILT:
            return MAP_INN_SMALL_ROOM;
        case DEVELOPMENT_REMODELED:
            return MAP_INN_LARGE_ROOM;
        default:
            break;
        }
        /* fall through */
    case MAP_DOOR_CHEN_STORE:
        return MAP_CHEN_SHOP_ROOM;
    case MAP_DOOR_CAFE:
        return MAP_CAFE_ROOM;
    case MAP_DOOR_HOTEL:
        switch (game_state->stat_get(STAT_HOTEL_STAGE)) {
        case DEVELOPMENT_NOT_BUILT:
            return MAP_NONE;
        case DEVELOPMENT_BUILT:
            return MAP_HOTEL_SMALL_ROOM;
        case DEVELOPMENT_REMODELED:
            return MAP_HOTEL_LARGE_ROOM;
        default:
            break;
        }
        /* fall through */
    case MAP_DOOR_DINER:
        return MAP_DINER_ROOM;
    case MAP_DOOR_LANNA_HOUSE:
        return MAP_IDOL_ROOM;
    case MAP_DOOR_PIERRE_HOUSE:
        return MAP_GOURMET_ROOM;
    case MAP_DOOR_MANSION:
        switch (game_state->stat_get(STAT_MANSION_STAGE)) {
        case DEVELOPMENT_NOT_BUILT:
            return MAP_NONE;
        case DEVELOPMENT_BUILT:
            return MAP_RICH01_ROOM;
        case DEVELOPMENT_REMODELED:
            return MAP_RICH02_ROOM;
        default:
            break;
        }
        /* fall through */
    case MAP_DOOR_CHURCH:
        return MAP_CHURCH_ROOM;
    case MAP_DOOR_WITCH_PRINCESS_HOUSE:
        return MAP_WITCH_ROOM;
    case MAP_DOOR_DENNY_HOUSE:
        return MAP_FISHER_ROOM;
    case MAP_DOOR_TENT_LEFT:
    case MAP_DOOR_TENT_RIGHT:
        return MAP_TENT_ROOM;
    case MAP_DOOR_MINE:
        return MAP_MINEA_ROOM;
    case MAP_DOOR_NONE_27:
    case MAP_DOOR_NONE_28:
    case MAP_DOOR_NONE_29:
    case MAP_DOOR_NONE_30:
    case MAP_DOOR_NONE_31:
    case MAP_DOOR_NONE_32:
    case MAP_DOOR_NONE_33:
    case MAP_DOOR_NONE_34:
    case MAP_DOOR_NONE_35:
    case MAP_DOOR_NONE_36:
    case MAP_DOOR_NONE_37:
        return MAP_NONE;
    }
    return MAP_NONE;
}

/* Whether the day's festival shuts the map. On Starry Night the host the player accepted opens
 * the door only from 18:00 to 22:00. */
bool map_closed_for_festival(MapId map)
{
    GameDate today;
    GameDate date;
    Clock clock;

    if (festival_gathering_active())
        return true;
    game_date_get(&date);
    today = date;
    clock = *game_clock_get();
    if (festival_resolve(&today) == FESTIVAL_STARRY_NIGHT) {
        if (clock.hour < STARRY_NIGHT_START_HOUR || clock.hour >= STARRY_NIGHT_END_HOUR)
            return is_starry_night_host_map(map);
    }
    return false;
}

/* Whether the hour or the schedules shut the map. The doors lock at 23:00 and are still locked
 * at 6:00 itself; by day a map with no one listed here is always open. The Starry Night
 * host's is never shut here, not even at night. */
bool map_closed_by_schedule(MapId map)
{
    Clock clock;

    if (is_starry_night_host_map(map))
        return false;
    clock = *game_clock_get();
    if (clock.hour * MINUTES_PER_HOUR + clock.minute >= DOORS_LOCK_HOUR * MINUTES_PER_HOUR)
        return true;
    if (clock.hour * MINUTES_PER_HOUR + clock.minute <= DAY_START_HOUR * MINUTES_PER_HOUR)
        return true;
    switch (map) {
    case MAP_CHURCH_ROOM:
        if (!inhabitant_scheduled_in(NPC_NATHAN, map) && !inhabitant_scheduled_in(NPC_ALISA, map))
            break;
        return false;
    case MAP_WITCH_ROOM:
        if (!inhabitant_scheduled_in(NPC_WITCH_PRINCESS, map))
            break;
        return false;
    case MAP_CHEN_SHOP_ROOM:
        if (!inhabitant_scheduled_in(NPC_CHEN, map) && !inhabitant_scheduled_in(NPC_CHARLIE, map))
            break;
        return false;
    case MAP_TARO_HOUSE_ROOM:
        if (!inhabitant_scheduled_in(NPC_TARO, map) && !inhabitant_scheduled_in(NPC_FELICIA, map) &&
            !inhabitant_scheduled_in(NPC_NATALIE, map) &&
            !inhabitant_scheduled_in(NPC_ELLIOT, map) && !inhabitant_scheduled_in(NPC_JULIA, map))
            break;
        return false;
    case MAP_CARPENTER_ROOM:
        if (!inhabitant_scheduled_in(NPC_GANNON, map) && !inhabitant_scheduled_in(NPC_ELIZA, map))
            break;
        return false;
    case MAP_ANIMAL_STORE_ROOM:
        if (!inhabitant_scheduled_in(NPC_MIRABELLE, map) &&
            !inhabitant_scheduled_in(NPC_JULIA, map) && !inhabitant_scheduled_in(NPC_ELLIOT, map))
            break;
        return false;
    case MAP_RICH01_ROOM:
    case MAP_RICH02_ROOM:
    case MAP_RICHUP_ROOM:
        if (map == MAP_RICH01_ROOM) {
            if (!inhabitant_scheduled_in(NPC_SABRINA, map) &&
                !inhabitant_scheduled_in(NPC_REGIS, map) &&
                !inhabitant_scheduled_in(NPC_VAUGHN, map))
                break;
            return false;
        }
        if (!inhabitant_scheduled_in(NPC_SABRINA, MAP_RICH02_ROOM) &&
            !inhabitant_scheduled_in(NPC_SABRINA, MAP_RICHUP_ROOM) &&
            !inhabitant_scheduled_in(NPC_REGIS, MAP_RICH02_ROOM) &&
            !inhabitant_scheduled_in(NPC_REGIS, MAP_RICHUP_ROOM) &&
            !inhabitant_scheduled_in(NPC_VAUGHN, MAP_RICH02_ROOM) &&
            !inhabitant_scheduled_in(NPC_VAUGHN, MAP_RICHUP_ROOM))
            break;
        return false;
    case MAP_GOURMET_ROOM:
        if (!inhabitant_scheduled_in(NPC_PIERRE, map) && !inhabitant_scheduled_in(NPC_NATALIE, map))
            break;
        return false;
    case MAP_IDOL_ROOM:
        if (!inhabitant_scheduled_in(NPC_LANNA, map) && !inhabitant_scheduled_in(NPC_DENNY, map))
            break;
        return false;
    case MAP_FISHER_ROOM:
        if (!inhabitant_scheduled_in(NPC_DENNY, map) && !inhabitant_scheduled_in(NPC_LANNA, map))
            break;
        return false;
    case MAP_TENT_ROOM:
        if (!inhabitant_scheduled_in(NPC_SHEA, map) && !inhabitant_scheduled_in(NPC_WADA, map))
            break;
        return false;
    default:
        return false;
    }
    return true;
}

/* Whether the day's schedule puts the inhabitant on `map` now, wherever the actor is. */
bool inhabitant_scheduled_in(NpcId inhabitant, MapId map)
{
    int scheduled;

    scheduled = InhabitantManager::instance()->scheduled_map_get(inhabitant);
    return map == scheduled;
}

/* Whether `map` is the home of the Starry Night host the player accepted. */
bool is_starry_night_host_map(MapId map)
{
    switch (GameState::instance()->stat_get(STAT_STARRY_NIGHT_HOST)) {
    case STARRY_NIGHT_HOST_NATALIE:
        if (map == MAP_TARO_HOUSE_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_JULIA:
        if (map == MAP_ANIMAL_STORE_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_LANNA:
        if (map == MAP_IDOL_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_SABRINA:
        if (map == MAP_RICH01_ROOM || map == MAP_RICH02_ROOM || map == MAP_RICHUP_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_ELLIOT:
        if (map == MAP_TARO_HOUSE_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_VAUGHN:
        if (map == MAP_ANIMAL_STORE_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_DENNY:
        if (map == MAP_FISHER_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_PIERRE:
        if (map == MAP_GOURMET_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_SHEA:
        if (map == MAP_TENT_ROOM)
            return true;
        break;
    case STARRY_NIGHT_HOST_MARK:
        break;
    }
    return false;
}
