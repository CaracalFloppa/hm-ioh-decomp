/* field_scene_commands.hpp: the values the script commands take and return. The commands themselves
 * are FieldScene members (game/field/Game.hpp). */
#ifndef IOH_FIELD_SCENE_COMMANDS_HPP
#define IOH_FIELD_SCENE_COMMANDS_HPP

#include "common/facing.hpp"
#include "common/fx.hpp"
#include "common/types.h"

#include "game/calendar/weather.hpp"

/* SCRIPT_CMD_FISH_PICK_BY_SIZE's size class: the fish's item at its middle size. */
enum ScriptFishSize {
    SCRIPT_FISH_SIZE_KING = -1, /* a king fish (ITEM_CARP .. ITEM_COELACANTH), no S / M / L fish */
    SCRIPT_FISH_SIZE_S,
    SCRIPT_FISH_SIZE_M,
    SCRIPT_FISH_SIZE_L,
};

/* SCRIPT_CMD_ITEM_GET_DISH_CATEGORY's result: the dish's run of items (the Cooking Festival's
 * courses: salad, soup / drink, appetizer, main course, dessert; then the staples). */
enum ScriptDishCategory {
    SCRIPT_DISH_NONE = -1,
    SCRIPT_DISH_SALAD,     /* ITEM_SALAD .. ITEM_SPAGHETTI_SALAD */
    SCRIPT_DISH_SOUP,      /* ITEM_GAZPACHO .. ITEM_HOT_CHOCOLATE */
    SCRIPT_DISH_APPETIZER, /* ITEM_STEAMED_TURNIP .. ITEM_RED_FLOWER_MIX_NATTO */
    SCRIPT_DISH_MAIN,      /* ITEM_OMELET .. ITEM_FRIED_RICE_NOODLE */
    SCRIPT_DISH_DESSERT,   /* ITEM_YAM_PUDDING .. ITEM_CHOCOLATE_FONDUE */
    /* ITEM_COOKED_RICE .. ITEM_HUNGERIZER_XL, the bread, mayonnaise, yogurt and butter */
    SCRIPT_DISH_STAPLE,
};

/* SCRIPT_CMD_STACK_GET_WONDERFUL's operand: a Wonderful color, in the script's order. */
enum ScriptWonderful {
    SCRIPT_WONDERFUL_RED,
    SCRIPT_WONDERFUL_BLUE,
    SCRIPT_WONDERFUL_YELLOW,
    SCRIPT_WONDERFUL_ORANGE,
    SCRIPT_WONDERFUL_INDIGO,
    SCRIPT_WONDERFUL_GREEN,
    SCRIPT_WONDERFUL_PURPLE,
};

/* SCRIPT_CMD_PLAYER_GET_GENDER's result. The numbers are NPC_MARK's and NPC_CHELSEA's, the player's
 * two models, and scripts pass it on as an NpcId. */
enum ScriptGender {
    SCRIPT_GENDER_BOY = 1,
    SCRIPT_GENDER_GIRL = 2,
};

/* The script's animal groups (SCRIPT_CMD_ANIMAL_GROUP_*'s `group`). */
enum ScriptAnimalGroup {
    SCRIPT_ANIMAL_GROUP_ILLNESS_DEATH,
    SCRIPT_ANIMAL_GROUP_OLD_AGE,
    SCRIPT_ANIMAL_GROUP_BIRTH,
    SCRIPT_ANIMAL_GROUP_COUNT,
};

/* SCRIPT_CMD_MAP_OBJECT_ANIM_PLAY / _STOP's building: the map object animations by their node
 * names. */
enum ScriptMapObjectAnim {
    MAP_OBJECT_ANIM_MAKECHEE,
    MAP_OBJECT_ANIM_MAKEWOOL,
    MAP_OBJECT_ANIM_MAKEMAYO,
    MAP_OBJECT_ANIM_MAKEYOGU,
    MAP_OBJECT_ANIM_MAKEBUTT,
    /* a material animation (MAP3D_SLOT_WNA); the others are joint animations */
    MAP_OBJECT_ANIM_NORIROCK,
    MAP_OBJECT_ANIM_MAKESEED,
    MAP_OBJECT_ANIM_THRESHING,
    MAP_OBJECT_ANIM_FLOURMILL,
    MAP_OBJECT_ANIM_QUALITY,
    MAP_OBJECT_ANIM_BDOOR,
    MAP_OBJECT_ANIM_DUSTBOX,
    MAP_OBJECT_ANIM_DUSTBIN,
    MAP_OBJECT_ANIM_SHIPMENT,
    MAP_OBJECT_ANIM_TBOX, /* the four tbox_01 .. 04 */
    MAP_OBJECT_ANIM_OBOX,
    MAP_OBJECT_ANIM_ICEBOX,
    MAP_OBJECT_ANIM_COUNT,
};

/* SCRIPT_CMD_ACTOR_WALK_X / _Z's speed: an animal actor covers 0.15 of a unit a step, or 0.5; the
 * commands walk at 0.1 for any other number, which no script passes. */
enum ScriptActorSpeed {
    SCRIPT_ACTOR_SPEED_NORMAL = 0,
    SCRIPT_ACTOR_SPEED_FAST = 1,
};

/* The file's constant tables, defined after the functions that read them. */
extern const VecFx32
    fish_float_reach; /* how far ahead the float lands, as a vector; nothing reads it */
extern const char no_fish_text[4]; /* FISH_PICK_BY_SIZE's empty name: no fish fits */
extern const s8 player_facing_by_script_facing[FACING_COUNT];
extern const s8 fish_catch_weather_bias[WEATHER_COUNT];

#endif /* IOH_FIELD_SCENE_COMMANDS_HPP */
