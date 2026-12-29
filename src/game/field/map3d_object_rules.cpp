/* map3d_object_rules.cpp: which of a map's objects, signs and doors stand and how they look, by
 * the game's state. Map3d asks when it loads a map. */
#include "game/field/map3d_object_rules.hpp"

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/map_object_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Which of its models a map's object shows: 0 is the first, 1 the next and so on, -1 hides the
 * object. Every map has an object list of its own (common/map_object_ids.hpp), so each has a
 * function of its own below: buildings and rooms go by their upgrades, the festivals' things by
 * the day. */
int map_object_variant_get(MapId map_type, int object)
{
    switch (map_type) {
    case MAP_RANCH_AREA:
        return map_object_variant_ranch_area(object);
    case MAP_FOREST_AREA:
        return map_object_variant_forest_area(object);
    case MAP_WEST_TOWN_AREA:
        return map_object_variant_west_town_area(object);
    case MAP_EAST_TOWN_AREA:
        return map_object_variant_east_town_area(object);
    case MAP_BEACH_AREA:
        return map_object_variant_beach_area(object);
    case MAP_MEADOW_AREA:
        return map_object_variant_meadow_area(object);
    case MAP_MY01_ROOM:
        return map_object_variant_my01_room(object);
    case MAP_MY02_ROOM:
        return map_object_variant_my02_room(object);
    case MAP_MY03_ROOM:
        return map_object_variant_my03_room(object);
    case MAP_MY04_ROOM:
        return map_object_variant_my04_room(object);
    case MAP_MAKER_SHED_SMALL_ROOM:
        return map_object_variant_maker_shed_small_room(object);
    case MAP_MAKER_SHED_XL_ROOM:
        return map_object_variant_maker_shed_xl_room(object);
    case MAP_GREENHOUSE_SMALL_ROOM:
    case MAP_GREENHOUSE_XL_ROOM:
        return map_object_variant_greenhouse_room(object);
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
        if (object == BARN_OBJ_SHIPMENT) {
            if (GameState::instance()->stat_get(STAT_BARN_BIN) != 1) {
                return -1;
            }
        }
        break;
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
        if (object == COOP_OBJ_SHIPMENT) {
            if (GameState::instance()->stat_get(STAT_COOP_BIN) != 1) {
                return -1;
            }
        }
        break;
    case MAP_TENT_ROOM:
        if (object == TENT_OBJ_DOGUA) {
            if (GameState::instance()->stat_get(STAT_WADA_TOWER) != 1) {
                return -1;
            }
        }
        if (object == TENT_OBJ_DOGUB) {
            if (GameState::instance()->stat_get(STAT_WADA_TOWER) != 0) {
                return -1;
            }
        }
        break;
    }
    return 0;
}

