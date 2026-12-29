/* The mine's rolls: how many rocks, ores and buried things a floor gets; its sprites; and what
 * its rocks yield. */
#include "game/mines/mine_tables.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"

#include "game/field/crop_data.hpp"
#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/mines/mine.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/File.hpp"
#include "system/math/random.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// DATA
// --------------------

/* The floors that share a roll for what is buried: every 25th floor stands alone. */
static const MineFloorRange mine_bury_range_table[MINE_BURY_RANGE_COUNT] = {
    {0, 0},     {1, 24},    {25, 25},   {26, 49},   {50, 50},   {51, 74},   {75, 75},   {76, 99},
    {100, 100}, {101, 124}, {125, 125}, {126, 149}, {150, 150}, {151, 174}, {175, 175}, {176, 199},
    {200, 200}, {201, 224}, {225, 225}, {226, 249}, {250, 250}, {251, 254}, {255, 255},
};
/* The floors that share a roll for the rocks and what is in them, finer near the top. */
static const MineFloorRange mine_break_range_table[MINE_BREAK_RANGE_COUNT] = {
    {0, 0},     {1, 3},     {4, 7},     {8, 11},    {12, 15},   {16, 20},   {21, 24},
    {25, 25},   {26, 49},   {50, 50},   {51, 74},   {75, 75},   {76, 99},   {100, 100},
    {101, 124}, {125, 125}, {126, 149}, {150, 150}, {151, 174}, {175, 175}, {176, 199},
    {200, 200}, {201, 224}, {225, 225}, {226, 249}, {250, 250}, {251, 254}, {255, 255},
};

static MineRollTables mine_roll_tables;

// --------------------
// FUNCTIONS
// --------------------

inline int MineRoll::roll() const
{
    if (spread == 0)
        return base;
    return base + rand_up_to(spread);
}

void mine_table_load(void)
{
    File bury_file;
    mine_roll_tables.bury = (const MineRoll *)bury_file.load_all("rom/mine/mine_bury.bin");
    File break_file;
    mine_roll_tables.break_rolls = (const MineRoll *)break_file.load_all("rom/mine/mine_break.bin");
    File rock_file;
    mine_roll_tables.rock = (const MineRoll *)rock_file.load_all("rom/mine/mine_rock.bin");
}

void mine_table_free(void)
{
    delete[] mine_roll_tables.bury;
    delete[] mine_roll_tables.break_rolls;
    delete[] mine_roll_tables.rock;
}

/* The pitfall's sprite. */
CellSprite *mine_ore_hole_sprite_load(void)
{
    VecFx32 pos = {0, 0, 0};
    return sprite_create_world_files("rom/pics/GROUND_OBJECT/ORE_HOLE.NCBR",
                                     "rom/pics/GROUND_OBJECT/ORE_HOLE.NCLR", pos, 0);
}

CellSprite *mine_ore_ladder_sprite_load(void)
{
    VecFx32 pos = {0, 0, 0};
    return sprite_create_world_files("rom/pics/GROUND_OBJECT/ORE_LADDER.NCBR",
                                     "rom/pics/GROUND_OBJECT/ORE_LADDER.NCLR", pos, 0);
}

/* The stairs' sprite. */
CellSprite *mine_ore_step_sprite_load(void)
{
    VecFx32 pos = {0, 0, 0};
    return sprite_create_world_files("rom/pics/GROUND_OBJECT/ORE_STEP.NCBR",
                                     "rom/pics/GROUND_OBJECT/ORE_STEP.NCLR", pos, 0);
}

CellSprite *mine_ore_dig_sprite_load(void)
{
    VecFx32 pos = {0, 0, 0};
    return sprite_create_world_files("rom/pics/GROUND_OBJECT/ORE_DIG_GROUND.NCBR",
                                     "rom/pics/GROUND_OBJECT/ORE_DIG_GROUND.NCLR", pos, 0);
}

/* The player steps on the stairs down, or into a pitfall. All three latches are set, so that
 * nothing fires again on the cell where the player arrives. */
void FieldScene::mine_descend_event(bool pitfall)
{
    player->stairs_latch = 1;
    player->ladder_latch = true;
    player->pitfall_latch = true;
    if (pitfall) {
        GameState::instance()->stat_add_clamped(STAT_MINE_FALLEN, 1);
        start_event(EVENT_MINE_PITFALL, 0, 0, 0, 0, 0, 0, 0);
    } else {
        start_event(EVENT_MINE_STAIRS, 0, 0, 0, 0, 0, 0, 0);
    }
}

void FieldScene::mine_ladder_event()
{
    start_event(EVENT_MINE_LADDER, 0, 0, 0, 0, 0, 0, 0);
}

