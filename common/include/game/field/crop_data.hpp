/* The crop types, what each is, and the rules of cropData.bin. */
#ifndef IOH_CROP_DATA_HPP
#define IOH_CROP_DATA_HPP

#include "common/fx.hpp"

#include "system/sprite/sprite_types.hpp"

/* What stands on a cell (GroundCell::type), by the game's English names. The developers' names
 * are in crop_type_names, and here where they differ. */
enum CropType {
    CROP_NONE = -1, /* an empty cell, or none */
    /* Spring's vegetables */
    CROP_TURNIP = 0,
    CROP_POTATO = 1,
    CROP_CUCUMBER = 2,
    CROP_STRAWBERRY = 3,
    CROP_CABBAGE = 4,
    /* Summer's */
    CROP_TOMATO = 5,
    CROP_CORN = 6,
    CROP_ONION = 7,
    CROP_PUMPKIN = 8,
    CROP_PINEAPPLE = 9,
    /* Fall's */
    CROP_EGGPLANT = 10,
    CROP_CARROT = 11,
    CROP_YAM = 12, /* SWEET_POTATO */
    CROP_SPINACH = 13,
    CROP_BELL_PEPPER = 14, /* GREEN_PEPPER */
    /* the fruit trees */
    CROP_PEACH = 15,
    CROP_BANANA = 16,
    CROP_ORANGE = 17,
    CROP_APPLE = 18,
    CROP_GRAPE = 19,
    /* the mushrooms, on their logs */
    CROP_SHIITAKE = 20,  /* MUSHROOM */
    CROP_TOADSTOOL = 21, /* H_MUSHROOM */
    CROP_MATSUTAKE = 22,
    /* grass and the grains */
    CROP_GRASS = 23,
    CROP_RICE = 24,
    CROP_WHEAT = 25,
    CROP_SOYBEAN = 26,
    CROP_BUCKWHEAT = 27,
    /* what lies on a field and the tools break */
    CROP_WEEDS1 = 28,
    CROP_WEEDS2 = 29,
    CROP_STONE = 30,
    CROP_BRANCH = 31,
    CROP_LUMBER = 32,         /* TIMBER_MATERIAL */
    CROP_MATERIAL_STONE = 33, /* STONE_MATERIAL */
    CROP_GOLD_LUMBER = 34,    /* GOLDMATERIAL */
    CROP_STUMP = 35,
    CROP_BIG_STONE = 36,
    CROP_ROCK = 37,
    CROP_BIG_ROCK = 38,
    CROP_BROKEN_MATERIAL = 39,
    /* the same in the snow, from CROP_STONE on */
    CROP_SNOW_STONE = 40,
    CROP_SNOW_BRANCH = 41,
    CROP_SNOW_LUMBER = 42,         /* SNOW_TIMBER_MATERIAL */
    CROP_SNOW_MATERIAL_STONE = 43, /* SNOW_STONE_MATERIAL */
    CROP_SNOW_GOLD_LUMBER = 44,    /* SNOW_GOLDMATERIAL */
    CROP_SNOW_STUMP = 45,
    CROP_SNOW_BIG_STONE = 46,
    CROP_SNOW_ROCK = 47,
    CROP_SNOW_BIG_ROCK = 48,
    CROP_SNOW_BROKEN_MATERIAL = 49,
    CROP_TYPE_NAMED_COUNT = 50,
    /* the trees' fruit on the ground */
    CROP_PEACH_FRUIT = 50,
    CROP_BANANA_FRUIT = 51,
    CROP_ORANGE_FRUIT = 52,
    CROP_APPLE_FRUIT = 53,
    CROP_GRAPE_FRUIT = 54,
    /* a mine's rocks: the plain one, then one for each ore and gem */
    CROP_MINE_ROCK = 55,
    CROP_MINE_JUNK_ORE = 56,
    CROP_MINE_COPPER = 57,
    CROP_MINE_SILVER = 58,
    CROP_MINE_GOLD = 59,
    CROP_MINE_MYSTRILE = 60,
    CROP_MINE_ADAMANTITE = 61,
    CROP_MINE_ORICHALC = 62,
    CROP_MINE_MYTHIC_STONE = 63,
    CROP_MINE_PINK_DIAMOND = 64,
    CROP_MINE_ALEXANDRITE = 65,
    CROP_MINE_MOON_STONE = 66,
    CROP_MINE_SAND_ROSE = 67,
    CROP_MINE_DIAMOND = 68,
    CROP_MINE_EMERALD = 69,
    CROP_MINE_RUBY = 70,
    CROP_MINE_TOPAZ = 71,
    CROP_MINE_PERIDOT = 72,
    CROP_MINE_FLUORITE = 73,
    CROP_MINE_AGATE = 74,
    CROP_MINE_AMETHYST = 75,
    CROP_MINE_ROCK_FIRST = CROP_MINE_ROCK,
    CROP_MINE_ROCK_LAST = CROP_MINE_AMETHYST,
};