int map_object_variant_ranch_area(int object)
{
    int variant = 0;

    switch (object) {
    case RANCH_OBJ_MY:
        variant = GameState::instance()->stat_get(STAT_HOUSE_SIZE);
        break;
    case RANCH_OBJ_PETSILO:
        variant = GameState::instance()->stat_get(STAT_STABLE_DISPENSER_STAGE);
        break;
    case RANCH_OBJ_STABLE:
        if (GameState::instance()->stat_get(STAT_BARN_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_BARN_SIZE);
        break;
    case RANCH_OBJ_STASILO:
        if (GameState::instance()->stat_get(STAT_BARN_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_BARN_DISPENSER_STAGE);
        break;
    case RANCH_OBJ_HEN:
        if (GameState::instance()->stat_get(STAT_COOP_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_COOP_SIZE);
        break;
    case RANCH_OBJ_HENSILO:
        if (GameState::instance()->stat_get(STAT_COOP_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_COOP_DISPENSER_STAGE);
        break;
    case RANCH_OBJ_MAKER:
        if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_MAKER_SHED_ENLARGED);
        break;
    case RANCH_OBJ_MATERIA:
        variant = GameState::instance()->stat_get(STAT_SUPPLY_SHED_ENLARGED);
        break;
    case RANCH_OBJ_GREEN:
        if (GameState::instance()->stat_get(STAT_GREENHOUSE_BUILT) == 0) {
            return -1;
        }
        variant = GameState::instance()->stat_get(STAT_GREENHOUSE_ENLARGED);
        break;
    case RANCH_OBJ_BIGROCK:
        if (GameState::instance()->stat_get(STAT_RICE_PADDY_FOUND) != 0) {
            return -1;
        }
        break;
    default:
        variant = 0;
        break;
    }
    return variant;
}

/* The ranch's signs: Map3d::objects_load places one copy of the sign model at each of the map's
 * locators and leaves out those this answers -1 for. A sign stands from the day that what it
 * tells about does; those of the pet food dispenser and the supply shed and the last four of
 * RanchSign always stand. */
int map_sign_variant_ranch_area(int sign)
{
    switch (sign) {
    case RANCH_SIGN_BARN:
    case RANCH_SIGN_FODDER_DISPENSER:
        if (GameState::instance()->stat_get(STAT_BARN_BUILT) == 0) {
            return -1;
        }
        break;
    case RANCH_SIGN_COOP:
    case RANCH_SIGN_BIRD_FEED_DISPENSER:
        if (GameState::instance()->stat_get(STAT_COOP_BUILT) == 0) {
            return -1;
        }
        break;
    case RANCH_SIGN_MAKER_SHED:
        if (GameState::instance()->stat_get(STAT_MAKER_SHED_BUILT) == 0) {
            return -1;
        }
        break;
    case RANCH_SIGN_GREENHOUSE:
        if (GameState::instance()->stat_get(STAT_GREENHOUSE_BUILT) == 0) {
            return -1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

int map_object_variant_west_town_area(int object)
{
    int variant = 0;

    switch (object) {
    case WEST_TOWN_OBJ_SIGN:
    case WEST_TOWN_OBJ_TR00:
    case WEST_TOWN_OBJ_TR01:
        break;
    case WEST_TOWN_OBJ_INNA:
        variant = GameState::instance()->stat_get(STAT_INN_STAGE) - 1;
        break;
    case WEST_TOWN_OBJ_BROKER:
        variant = GameState::instance()->stat_get(STAT_TARO_HOUSE_STAGE);
        break;
    case WEST_TOWN_OBJ_ANIMAL:
        variant = GameState::instance()->stat_get(STAT_MIRABELLE_SHOP_STAGE);
        break;
    case WEST_TOWN_OBJ_CARPENTER:
        variant = GameState::instance()->stat_get(STAT_GANNON_SHOP_STAGE);
        break;
    case WEST_TOWN_OBJ_PEDDLER:
        variant = GameState::instance()->stat_get(STAT_CHEN_STORE_STAGE);
        break;
    case WEST_TOWN_OBJ_WELL:
    case WEST_TOWN_OBJ_DUSTBIN:
        break;
    case WEST_TOWN_OBJ_BIGROCK:
        if (GameState::instance()->inhabitant_state_get(NPC_GANNON) != INHABITANT_NOT_COME) {
            return -1;
        }
        break;
    case WEST_TOWN_OBJ_SHIPMENT:
        break;
    case WEST_TOWN_OBJ_BRIDGEB:
        variant = GameState::instance()->stat_get(STAT_BRIDGE_B_STAGE) - 1;
        if (variant == -1) {
            variant = 0;
        }
        break;
    case WEST_TOWN_OBJ_TIMBER:
        if (GameState::instance()->inhabitant_state_get(NPC_GANNON) < INHABITANT_PRESENT) {
            variant = -1;
        }
        break;
    default:
        break;
    }
    return variant;
}

int map_object_variant_east_town_area(int object)
{
    int variant = 0;

    switch (object) {
    case EAST_TOWN_OBJ_SIGN:
    case EAST_TOWN_OBJ_DUSTBIN:
    case EAST_TOWN_OBJ_TR00:
    case EAST_TOWN_OBJ_TR01:
        break;
    case EAST_TOWN_OBJ_RES:
        variant = GameState::instance()->stat_get(STAT_DINER_STAGE);
        break;
    case EAST_TOWN_OBJ_CAFE:
        variant = GameState::instance()->stat_get(STAT_CAFE_STAGE);
        break;
    case EAST_TOWN_OBJ_RICH:
        variant = GameState::instance()->stat_get(STAT_MANSION_STAGE) - 1;
        break;
    case EAST_TOWN_OBJ_IDOL:
        variant = GameState::instance()->stat_get(STAT_LANNA_HOUSE_BUILT) - 1;
        break;
    case EAST_TOWN_OBJ_GOURMET:
        variant = GameState::instance()->stat_get(STAT_PIERRE_HOUSE_BUILT) - 1;
        break;
    case EAST_TOWN_OBJ_INNB:
        variant = GameState::instance()->stat_get(STAT_HOTEL_STAGE) - 1;
        break;
    case EAST_TOWN_OBJ_WELL:
        break;
    case EAST_TOWN_OBJ_BRIDGEA:
        variant = GameState::instance()->stat_get(STAT_BRIDGE_A_STAGE) - 1;
        if (variant == -1) {
            variant = 0;
        }
        break;
    case EAST_TOWN_OBJ_BRIDGEC:
        variant = GameState::instance()->stat_get(STAT_BRIDGE_C_STAGE) - 1;
        if (variant == -1) {
            variant = 0;
        }
        break;
    default:
        break;
    }
    return variant;
}

int map_object_variant_forest_area(int object)
{
    int variant = 0;

    if (object == FOREST_OBJ_CHURCH) {
        variant = GameState::instance()->stat_get(STAT_CHURCH_STAGE);
    }
    return variant;
}

int map_object_variant_beach_area(int object)
{
    int variant = 0;

    switch (object) {
    case BEACH_OBJ_TUMBLE:
        variant = GameState::instance()->stat_get(STAT_DENNY_HOUSE_BUILT);
        break;
    case BEACH_OBJ_SHIP:
        if (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
            if (GameState::instance()->inhabitant_state_get(NPC_CHELSEA) < INHABITANT_PRESENT) {
                variant = -1;
            }
        } else {
            if (GameState::instance()->inhabitant_state_get(NPC_MARK) < INHABITANT_PRESENT) {
                variant = -1;
            }
        }
        break;
    }
    return variant;
}

/* The rice bales (MEADOW_OBJ_TAWA): the second pile past this much rice shipped, the third past the
 * next. */
#define TAWA_PILE_MEDIUM_RICE 1000
#define TAWA_PILE_LARGE_RICE 2000
/* The Snow Festival's snow (MEADOW_OBJ_SNOW): the second model from this many inhabitants helping,
 * the third from the next (13 can help: Mark or Chelsea is the player). */
#define SNOW_HELPERS_MEDIUM 6
#define SNOW_HELPERS_LARGE 11
/* The bales' and the snow's models: the small pile, the medium one, the large one. */
enum MeadowPileVariant { MEADOW_PILE_SMALL, MEADOW_PILE_MEDIUM, MEADOW_PILE_LARGE };

int map_object_variant_meadow_area(int object)
{
    int variant = 0;

    switch (object) {
    case MEADOW_OBJ_TAWA:
        if (GameState::instance()->shipping_count_get(ITEM_RICE) > TAWA_PILE_MEDIUM_RICE) {
            if (GameState::instance()->shipping_count_get(ITEM_RICE) <= TAWA_PILE_LARGE_RICE) {
                variant = MEADOW_PILE_MEDIUM;
            } else {
                variant = MEADOW_PILE_LARGE;
            }
        }
        break;
    case MEADOW_OBJ_SNOW: {
        int helpers = 0;

        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_ELLIOT) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_NATALIE) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_FELICIA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_CHARLIE) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_JULIA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_VAUGHN) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_ELIZA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_DENNY) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_LANNA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_PIERRE) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_SABRINA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_MARK) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_CHELSEA) == 1) {
            helpers++;
        }
        if (GameState::instance()->stat_get(STAT_SNOW_FESTIVAL_HELPER_CHILD) == 1) {
            helpers++;
        }

        if (helpers < SNOW_HELPERS_MEDIUM) {
            variant = MEADOW_PILE_SMALL;
        } else if (helpers < SNOW_HELPERS_LARGE) {
            variant = MEADOW_PILE_MEDIUM;
        } else {
            variant = MEADOW_PILE_LARGE;
        }
        break;
    }
    }
    return variant;
}

