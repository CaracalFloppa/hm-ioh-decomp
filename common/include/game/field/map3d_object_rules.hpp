/* Which of a map's objects, signs and doors stand and how they look, by the game's state. */
#ifndef IOH_MAP3D_OBJECT_RULES_HPP
#define IOH_MAP3D_OBJECT_RULES_HPP

#include "common/map_ids.hpp"

/* The model an object shows, -1 for none. */
int map_object_variant_get(MapId map_type, int object);
int map_object_variant_ranch_area(int object);
int map_object_variant_forest_area(int object);
int map_object_variant_west_town_area(int object);
int map_object_variant_east_town_area(int object);
int map_object_variant_beach_area(int object);
int map_object_variant_meadow_area(int object);
int map_object_variant_my01_room(int object);
int map_object_variant_my02_room(int object);
int map_object_variant_my03_room(int object);
int map_object_variant_my04_room(int object);
int map_object_variant_maker_shed_small_room(int object);
int map_object_variant_maker_shed_xl_room(int object);
int map_object_variant_greenhouse_room(int object);

/* The animation frame an object starts on. */
int map_object_first_frame(MapId map_type, int object);
int map_object_first_frame_my01_room(int object);
int map_object_first_frame_my02_room(int object);
int map_object_first_frame_my03_room(int object);
int map_object_first_frame_my04_room(int object);
int map_object_first_frame_west_town_area(int object);
int map_object_first_frame_east_town_area(int object);

bool map_object_anim_loops(MapId map_type, int object);
bool map_object_lights_at_night(MapId map_type, int object);

/* The ranch's signs, in the order of the map's locators (rom/maps/Pasture_area.lot), and the
 * event each runs. */
enum RanchSign {
    RANCH_SIGN_BARN,                /* EVENT_ANIMAL_BARN_INFO */
    RANCH_SIGN_FODDER_DISPENSER,    /* EVENT_FODDER_DISPENSER_INFO */
    RANCH_SIGN_COOP,                /* EVENT_CHICKEN_COOP_INFO */
    RANCH_SIGN_BIRD_FEED_DISPENSER, /* EVENT_BIRD_FEED_DISPENSER_INFO */
    RANCH_SIGN_PET_FOOD_DISPENSER,  /* EVENT_PET_FOOD_DISPENSER_INFO */
    RANCH_SIGN_MAKER_SHED,          /* EVENT_MAKER_SHED_INFO */
    RANCH_SIGN_SUPPLY_SHED,         /* EVENT_SUPPLY_SHED_INFO */
    RANCH_SIGN_GREENHOUSE,          /* EVENT_GREENHOUSE_INFO */
    RANCH_SIGN_HARVEST_SPRITE_HUT,  /* EVENT_HARVEST_SPRITE_HUT_INFO */
    RANCH_SIGN_MUSHROOM_LOGS,       /* EVENT_MUSHROOM_LOGS_INFO */
    RANCH_SIGN_WATER,               /* EVENT_WATER_INFO */
    RANCH_SIGN_STABLE               /* EVENT_STABLE_INFO */
};

int map_sign_variant_ranch_area(int sign);

#endif