/* How many of a MineFind a floor buries. */
int mine_bury_roll(int find, int floor)
{
    const MineFloorRange *ranges = mine_bury_range_table;
    int i;
    const MineRoll *rolls = mine_roll_tables.bury;
    /* Past the last range the roll is the one of floor 0, here and in the two rolls below; the
     * mine ends at MINE_FLOOR_MAX. */
    int entry = find * MINE_BURY_RANGE_COUNT;

    for (i = 0;; i++) {
        if (floor >= ranges[i].first && floor <= ranges[i].last) {
            entry += i;
            break;
        }
        if (ranges[i].first == MINE_FLOOR_MAX)
            break;
    }
    return rolls[entry].roll();
}

/* How many rocks a floor gets. */
int mine_rock_roll(int floor)
{
    const MineFloorRange *ranges = mine_break_range_table;
    int i;
    const MineRoll *rolls = mine_roll_tables.rock;
    int entry = 0;

    for (i = 0;; i++) {
        if (floor >= ranges[i].first && floor <= ranges[i].last) {
            entry = i;
            break;
        }
        if (ranges[i].first == MINE_FLOOR_MAX)
            break;
    }
    return rolls[entry].roll();
}

/* How many of a floor's rocks hold a MineMineral. */
int mine_break_roll(int mineral, int floor)
{
    const MineFloorRange *ranges = mine_break_range_table;
    int i;
    const MineRoll *rolls = mine_roll_tables.break_rolls;
    int entry = mineral * MINE_BREAK_RANGE_COUNT;

    for (i = 0;; i++) {
        if (floor >= ranges[i].first && floor <= ranges[i].last) {
            entry += i;
            break;
        }
        if (ranges[i].first == MINE_FLOOR_MAX)
            break;
    }
    return rolls[entry].roll();
}

/* What a cell hides, or -1. */
int mine_buried_find(int buried, int find)
{
    if (buried == 0)
        find = -1;
    return find;
}

/* The crop type of a mineral's rock. */
CropType mine_mineral_to_rock_type(int mineral)
{
    switch (mineral) {
    case MINE_MINERAL_JUNK_ORE:
        return CROP_MINE_JUNK_ORE;
    case MINE_MINERAL_COPPER:
        return CROP_MINE_COPPER;
    case MINE_MINERAL_SILVER:
        return CROP_MINE_SILVER;
    case MINE_MINERAL_GOLD:
        return CROP_MINE_GOLD;
    case MINE_MINERAL_MYSTRILE:
        return CROP_MINE_MYSTRILE;
    case MINE_MINERAL_ADAMANTITE:
        return CROP_MINE_ADAMANTITE;
    case MINE_MINERAL_ORICHALC:
        return CROP_MINE_ORICHALC;
    case MINE_MINERAL_MYTHIC_STONE:
        return CROP_MINE_MYTHIC_STONE;
    case MINE_MINERAL_PINK_DIAMOND:
        return CROP_MINE_PINK_DIAMOND;
    case MINE_MINERAL_ALEXANDRITE:
        return CROP_MINE_ALEXANDRITE;
    case MINE_MINERAL_MOON_STONE:
        return CROP_MINE_MOON_STONE;
    case MINE_MINERAL_SAND_ROSE:
        return CROP_MINE_SAND_ROSE;
    case MINE_MINERAL_DIAMOND:
        return CROP_MINE_DIAMOND;
    case MINE_MINERAL_EMERALD:
        return CROP_MINE_EMERALD;
    case MINE_MINERAL_RUBY:
        return CROP_MINE_RUBY;
    case MINE_MINERAL_TOPAZ:
        return CROP_MINE_TOPAZ;
    case MINE_MINERAL_PERIDOT:
        return CROP_MINE_PERIDOT;
    case MINE_MINERAL_FLUORITE:
        return CROP_MINE_FLUORITE;
    case MINE_MINERAL_AGATE:
        return CROP_MINE_AGATE;
    case MINE_MINERAL_AMETHYST:
        return CROP_MINE_AMETHYST;
    }
    return CROP_NONE;
}