/* Which model a piece of storage shows: none before it is bought, then a larger one for each
 * finished upgrade. The four are its stats: owned, then the upgrades in order. */
static inline int storage_variant(GameStatId owned, GameStatId medium, GameStatId large,
                                  GameStatId largest)
{
    int variant = GameState::instance()->stat_get(owned) - 1;

    if (variant != -1) {
        if (GameState::instance()->stat_get(medium) == BUILD_DONE)
            variant++;
        if (GameState::instance()->stat_get(large) == BUILD_DONE)
            variant++;
        if (GameState::instance()->stat_get(largest) == BUILD_DONE)
            variant++;
    }
    return variant;
}

int map_object_variant_my01_room(int object)
{
    int variant = 0;

    switch (object) {
    case MY01_OBJ_TBOX:
        variant = storage_variant(STAT_TOOL_BOX_OWNED, STAT_TOOL_BOX_UPGRADE_1,
                                  STAT_TOOL_BOX_UPGRADE_2, STAT_TOOL_BOX_UPGRADE_3);
        break;
    case MY01_OBJ_OBOX:
        variant = storage_variant(STAT_BEAUTY_BOX_OWNED, STAT_BEAUTY_BOX_UPGRADE_1,
                                  STAT_BEAUTY_BOX_UPGRADE_2, STAT_BEAUTY_BOX_UPGRADE_3);
        break;
    }
    return variant;
}