#define CROPS_PER_SEASON 5 /* a season's vegetables */
/* The kinds of breakable object, plain ones only. */
#define BREAK_OBJECT_TYPE_COUNT (CROP_BROKEN_MATERIAL - CROP_STONE + 1)
#define CROP_BLOCK_MARKER 0x99 /* opens each crop's block in cropData.bin */

/* A stage's days that name a season instead: the stage waits for it. */
#define CROP_STAGE_DAYS_SPRING 0xFF
#define CROP_STAGE_DAYS_SUMMER 0xFE
#define CROP_STAGE_DAYS_FALL 0xFD

void crop_data_load(void);
void crop_data_release(void);
void crop_season_set(int season);
void crop_season_gfx_load(void);
void crop_season_gfx_release(void);
void ground_object_others_gfx_load(void);
void ground_object_others_gfx_release(void);
void ground_object_tree_gfx_load(void);
void ground_object_tree_gfx_release(void);
void ground_object_mushroom_gfx_load(void);
void ground_object_mushroom_gfx_release(void);
void ground_object_break_gfx_load(void);
void ground_object_break_gfx_release(void);
CellSprite *tree_growth_sprite_create(int stage, VecFx32 *pos);
CellSprite *seed_sprite_create(VecFx32 *pos);
CellSprite *rice_seed_sprite_create(VecFx32 *pos);
/* A `type` here is a CropType, a number because the ground keeps it in a signed byte. */
CellSprite *ground_object_sprite_create(int type, int stage, VecFx32 *pos, bool second_sprite);
CellSprite *dead_crop_sprite_create(VecFx32 *pos);
CellSprite *dead_rice_sprite_create(VecFx32 *pos);
CellSprite *grass_sprite_create(VecFx32 *pos);
int crop_max_stage(int type);
int crop_stage_sprites_lookup(int type, int stage);
bool crop_stage_two_sprite_check(int type, int stage);
bool crop_type_can_plant_now(int type);
bool crop_stage_can_grow(int type, int stage, int days, int sun, int water);
int crop_stage_quality_gain(int type, int stage, int sun, int water);
bool crop_stage_max_check(int type, int stage);
bool crop_type_regrows(int type);
int crop_type_regrow_stage(int type);
bool crop_stage_withers(int type, int stage, int days, int sun, int water);
void ground_object_sprite_offset(int type, s8 stage, short *x, short *y, u8 sprite);
int crop_stage_days(int type, int stage);
bool crop_type_is_spring(int type);
bool crop_type_is_summer(int type);
bool crop_type_is_fall(int type);
bool crop_type_is_fruit_tree(int type);
bool crop_type_is_mushroom(int type);
bool crop_type_is_grass_or_grain(int type);
bool crop_type_is_fruit(int type);
bool crop_type_is_break_object(int type);
bool crop_type_is_pickup_item(int type);
bool crop_type_is_2x2(int type);
bool crop_type_is_mine_rock(int type);
CropType crop_tree_type_to_fruit(int type);
CropType crop_fruit_to_tree_type(int type);
bool crop_tree_fruit_ready(int type, int days, int sun, int water);
int crop_tree_fruit_count(int type);
int break_object_hp(int type);
int break_object_hardness(int type);
void break_object_yield(int type, short *item, unsigned short *count);
bool crop_type_hammer_target(int type);
bool crop_type_cut_to_nothing(int type);
bool crop_type_axe_target(int type);
int crop_type_cut_or_break_effect(int type, int tree_stage);
bool crop_block_select(int type);

#endif