int mine_rock_type_to_mineral(int type)
{
    switch (type) {
    case CROP_MINE_JUNK_ORE:
        return MINE_MINERAL_JUNK_ORE;
    case CROP_MINE_COPPER:
        return MINE_MINERAL_COPPER;
    case CROP_MINE_SILVER:
        return MINE_MINERAL_SILVER;
    case CROP_MINE_GOLD:
        return MINE_MINERAL_GOLD;
    case CROP_MINE_MYSTRILE:
        return MINE_MINERAL_MYSTRILE;
    case CROP_MINE_ADAMANTITE:
        return MINE_MINERAL_ADAMANTITE;
    case CROP_MINE_ORICHALC:
        return MINE_MINERAL_ORICHALC;
    case CROP_MINE_MYTHIC_STONE:
        return MINE_MINERAL_MYTHIC_STONE;
    case CROP_MINE_PINK_DIAMOND:
        return MINE_MINERAL_PINK_DIAMOND;
    case CROP_MINE_ALEXANDRITE:
        return MINE_MINERAL_ALEXANDRITE;
    case CROP_MINE_MOON_STONE:
        return MINE_MINERAL_MOON_STONE;
    case CROP_MINE_SAND_ROSE:
        return MINE_MINERAL_SAND_ROSE;
    case CROP_MINE_DIAMOND:
        return MINE_MINERAL_DIAMOND;
    case CROP_MINE_EMERALD:
        return MINE_MINERAL_EMERALD;
    case CROP_MINE_RUBY:
        return MINE_MINERAL_RUBY;
    case CROP_MINE_TOPAZ:
        return MINE_MINERAL_TOPAZ;
    case CROP_MINE_PERIDOT:
        return MINE_MINERAL_PERIDOT;
    case CROP_MINE_FLUORITE:
        return MINE_MINERAL_FLUORITE;
    case CROP_MINE_AGATE:
        return MINE_MINERAL_AGATE;
    case CROP_MINE_AMETHYST:
        return MINE_MINERAL_AMETHYST;
    }
    return -1;
}

int mine_rock_type_to_item(int type)
{
    switch (type) {
    case CROP_MINE_JUNK_ORE:
        return ITEM_JUNK_ORE;
    case CROP_MINE_COPPER:
        return ITEM_COPPER;
    case CROP_MINE_SILVER:
        return ITEM_SILVER;
    case CROP_MINE_GOLD:
        return ITEM_GOLD;
    case CROP_MINE_MYSTRILE:
        return ITEM_MYSTRILE;
    case CROP_MINE_ADAMANTITE:
        return ITEM_ADAMANTITE;
    case CROP_MINE_ORICHALC:
        return ITEM_ORICHALC;
    case CROP_MINE_MYTHIC_STONE:
        return ITEM_MYTHIC_STONE;
    case CROP_MINE_PINK_DIAMOND:
        return ITEM_PINK_DIAMOND;
    case CROP_MINE_ALEXANDRITE:
        return ITEM_ALEXANDRITE;
    case CROP_MINE_MOON_STONE:
        return ITEM_MOON_STONE;
    case CROP_MINE_SAND_ROSE:
        return ITEM_SAND_ROSE;
    case CROP_MINE_DIAMOND:
        return ITEM_DIAMOND;
    case CROP_MINE_EMERALD:
        return ITEM_EMERALD;
    case CROP_MINE_RUBY:
        return ITEM_RUBY;
    case CROP_MINE_TOPAZ:
        return ITEM_TOPAZ;
    case CROP_MINE_PERIDOT:
        return ITEM_PERIDOT;
    case CROP_MINE_FLUORITE:
        return ITEM_FLUORITE;
    case CROP_MINE_AGATE:
        return ITEM_AGATE;
    case CROP_MINE_AMETHYST:
        return ITEM_AMETHYST;
    }
    return -1;
}

/* The item a find is, or -1 for the ways out of the floor. */
int mine_find_to_item(int find)
{
    switch (find) {
    case MINE_FIND_STAIRS:
        return -1;
    case MINE_FIND_HOLE:
        return -1;
    case MINE_FIND_COIN:
        return ITEM_COIN;
    case MINE_FIND_BRONZE_COIN:
        return ITEM_BRONZE_COIN;
    case MINE_FIND_SILVER_COIN:
        return ITEM_SILVER_COIN;
    case MINE_FIND_GOLD_COIN:
        return ITEM_GOLD_COIN;
    case MINE_FIND_BLACK_GRASS:
        return ITEM_BLACK_GRASS;
    case MINE_FIND_LITHOGRAPH:
        return ITEM_LITHOGRAPH;
    case MINE_FIND_LADDER:
        return -1;
    }
    return -1;
}

/* How many are found at once: coins come in handfuls. */
int mine_find_count_roll(int item_id)
{
    switch (item_id) {
    case ITEM_COIN:
        return rand_range(1, 10);
    case ITEM_BRONZE_COIN:
        return rand_range(5, 20);
    case ITEM_SILVER_COIN:
        return rand_range(15, 30);
    case ITEM_GOLD_COIN:
        return rand_range(100, 500);
    }
    return 1;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216bd28;