int map_object_variant_my02_room(int object)
{
    int variant = 0;

    switch (object) {
    case MY02_OBJ_KITM:
        variant = GameState::instance()->stat_get(STAT_KITCHEN_OWNED) - 1;
        break;
    case MY02_OBJ_TBOX:
        variant = storage_variant(STAT_TOOL_BOX_OWNED, STAT_TOOL_BOX_UPGRADE_1,
                                  STAT_TOOL_BOX_UPGRADE_2, STAT_TOOL_BOX_UPGRADE_3);
        break;
    case MY02_OBJ_OBOX:
        variant = storage_variant(STAT_BEAUTY_BOX_OWNED, STAT_BEAUTY_BOX_UPGRADE_1,
                                  STAT_BEAUTY_BOX_UPGRADE_2, STAT_BEAUTY_BOX_UPGRADE_3);
        break;
    case MY02_OBJ_ICEBOX:
        variant = storage_variant(STAT_REFRIGERATOR_OWNED, STAT_REFRIGERATOR_UPGRADE_1,
                                  STAT_REFRIGERATOR_UPGRADE_2, STAT_REFRIGERATOR_UPGRADE_3);
        break;
    case MY02_OBJ_SHELF:
        variant = storage_variant(STAT_CABINET_OWNED, STAT_CABINET_UPGRADE_1,
                                  STAT_CABINET_UPGRADE_2, STAT_CABINET_UPGRADE_3);
        break;
    }
    return variant;
}

int map_object_variant_my03_room(int object)
{
    int variant = 0;

    switch (object) {
    case MY03_OBJ_LKIT:
        variant = GameState::instance()->stat_get(STAT_KITCHEN_OWNED) - 1;
        break;
    case MY03_OBJ_WIFEBED:
        variant = GameState::instance()->stat_get(STAT_SPOUSE_BED_OWNED) - 1;
        break;
    case MY03_OBJ_TBOX:
        variant = storage_variant(STAT_TOOL_BOX_OWNED, STAT_TOOL_BOX_UPGRADE_1,
                                  STAT_TOOL_BOX_UPGRADE_2, STAT_TOOL_BOX_UPGRADE_3);
        break;
    case MY03_OBJ_OBOX:
        variant = storage_variant(STAT_BEAUTY_BOX_OWNED, STAT_BEAUTY_BOX_UPGRADE_1,
                                  STAT_BEAUTY_BOX_UPGRADE_2, STAT_BEAUTY_BOX_UPGRADE_3);
        break;
    case MY03_OBJ_ICEBOX:
        variant = storage_variant(STAT_REFRIGERATOR_OWNED, STAT_REFRIGERATOR_UPGRADE_1,
                                  STAT_REFRIGERATOR_UPGRADE_2, STAT_REFRIGERATOR_UPGRADE_3);
        break;
    case MY03_OBJ_SHELF:
        variant = storage_variant(STAT_CABINET_OWNED, STAT_CABINET_UPGRADE_1,
                                  STAT_CABINET_UPGRADE_2, STAT_CABINET_UPGRADE_3);
        break;
    case MY03_OBJ_BDOOR:
        if (GameState::instance()->stat_get(STAT_BATH_OWNED) == 0 &&
            GameState::instance()->stat_get(STAT_RESTROOM_OWNED) == 0) {
            variant = -1;
        }
        break;
    }
    return variant;
}

