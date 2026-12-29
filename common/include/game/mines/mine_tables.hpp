/* The mine's rolls, its sprites, and what its rocks yield. */
#ifndef IOH_MINE_TABLES_HPP
#define IOH_MINE_TABLES_HPP

#include "game/field/crop_data.hpp"

/* What a mine cell hides (GroundCell::buried_find). */
enum MineFind {
    MINE_FIND_STAIRS = 0,
    MINE_FIND_HOLE = 1, /* a pitfall, down several floors */
    MINE_FIND_COIN = 2,
    MINE_FIND_BRONZE_COIN = 3,
    MINE_FIND_SILVER_COIN = 4,
    MINE_FIND_GOLD_COIN = 5,
    MINE_FIND_BLACK_GRASS = 6,
    MINE_FIND_LITHOGRAPH = 7,
    MINE_FIND_BURY_COUNT = 8, /* those above are rolled for (mine_bury_roll) */
    MINE_FIND_LADDER = 8,     /* the ladder up, where the player arrives */
    MINE_FIND_NONE = 0x7F,
};

/* What a mine rock holds, in the order of the crop types from CROP_MINE_JUNK_ORE. */
enum MineMineral {
    MINE_MINERAL_JUNK_ORE = 0,
    MINE_MINERAL_COPPER = 1,
    MINE_MINERAL_SILVER = 2,
    MINE_MINERAL_GOLD = 3,
    MINE_MINERAL_MYSTRILE = 4,
    MINE_MINERAL_ADAMANTITE = 5,
    MINE_MINERAL_ORICHALC = 6,
    MINE_MINERAL_MYTHIC_STONE = 7,
    MINE_MINERAL_PINK_DIAMOND = 8,
    MINE_MINERAL_ALEXANDRITE = 9,
    MINE_MINERAL_MOON_STONE = 10,
    MINE_MINERAL_SAND_ROSE = 11,
    MINE_MINERAL_DIAMOND = 12,
    MINE_MINERAL_EMERALD = 13,
    MINE_MINERAL_RUBY = 14,
    MINE_MINERAL_TOPAZ = 15,
    MINE_MINERAL_PERIDOT = 16,
    MINE_MINERAL_FLUORITE = 17,
    MINE_MINERAL_AGATE = 18,
    MINE_MINERAL_AMETHYST = 19,
    MINE_MINERAL_COUNT = 20,
};

/* The floor ranges of the buried things' rolls, and of the rocks'. */
#define MINE_BURY_RANGE_COUNT 23
#define MINE_BREAK_RANGE_COUNT 28
#define MINE_FLOOR_MAX 255 /* the lowest floor, and the last range */

struct CellSprite;

/* `mineral` is a MineMineral, `find` a MineFind, `type` a CropType. */
int mine_break_roll(int mineral, int floor);
int mine_bury_roll(int find, int floor);
int mine_buried_find(int buried, int find);
int mine_find_count_roll(int item_id);
int mine_find_to_item(int find);
CropType mine_mineral_to_rock_type(int mineral);
CellSprite *mine_ore_dig_sprite_load(void);
CellSprite *mine_ore_hole_sprite_load(void);
CellSprite *mine_ore_ladder_sprite_load(void);
CellSprite *mine_ore_step_sprite_load(void);
int mine_rock_roll(int floor);
void mine_table_free(void);
void mine_table_load(void);
int mine_rock_type_to_mineral(int type);
int mine_rock_type_to_item(int type);

#endif