int map_object_variant_my04_room(int object)
{
    int variant = 0;

    switch (object) {
    case MY04_OBJ_LKIT:
        variant = GameState::instance()->stat_get(STAT_KITCHEN_OWNED) - 1;
        break;
    case MY04_OBJ_WIFEBED:
        variant = GameState::instance()->stat_get(STAT_SPOUSE_BED_OWNED) - 1;
        break;
    case MY04_OBJ_BABYBED:
        variant = GameState::instance()->stat_get(STAT_KIDS_BED_OWNED) - 1;
        break;
    case MY04_OBJ_TBOX:
        variant = storage_variant(STAT_TOOL_BOX_OWNED, STAT_TOOL_BOX_UPGRADE_1,
                                  STAT_TOOL_BOX_UPGRADE_2, STAT_TOOL_BOX_UPGRADE_3);
        break;
    case MY04_OBJ_OBOX:
        variant = storage_variant(STAT_BEAUTY_BOX_OWNED, STAT_BEAUTY_BOX_UPGRADE_1,
                                  STAT_BEAUTY_BOX_UPGRADE_2, STAT_BEAUTY_BOX_UPGRADE_3);
        break;
    case MY04_OBJ_ICEBOX:
        variant = storage_variant(STAT_REFRIGERATOR_OWNED, STAT_REFRIGERATOR_UPGRADE_1,
                                  STAT_REFRIGERATOR_UPGRADE_2, STAT_REFRIGERATOR_UPGRADE_3);
        break;
    case MY04_OBJ_SHELF:
        variant = storage_variant(STAT_CABINET_OWNED, STAT_CABINET_UPGRADE_1,
                                  STAT_CABINET_UPGRADE_2, STAT_CABINET_UPGRADE_3);
        break;
    case MY04_OBJ_BDOOR:
        if (GameState::instance()->stat_get(STAT_BATH_OWNED) == 0 &&
            GameState::instance()->stat_get(STAT_RESTROOM_OWNED) == 0) {
            variant = -1;
        }
        break;
    }
    return variant;
}

int map_object_variant_maker_shed_small_room(int object)
{
    int variant = 0;

    switch (object) {
    case MAKER_SHED_SMALL_OBJ_MAKECHEE:
    case MAKER_SHED_SMALL_OBJ_MAKEWOOL:
    case MAKER_SHED_SMALL_OBJ_MAKEMAYO:
    case MAKER_SHED_SMALL_OBJ_MAKEYOGU:
    case MAKER_SHED_SMALL_OBJ_MAKEBUTT:
    case MAKER_SHED_SMALL_OBJ_MAKESEED:
        variant = GameState::instance()->stat_get(STAT_CHEESE_MAKER_OWNED + object) - 1;
        break;
    case MAKER_SHED_SMALL_OBJ_QUALITY:
        variant = GameState::instance()->stat_get(STAT_QUALITY_IMPROVER_OWNED) - 1;
        break;
    case MAKER_SHED_SMALL_OBJ_SHIPMENT:
        variant = GameState::instance()->stat_get(STAT_MAKER_SHED_BIN) - 1;
        break;
    }
    return variant;
}

int map_object_variant_maker_shed_xl_room(int object)
{
    if (object > MAKER_SHED_XL_OBJ_SHIPMENT) {
        return 0;
    }
    return GameState::instance()->stat_get(STAT_CHEESE_MAKER_OWNED + object) - 1;
}

int map_object_variant_greenhouse_room(int object)
{
    int variant = 0;

    switch (object) {
    case GREENHOUSE_OBJ_WATERTUB:
        variant = GameState::instance()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) - 1;
        break;
    case GREENHOUSE_OBJ_SIGN:
        variant = GameState::instance()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) - 1;
        break;
    case GREENHOUSE_OBJ_SUN:
        break;
    case GREENHOUSE_OBJ_SHIPMENT:
        variant = GameState::instance()->stat_get(STAT_GREENHOUSE_BIN) - 1;
        break;
    case GREENHOUSE_OBJ_WATE:
        variant = GameState::instance()->stat_get(STAT_GREENHOUSE_WATER_SPIGOT_BUILT) - 1;
        break;
    default:
        break;
    }
    return variant;
}

/* The animation frame a map's object starts on, in fixed point: the storage pieces' materials
 * in the four sizes of the player's house (my01 to my04), the bathroom door in
 * the two larger ones, and the stages of the two
 * towns' roads. 0 for any other map. */
int map_object_first_frame(MapId map_type, int object)
{
    switch (map_type) {
    case MAP_MY01_ROOM:
        return map_object_first_frame_my01_room(object) << FX32_SHIFT;
    case MAP_MY02_ROOM:
        return map_object_first_frame_my02_room(object) << FX32_SHIFT;
    case MAP_MY03_ROOM:
        return map_object_first_frame_my03_room(object) << FX32_SHIFT;
    case MAP_MY04_ROOM:
        return map_object_first_frame_my04_room(object) << FX32_SHIFT;
    case MAP_WEST_TOWN_AREA:
        return map_object_first_frame_west_town_area(object) << FX32_SHIFT;
    case MAP_EAST_TOWN_AREA:
        return map_object_first_frame_east_town_area(object) << FX32_SHIFT;
    }
    return 0;
}

/* The bathroom door's state (MY03_OBJ_BDOOR, MY04_OBJ_BDOOR): no bath yet, a bath but no restroom,
 * or both. */
enum BathDoorState { BATH_DOOR_BOTH, BATH_DOOR_NO_BATH, BATH_DOOR_NO_RESTROOM };

static inline int bath_door_state()
{
    if (GameState::instance()->stat_get(STAT_BATH_OWNED) == 0)
        return BATH_DOOR_NO_BATH;
    if (GameState::instance()->stat_get(STAT_RESTROOM_OWNED) == 0)
        return BATH_DOOR_NO_RESTROOM;
    return BATH_DOOR_BOTH;
}

int map_object_first_frame_my01_room(int object)
{
    int frame = 0;
    switch (object) {
    case MY01_OBJ_TBOX:
        frame = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
        break;
    case MY01_OBJ_OBOX:
        frame = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
        break;
    }
    return frame;
}

int map_object_first_frame_my02_room(int object)
{
    int frame = 0;
    switch (object) {
    case MY02_OBJ_TBOX:
        frame = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
        break;
    case MY02_OBJ_OBOX:
        frame = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
        break;
    case MY02_OBJ_ICEBOX:
        frame = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
        break;
    case MY02_OBJ_SHELF:
        frame = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
        break;
    }
    return frame;
}

int map_object_first_frame_my03_room(int object)
{
    int frame = 0;
    switch (object) {
    case MY03_OBJ_TBOX:
        frame = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
        break;
    case MY03_OBJ_OBOX:
        frame = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
        break;
    case MY03_OBJ_ICEBOX:
        frame = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
        break;
    case MY03_OBJ_SHELF:
        frame = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
        break;
    case MY03_OBJ_BDOOR:
        frame = bath_door_state();
        break;
    }
    return frame;
}

int map_object_first_frame_my04_room(int object)
{
    int frame = 0;
    switch (object) {
    case MY04_OBJ_TBOX:
        frame = GameState::instance()->stat_get(STAT_TOOL_BOX_MATERIAL);
        break;
    case MY04_OBJ_OBOX:
        frame = GameState::instance()->stat_get(STAT_BEAUTY_BOX_MATERIAL);
        break;
    case MY04_OBJ_ICEBOX:
        frame = GameState::instance()->stat_get(STAT_REFRIGERATOR_MATERIAL);
        break;
    case MY04_OBJ_SHELF:
        frame = GameState::instance()->stat_get(STAT_CABINET_MATERIAL);
        break;
    case MY04_OBJ_BDOOR:
        frame = bath_door_state();
        break;
    }
    return frame;
}

int map_object_first_frame_west_town_area(int object)
{
    int frame = 0;
    switch (object) {
    case WEST_TOWN_OBJ_ROAD00:
    case WEST_TOWN_OBJ_ROAD01:
    case WEST_TOWN_OBJ_ROAD02:
        frame = GameState::instance()->stat_get(STAT_ROAD_FROM_RANCH_STAGE +
                                                (object - WEST_TOWN_OBJ_ROAD00));
        frame--;
        if (frame == -1)
            frame = 0;
        break;
    }
    return frame;
}

int map_object_first_frame_east_town_area(int object)
{
    int frame = 0;
    switch (object) {
    case EAST_TOWN_OBJ_ROAD04:
    case EAST_TOWN_OBJ_ROAD05:
    case EAST_TOWN_OBJ_ROAD06:
    case EAST_TOWN_OBJ_ROAD07:
    case EAST_TOWN_OBJ_ROAD08:
        frame = GameState::instance()->stat_get(STAT_ROAD_AT_REGIS_STAGE +
                                                (object - EAST_TOWN_OBJ_ROAD04));
        frame--;
        if (frame == -1)
            frame = 0;
        break;
    }
    return frame;
}

/* Whether an object's animation runs from the start: the fish tanks, the Hotel's fountain, and
 * the bird feed dispenser at its last stage. */
bool map_object_anim_loops(MapId map_type, int object)
{
    switch (map_type) {
    case MAP_CAFE_ROOM:
        return object == CAFE_OBJ_FISHTANK;
    case MAP_RICH02_ROOM:
        return object == RICH02_OBJ_FISHTANK;
    case MAP_HOTEL_LARGE_ROOM:
        return object == HOTEL_LARGE_OBJ_FUNSUI;
    case MAP_RANCH_AREA:
        if (object == RANCH_OBJ_HENSILO &&
            GameState::instance()->stat_get(STAT_COOP_DISPENSER_STAGE) == DISPENSER_STAGE_2)
            return true;
        break;
    }
    return false;
}

/* The Witch Princess and Pierre, married to the player, still visit their old houses on a sunny,
 * clear or cloudy day. The windows are lit in the evening when the player comes to the map before
 * this hour. */
#define WITCH_PRINCESS_VISIT_END_HOUR 18
#define PIERRE_VISIT_END_HOUR 22

static inline bool is_visit_weather()
{
    return weather_get(0) == WEATHER_SUNNY || weather_get(0) == WEATHER_CLEAR ||
           weather_get(0) == WEATHER_CLOUDY;
}

/* Whether an object lights its windows and lamps in the evening. Only the church and the homes of
 * the Witch Princess, Regis, Lanna, Pierre and Denny ask whether anyone is in: whether the person
 * is on the island and has not moved out, or is there on a visit. All others always do. */
bool map_object_lights_at_night(MapId map_type, int object)
{
    switch (map_type) {
    case MAP_FOREST_AREA:
        switch (object) {
        case FOREST_OBJ_CHURCH:
            if (GameState::instance()->inhabitant_state_get(NPC_NATHAN) == INHABITANT_AWAY ||
                GameState::instance()->inhabitant_state_get(NPC_ALISA) == INHABITANT_AWAY)
                return false;
            break;
        case FOREST_OBJ_WITCH:
            if (GameState::instance()->marriage_state(NPC_WITCH_PRINCESS) != COUPLE_WITH_PLAYER)
                break;
            if (festival_gathering_active())
                return false;
            if (is_visit_weather())
                return game_clock_get()->hour < WITCH_PRINCESS_VISIT_END_HOUR;
            return false;
        }
        break;
    case MAP_EAST_TOWN_AREA:
        switch (object) {
        case EAST_TOWN_OBJ_RICH:
            if (GameState::instance()->inhabitant_state_get(NPC_REGIS) == INHABITANT_AWAY)
                return false;
            break;
        case EAST_TOWN_OBJ_IDOL:
            if (GameState::instance()->inhabitant_state_get(NPC_LANNA) == INHABITANT_AWAY ||
                GameState::instance()->marriage_state(NPC_LANNA) == COUPLE_WITH_PLAYER)
                return false;
            break;
        case EAST_TOWN_OBJ_GOURMET:
            if (GameState::instance()->inhabitant_state_get(NPC_PIERRE) == INHABITANT_AWAY)
                return false;
            if (GameState::instance()->marriage_state(NPC_PIERRE) == COUPLE_WITH_PLAYER) {
                if (festival_gathering_active())
                    return false;
                if (is_visit_weather())
                    return game_clock_get()->hour < PIERRE_VISIT_END_HOUR;
                return false;
            }
            break;
        }
        break;
    case MAP_BEACH_AREA:
        if (object != BEACH_OBJ_TUMBLE)
            break;
        if (GameState::instance()->inhabitant_state_get(NPC_DENNY) == INHABITANT_AWAY ||
            GameState::instance()->marriage_state(NPC_DENNY) == COUPLE_WITH_PLAYER ||
            GameState::instance()->marriage_state(NPC_DENNY) == COUPLE_WITH_RIVAL)
            return false;
        break;
    }
    return true;
}
