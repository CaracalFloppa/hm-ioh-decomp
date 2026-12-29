/* The crops: when each grows, withers and can be picked (cropData.bin), what a crop type is, and
 * the sprites of everything that stands on a cell. */
#include "game/field/crop_data.hpp"

#include "common/effect_ids.hpp"
#include "common/item_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/field/ground.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/heap/Memory.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// CONSTANTS
// --------------------

/* What the sickle cuts away with nothing, what the axe and what the hammer can hit: a bit per
 * type. */
#define CUT_TO_NOTHING_TYPES                                                                       \
    ((1 << (CROP_BELL_PEPPER + 1)) - 1 | 1 << CROP_WEEDS1 | 1 << CROP_WEEDS2)
#define AXE_TARGET(type) (1 << ((type) - CROP_PEACH))
#define AXE_TARGETS                                                                                \
    (AXE_TARGET(CROP_PEACH) | AXE_TARGET(CROP_BANANA) | AXE_TARGET(CROP_ORANGE) |                  \
     AXE_TARGET(CROP_APPLE) | AXE_TARGET(CROP_GRAPE) | AXE_TARGET(CROP_BRANCH) |                   \
     AXE_TARGET(CROP_LUMBER) | AXE_TARGET(CROP_STUMP) | AXE_TARGET(CROP_BROKEN_MATERIAL))
#define HAMMER_TARGET(type) (1LL << ((type) - CROP_STONE))
#define HAMMER_TARGETS                                                                             \
    (HAMMER_TARGET(CROP_STONE) | HAMMER_TARGET(CROP_MATERIAL_STONE) |                              \
     HAMMER_TARGET(CROP_GOLD_LUMBER) | HAMMER_TARGET(CROP_BIG_STONE) | HAMMER_TARGET(CROP_ROCK) |  \
     HAMMER_TARGET(CROP_BIG_ROCK) |                                                                \
     (HAMMER_TARGET(CROP_MINE_ROCK_LAST + 1) - HAMMER_TARGET(CROP_MINE_ROCK_FIRST)))

#define CROP_STAGE_SPRITES_MAX 2 /* the sprites a stage can show */
#define CROP_STAGE_ROWS_MAX                                                                        \
    9 /* no block has as many; a longer one would write past crop_stage_rows */
#define CROP_NO_MAXIMUM 0xFF /* a stage no amount of sun or water harms */

// --------------------
// TYPES
// --------------------

/* A stage of a crop: how long it lasts, and how much sun and water it needs and bears. `days`
 * can name a season instead (CROP_STAGE_DAYS_SPRING ..): the stage waits for it. */
struct CropStageRow {
    u8 days;
    u8 sun_min;
    u8 water_min;
    u8 sun_max;
    u8 water_max;
    u8 sprites;
};
IOH_CHECK_OFFSET(CropStageRow, days, 0x00);
IOH_CHECK_OFFSET(CropStageRow, sun_min, 0x01);
IOH_CHECK_OFFSET(CropStageRow, water_min, 0x02);
IOH_CHECK_OFFSET(CropStageRow, sun_max, 0x03);
IOH_CHECK_OFFSET(CropStageRow, water_max, 0x04);
IOH_CHECK_OFFSET(CropStageRow, sprites, 0x05);

/* A crop's block in cropData.bin. After its last stage comes one byte: the stage it goes back to
 * when picked, or -1. */
struct CropBlock {
    u8 marker; /* CROP_BLOCK_MARKER */
    u8 type;   /* its CropType; the blocks are in this order, and no code reads it */
    /* No code reads it: the season of a vegetable; one number for trees, mushrooms, grass and
     * wheat, one for the other grains. */
    u8 category;
    s8 stage_count;
    CropStageRow stages[1];
};

// --------------------
// DATA
// --------------------

static int s_cached_type;
XbbFile *ground_object_tree_ncbr;
CropStageRow *crop_stage_rows[CROP_STAGE_ROWS_MAX]; /* the selected crop's stages */
static XbbFile *s_tree_nclr;
static int s_season; /* SEASON_NONE in a greenhouse without a sun */
static XbbFile *s_season_ncbr;
static XbbFile *s_mushroom_ncbr;
static XbbFile *s_break_ncbr;
static XbbFile *s_others_ncbr;
static XbbFile *s_break_nclr;
static u8 *s_crop_data;
static u32 s_crop_data_size;
static CropBlock *s_crop_block; /* the selected crop's (crop_block_select) */

/* The season's crop banks, by season (Winter uses Fall's). */
static const char *crop_season_ncbr_paths[SEASON_COUNT] = {
    /* SEASON_SPRING */ "rom/pics/GROUND_OBJECT/springNCBR.xbb",
    /* SEASON_SUMMER */ "rom/pics/GROUND_OBJECT/summerNCBR.xbb",
    /* SEASON_FALL */ "rom/pics/GROUND_OBJECT/autumnNCBR.xbb",
    /* SEASON_WINTER */ "rom/pics/GROUND_OBJECT/autumnNCBR.xbb",
};
IOH_CHECK_COUNT(crop_season_ncbr_paths, SEASON_COUNT);
static XbbFile *s_season_nclr;
static s8 *s_regrow_stage; /* the selected crop's: the stage it goes back to when picked, -1 none */
static XbbFile *s_mushroom_nclr;
static XbbFile *s_others_nclr;
static const char *crop_season_nclr_paths[SEASON_COUNT] = {
    /* SEASON_SPRING */ "rom/pics/GROUND_OBJECT/springNCLR.xbb",
    /* SEASON_SUMMER */ "rom/pics/GROUND_OBJECT/summerNCLR.xbb",
    /* SEASON_FALL */ "rom/pics/GROUND_OBJECT/autumnNCLR.xbb",
    /* SEASON_WINTER */ "rom/pics/GROUND_OBJECT/autumnNCLR.xbb",
};
IOH_CHECK_COUNT(crop_season_nclr_paths, SEASON_COUNT);

/* The crop types' names (crop_data.hpp's CropType); no code reads them. */
static const char *crop_type_names[CROP_TYPE_NAMED_COUNT] = {
    /* CROP_TURNIP */ "TURNIP",
    /* CROP_POTATO */ "POTATO",
    /* CROP_CUCUMBER */ "CUCUMBER",
    /* CROP_STRAWBERRY */ "STRAWBERRY",
    /* CROP_CABBAGE */ "CABBAGE",
    /* CROP_TOMATO */ "TOMATO",
    /* CROP_CORN */ "CORN",
    /* CROP_ONION */ "ONION",
    /* CROP_PUMPKIN */ "PUMPKIN",
    /* CROP_PINEAPPLE */ "PINEAPPLE",
    /* CROP_EGGPLANT */ "EGGPLANT",
    /* CROP_CARROT */ "CARROT",
    /* CROP_YAM */ "SWEET_POTATO",
    /* CROP_SPINACH */ "SPINACH",
    /* CROP_BELL_PEPPER */ "GREEN_PEPPER",
    /* CROP_PEACH */ "PEACH",
    /* CROP_BANANA */ "BANANA",
    /* CROP_ORANGE */ "ORANGE",
    /* CROP_APPLE */ "APPLE",
    /* CROP_GRAPE */ "GRAPE",
    /* CROP_SHIITAKE */ "MUSHROOM",
    /* CROP_TOADSTOOL */ "H_MUSHROOM",
    /* CROP_MATSUTAKE */ "MATSUTAKE",
    /* CROP_GRASS */ "GRASS",
    /* CROP_RICE */ "RICE",
    /* CROP_WHEAT */ "WHEAT",
    /* CROP_SOYBEAN */ "SOYBEAN",
    /* CROP_BUCKWHEAT */ "BUCKWHEAT",
    /* CROP_WEEDS1 */ "WEEDS1",
    /* CROP_WEEDS2 */ "WEEDS2",
    /* CROP_STONE */ "STONE",
    /* CROP_BRANCH */ "BRANCH",
    /* CROP_LUMBER */ "TIMBER_MATERIAL",
    /* CROP_MATERIAL_STONE */ "STONE_MATERIAL",
    /* CROP_GOLD_LUMBER */ "GOLDMATERIAL",
    /* CROP_STUMP */ "STUMP",
    /* CROP_BIG_STONE */ "BIG_STONE",
    /* CROP_ROCK */ "ROCK",
    /* CROP_BIG_ROCK */ "BIG_ROCK",
    /* CROP_BROKEN_MATERIAL */ "BROKEN_MATERIAL",
    /* CROP_SNOW_STONE */ "SNOW_STONE",
    /* CROP_SNOW_BRANCH */ "SNOW_BRANCH",
    /* CROP_SNOW_LUMBER */ "SNOW_TIMBER_MATERIAL",
    /* CROP_SNOW_MATERIAL_STONE */ "SNOW_STONE_MATERIAL",
    /* CROP_SNOW_GOLD_LUMBER */ "SNOW_GOLDMATERIAL",
    /* CROP_SNOW_STUMP */ "SNOW_STUMP",
    /* CROP_SNOW_BIG_STONE */ "SNOW_BIG_STONE",
    /* CROP_SNOW_ROCK */ "SNOW_ROCK",
    /* CROP_SNOW_BIG_ROCK */ "SNOW_BIG_ROCK",
    /* CROP_SNOW_BROKEN_MATERIAL */ "SNOW_BROKEN_MATERIAL",
};
IOH_CHECK_COUNT(crop_type_names, CROP_TYPE_NAMED_COUNT);

// --------------------
// FUNCTIONS
// --------------------

void crop_data_load(void)
{
    File file;

    s_crop_data = (u8 *)file.load_all("rom/crop/cropData.bin", &s_crop_data_size);
    s_cached_type = -1;
}

void crop_data_release(void)
{
    delete[] s_crop_data;
}

void crop_season_set(int season)
{
    s_season = season;
}

/* Ground holds the graphics only while it makes its objects: the season's crops, then the grass
 * and grain, the trees, the mushrooms, and what the tools break. The mushrooms' graphics are loaded
 * again when a log regrows, and what the tools break when one is placed or the forage is made. */
void crop_season_gfx_load(void)
{
    if (s_season == SEASON_NONE) {
        s_season_ncbr = 0;
        s_season_nclr = 0;
        return;
    }
    File ncbr;
    s_season_ncbr = (XbbFile *)ncbr.load_all(crop_season_ncbr_paths[s_season]);
    File nclr;
    s_season_nclr = (XbbFile *)nclr.load_all(crop_season_nclr_paths[s_season]);
}

void crop_season_gfx_release(void)
{
    if (s_season_ncbr != 0)
        delete[] s_season_ncbr;
    if (s_season_nclr != 0)
        delete[] s_season_nclr;
}

void ground_object_others_gfx_load(void)
{
    File ncbr;
    s_others_ncbr = (XbbFile *)ncbr.load_all("rom/pics/GROUND_OBJECT/othersNCBR.xbb");
    File nclr;
    s_others_nclr = (XbbFile *)nclr.load_all("rom/pics/GROUND_OBJECT/othersNCLR.xbb");
}

void ground_object_others_gfx_release(void)
{
    delete[] s_others_ncbr;
    delete[] s_others_nclr;
}

void ground_object_tree_gfx_load(void)
{
    File ncbr;
    ground_object_tree_ncbr = (XbbFile *)ncbr.load_all("rom/pics/GROUND_OBJECT/treeNCBR.xbb");
    File nclr;
    s_tree_nclr = (XbbFile *)nclr.load_all("rom/pics/GROUND_OBJECT/treeNCLR.xbb");
}

void ground_object_tree_gfx_release(void)
{
    delete[] ground_object_tree_ncbr;
    delete[] s_tree_nclr;
}

void ground_object_mushroom_gfx_load(void)
{
    File ncbr;
    s_mushroom_ncbr = (XbbFile *)ncbr.load_all("rom/pics/GROUND_OBJECT/kinokoNCBR.xbb");
    File nclr;
    s_mushroom_nclr = (XbbFile *)nclr.load_all("rom/pics/GROUND_OBJECT/kinokoNCLR.xbb");
}

void ground_object_mushroom_gfx_release(void)
{
    delete[] s_mushroom_ncbr;
    delete[] s_mushroom_nclr;
}

void ground_object_break_gfx_load(void)
{
    File ncbr;
    s_break_ncbr = (XbbFile *)ncbr.load_all("rom/pics/GROUND_OBJECT/breakNCBR.xbb");
    File nclr;
    s_break_nclr = (XbbFile *)nclr.load_all("rom/pics/GROUND_OBJECT/breakNCLR.xbb");
}

void ground_object_break_gfx_release(void)
{
    if (s_break_ncbr != 0)
        delete[] s_break_ncbr;
    if (s_break_nclr != 0)
        delete[] s_break_nclr;
    s_break_ncbr = 0;
    s_break_nclr = 0;
}

/* A growing fruit tree, each stage plain and snowy. */
#define TREE_GROWTH_LOOKS 2
static const char *tree_growth_ncbr_paths[TREE_STAGE_GROWN * TREE_GROWTH_LOOKS] = {
    /* TREE_STAGE_BUD */ "rom/pics/GROUND_OBJECT/BUD.NCBR",
    /* TREE_STAGE_BUD, snowy */ "rom/pics/GROUND_OBJECT/SNOW_BUD.NCBR",
    /* TREE_STAGE_SAPLING */ "rom/pics/GROUND_OBJECT/FRUIT_TREE_1.NCBR",
    /* TREE_STAGE_SAPLING, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE_1.NCBR",
    /* TREE_STAGE_YOUNG */ "rom/pics/GROUND_OBJECT/FRUIT_TREE_2.NCBR",
    /* TREE_STAGE_YOUNG, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE_2.NCBR",
    /* TREE_STAGE_GROWN */ "rom/pics/GROUND_OBJECT/FRUIT_TREE_2.NCBR",
    /* TREE_STAGE_GROWN, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE_2.NCBR",
};
static const char *tree_growth_nclr_paths[TREE_STAGE_GROWN * TREE_GROWTH_LOOKS] = {
    /* TREE_STAGE_BUD */ "rom/pics/GROUND_OBJECT/BUD.NCLR",
    /* TREE_STAGE_BUD, snowy */ "rom/pics/GROUND_OBJECT/SNOW_BUD.NCLR",
    /* TREE_STAGE_SAPLING */ "rom/pics/GROUND_OBJECT/FRUIT_TREE.NCLR",
    /* TREE_STAGE_SAPLING, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE.NCLR",
    /* TREE_STAGE_YOUNG */ "rom/pics/GROUND_OBJECT/FRUIT_TREE.NCLR",
    /* TREE_STAGE_YOUNG, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE.NCLR",
    /* TREE_STAGE_GROWN */ "rom/pics/GROUND_OBJECT/FRUIT_TREE.NCLR",
    /* TREE_STAGE_GROWN, snowy */ "rom/pics/GROUND_OBJECT/SNOW_FRUIT_TREE.NCLR",
};

CellSprite *tree_growth_sprite_create(int stage, VecFx32 *pos)
{
    u8 i;
    CellSprite *sprite;

    i = (u8)((stage - 1) * TREE_GROWTH_LOOKS);
    if (s_season == SEASON_WINTER)
        i = (u8)(i + 1);
    sprite =
        sprite_create_world_files(tree_growth_ncbr_paths[i], tree_growth_nclr_paths[i], *pos, 0);
    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

CellSprite *seed_sprite_create(VecFx32 *pos)
{
    CellSprite *sprite = sprite_create_world_files("rom/pics/GROUND_OBJECT/SEED.NCBR",
                                                   "rom/pics/GROUND_OBJECT/SEED.NCLR", *pos, 0);

    sprite->draw_flags_set(CELL_SPRITE_LIT_BRIGHT);
    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

CellSprite *rice_seed_sprite_create(VecFx32 *pos)
{
    CellSprite *sprite = sprite_create_world_files(
        "rom/pics/GROUND_OBJECT/RICE_SEED.NCBR", "rom/pics/GROUND_OBJECT/RICE_SEED.NCLR", *pos, 0);

    sprite->draw_flags_set(CELL_SPRITE_LIT_BRIGHT);
    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

static inline GameDate game_date_now()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The bank holds two sprites for each stage of the grass and grain: the lower part and the head.
 * The head is shown only where the stage's row says two (CropStageRow::sprites). */
#define GRAIN_STAGE_LOOKS 2

/* The sprite of what stands on a cell. The banks hold the crops one after the other, so a crop's
 * first entry comes after all the stages of the crops before it. A stage without its own palette
 * uses the first stage's. */
CellSprite *ground_object_sprite_create(int type, int stage, VecFx32 *pos, bool second_sprite)
{
    XbbFile *ncbr;
    XbbFile *nclr;
    int earlier_type;
    s8 sprite_index;
    s8 first_entry;
    int nclr_entry;
    int nclr_size;

    GameDate today = game_date_now(); /* never read */

    if (crop_type_is_break_object(type)) {
        if (type >= CROP_STONE && s_season == SEASON_WINTER)
            type += CROP_SNOW_STONE - CROP_STONE;
        earlier_type = CROP_WEEDS1;
        ncbr = s_break_ncbr;
        nclr = s_break_nclr;
    } else if (crop_type_is_grass_or_grain(type)) {
        earlier_type = CROP_GRASS;
        ncbr = s_others_ncbr;
        nclr = s_others_nclr;
    } else if (crop_type_is_mushroom(type)) {
        earlier_type = CROP_SHIITAKE;
        ncbr = s_mushroom_ncbr;
        nclr = s_mushroom_nclr;
    } else if (crop_type_is_fruit_tree(type)) {
        if (stage < TREE_STAGE_GROWN + 1)
            return tree_growth_sprite_create(stage, pos);
        if (s_season == SEASON_WINTER)
            return 0;
        ncbr = ground_object_tree_ncbr;
        nclr = s_tree_nclr;
        earlier_type = CROP_PEACH;
    } else if (crop_type_is_fruit(type)) {
        type = crop_fruit_to_tree_type(type);
        ncbr = ground_object_tree_ncbr;
        nclr = s_tree_nclr;
        earlier_type = CROP_PEACH;
    } else {
        /* A season's bank holds only its own vegetables. */
        earlier_type = (s8)(s_season * CROPS_PER_SEASON);
        ncbr = s_season_ncbr;
        nclr = s_season_nclr;
    }

    XbbTable ncbr_table(ncbr);
    XbbTable nclr_table(nclr);

    sprite_index = 0;
    if (crop_type_is_grass_or_grain(type)) {
        for (; earlier_type < type; earlier_type++)
            sprite_index = (s8)(sprite_index + crop_max_stage(earlier_type) * GRAIN_STAGE_LOOKS);
        /* The bank starts at stage 1: a seed has its own sprite. */
        sprite_index = (s8)(sprite_index + (stage * GRAIN_STAGE_LOOKS - GRAIN_STAGE_LOOKS));
        if (second_sprite)
            sprite_index = (s8)(sprite_index + 1);
        first_entry = sprite_index;
    } else if (!crop_type_is_break_object(type)) {
        for (; earlier_type < type; earlier_type++) {
            sprite_index = (s8)(sprite_index + crop_max_stage(earlier_type));
            /* A tree has one entry past its stages: its fallen fruit. */
            if (crop_type_is_fruit_tree(earlier_type))
                sprite_index = (s8)(sprite_index + 1);
        }
        first_entry = sprite_index;
        sprite_index += stage - 1;
    } else {
        first_entry = (s8)(type - earlier_type);
        sprite_index = first_entry;
    }

    nclr_size = nclr_table.size_at(sprite_index);
    nclr_entry = sprite_index;
    if (nclr_size == 0)
        nclr_entry = first_entry;

    return sprite_create_world(ncbr_table.data_at(sprite_index), nclr_table.data_at(nclr_entry),
                               *pos, ncbr_table.name_at(sprite_index),
                               nclr_table.name_at(nclr_entry), 0, 0);
}

CellSprite *dead_crop_sprite_create(VecFx32 *pos)
{
    CellSprite *sprite =
        sprite_create_world_files("rom/pics/GROUND_OBJECT/CROPS_DEAD.NCBR",
                                  "rom/pics/GROUND_OBJECT/CROPS_DEAD.NCLR", *pos, 0);

    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

CellSprite *dead_rice_sprite_create(VecFx32 *pos)
{
    CellSprite *sprite = sprite_create_world_files(
        "rom/pics/GROUND_OBJECT/RICE_DEAD.NCBR", "rom/pics/GROUND_OBJECT/RICE_DEAD.NCLR", *pos, 0);

    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

/* Grass cut to its stub. */
CellSprite *grass_sprite_create(VecFx32 *pos)
{
    CellSprite *sprite =
        sprite_create_world_files("rom/pics/GROUND_OBJECT/GRASS_GROWTH1.NCBR",
                                  "rom/pics/GROUND_OBJECT/GRASS_GROWTH.NCLR", *pos, 0);

    sprite->draw_flags_clear(CELL_SPRITE_WORLD);
    return sprite;
}

/* A mushroom log's last row is the stage it goes back to, not one it grows to. */
#define MUSHROOM_REGROW_ROWS 1

int crop_max_stage(int type)
{
    if (!crop_block_select(type))
        return -1;
    if (crop_type_is_mushroom(type))
        return (s8)(s_crop_block->stage_count - 1 - MUSHROOM_REGROW_ROWS);
    return (s8)(s_crop_block->stage_count - 1);
}

int crop_stage_sprites_lookup(int type, int stage)
{
    if (!crop_block_select(type))
        return 0;
    if (stage > crop_max_stage(type))
        return 0;
    return crop_stage_rows[stage]->sprites;
}

bool crop_stage_two_sprite_check(int type, int stage)
{
    if (!crop_block_select(type))
        return false;
    if (stage > crop_max_stage(type))
        return false;
    return crop_stage_rows[stage]->sprites == CROP_STAGE_SPRITES_MAX;
}

/* Whether the crop can be sown in this season: mushrooms always, grass, grain and trees not in
 * Winter, soybeans and buckwheat only in Summer and Fall. */
bool crop_type_can_plant_now(int type)
{
    int season;

    if (crop_type_is_mushroom(type))
        return true;
    if (crop_type_is_grass_or_grain(type) || crop_type_is_fruit_tree(type)) {
        season = s_season;
        if (season != SEASON_WINTER) {
            switch (type) {
            case CROP_SOYBEAN:
            case CROP_BUCKWHEAT:
                return (unsigned int)(season - SEASON_SUMMER) <= SEASON_FALL - SEASON_SUMMER;
            }
            return true;
        } else
            return false;
    }
    season = s_season;
    switch (season) {
    case SEASON_SPRING:
        return crop_type_is_spring(type);
    case SEASON_SUMMER:
        return crop_type_is_summer(type);
    case SEASON_FALL:
        return crop_type_is_fall(type);
    }
    return false;
}

/* Whether a crop goes on to its next stage tonight. */
bool crop_stage_can_grow(int type, int stage, int days, int sun, int water)
{
    CropStageRow *row;
    u8 sun_min, row_days, water_min;

    if (!crop_block_select(type))
        return false;
    if (s_season == SEASON_NONE)
        return false;
    if (!crop_type_is_mushroom(type) && s_season == SEASON_WINTER)
        return false;
    if (crop_stage_max_check(type, stage))
        return false;
    row = crop_stage_rows[stage];
    sun_min = row->sun_min;
    row_days = row->days;
    water_min = row->water_min;
    /* A stage that waits for a season asks for nothing else. */
    switch (row_days) {
    case CROP_STAGE_DAYS_SPRING:
        return s_season == SEASON_SPRING;
    case CROP_STAGE_DAYS_SUMMER:
        return s_season == SEASON_SUMMER;
    case CROP_STAGE_DAYS_FALL:
        return s_season == SEASON_FALL;
    default:
        if (days < row_days || sun < sun_min || water < water_min)
            return false;
        return true;
    }
}

/* What a finished stage adds to the produce's quality: the less sun and water beyond its needs,
 * the more. A crop kept at its minimums is perfect by its last stage, but for soybeans: their
 * quality is set at the edamame stage, after three gains of the four, so it is at most 150. */
int crop_stage_quality_gain(int type, int stage, int sun, int water)
{
    CropStageRow *row;
    u8 sun_min, water_min, sun_max, water_max;
    float sun_part = 0.0f;
    float water_part = 0.0f;
    float sun_points, water_points;
    long sun_whole, water_whole;

    if (!crop_block_select(type))
        return 0;
    row = crop_stage_rows[stage];
    sun_max = row->sun_max;
    sun_min = row->sun_min;
    water_max = row->water_max;
    water_min = row->water_min;
    /* How far sun and water went from the stage's minimum (0) toward its maximum (1). */
    if (sun_max == CROP_NO_MAXIMUM && water_max == CROP_NO_MAXIMUM) {
        sun_part = 0.0f;
        water_part = 0.0f;
    } else {
        sun_part = ((float)sun - sun_min) / (sun_max - sun_min);
        water_part = ((float)water - water_min) / (water_max - water_min);
    }
    /* Each gives between 50 and 100, shared out over the crop's stages (soybeans: over four). */
    if (type == CROP_SOYBEAN) {
        sun_points = (100.0f - 50.0f * sun_part) / 4.0f;
        water_points = (100.0f - 50.0f * water_part) / 4.0f;
    } else {
        int stage_count = crop_max_stage(type);

        sun_points = (100.0f - 50.0f * sun_part) / (float)stage_count;
        stage_count = crop_max_stage(type);
        water_points = (100.0f - 50.0f * water_part) / (float)stage_count;
    }
    /* Any fraction counts as a full point. */
    if (FX_Modf(FX_F32_TO_FX32(sun_points), &sun_whole) > 0)
        sun_whole += FX32_ONE;
    if (FX_Modf(FX_F32_TO_FX32(water_points), &water_whole) > 0)
        water_whole += FX32_ONE;
    return (sun_whole + water_whole) >> FX32_SHIFT;
}

bool crop_stage_max_check(int type, int stage)
{
    if (crop_block_select(type))
        return crop_max_stage(type) == stage;
    return false;
}

/* Whether the crop grows again after it is picked. */
bool crop_type_regrows(int type)
{
    if (!crop_block_select(type))
        return false;
    if (crop_type_is_fruit_tree(type))
        return false;
    return *s_regrow_stage != -1;
}

int crop_type_regrow_stage(int type)
{
    if (crop_block_select(type))
        return *s_regrow_stage;
    return -1;
}

/* Whether a crop dies tonight: ripe for too long (not a tree or a mushroom), or with too much
 * sun or water. */
bool crop_stage_withers(int type, int stage, int days, int sun, int water)
{
    CropStageRow *row;
    u8 row_days, sun_max, water_max;

    if (!crop_block_select(type))
        return false;
    row = crop_stage_rows[stage];
    row_days = row->days;
    sun_max = row->sun_max;
    water_max = row->water_max;
    if (!crop_type_is_fruit_tree(type) && !crop_type_is_mushroom(type) &&
        crop_stage_max_check(type, stage) && days >= row_days)
        return true;
    return sun >= sun_max || water >= water_max;
}

/* Move a ground sprite's screen point (x, y) to where its picture stands. `sprite` is which of
 * the crop's two it is. */
void ground_object_sprite_offset(int type, s8 stage, short *x, short *y, u8 sprite)
{
    switch (type) {
    case CROP_TOMATO:
        if (sprite != 1)
            return;
        *y -= 8;
        break;
    case CROP_CORN:
        if (sprite != 1)
            return;
        *y -= 8;
        *x -= 8;
        break;
    case CROP_PINEAPPLE:
        /* A pineapple's sprites are never moved: the second (1) returns here, the first (0) at the
         * same test in the next case. */
        if (sprite == 1)
            return;
        /* fall through */
    case CROP_EGGPLANT:
        if (sprite != 1)
            return;
        *y -= 8;
        break;
    case CROP_BELL_PEPPER:
        if (sprite != 1)
            return;
        *y -= 8;
        break;
    case CROP_GRASS:
        if (sprite != 0)
            return;
        *y += 2;
        break;
    case CROP_PEACH:
        if (sprite != 1)
            return;
        *y -= 12;
        break;
    case CROP_BANANA:
        if (sprite != 1)
            return;
        *y -= 12;
        break;
    case CROP_ORANGE:
        if (sprite != 1)
            return;
        *y -= 12;
        break;
    case CROP_APPLE:
        if (sprite != 1)
            return;
        *y -= 12;
        break;
    case CROP_GRAPE:
        if (sprite != 1)
            return;
        *y -= 12;
        break;
    case CROP_RICE:
        if (sprite != 1)
            return;
        if (stage == GRAIN_STAGE_SPROUT_4)
            *x += 16;
        if (stage == GRAIN_STAGE_GROWN)
            *x += 16;
        break;
    case CROP_WHEAT:
        if (sprite != 1)
            return;
        if (stage == GRAIN_STAGE_SPROUT_4) {
            *y -= 24;
            *x -= 8;
        }
        if (stage == GRAIN_STAGE_GROWN) {
            *y -= 24;
            *x -= 8;
        }
        break;
    case CROP_SOYBEAN:
        if (sprite != 1)
            return;
        if (stage == SOYBEAN_STAGE_EDAMAME)
            *y -= 16;
        if (stage == SOYBEAN_STAGE_EDAMAME_LATE)
            *y -= 8;
        if (stage == SOYBEAN_STAGE_SOYBEANS)
            *y -= 8;
        break;
    case CROP_BUCKWHEAT:
        if (sprite != 1)
            return;
        if (stage == GRAIN_STAGE_SPROUT_3)
            *y -= 32;
        if (stage == GRAIN_STAGE_SPROUT_4)
            *y -= 32;
        if (stage == GRAIN_STAGE_GROWN)
            *y -= 32;
        break;
    }
}

int crop_stage_days(int type, int stage)
{
    if (crop_block_select(type))
        return crop_stage_rows[stage]->days;
    return -1;
}

/* The season's vegetables, and the fruit that ripens in it. */
bool crop_type_is_spring(int type)
{
    if (type >= CROP_TURNIP && type <= CROP_CABBAGE) {
        return true;
    }
    return false;
}

bool crop_type_is_summer(int type)
{
    return (type >= CROP_TOMATO && type <= CROP_PINEAPPLE) ||
           (type >= CROP_PEACH_FRUIT && type <= CROP_ORANGE_FRUIT);
}

bool crop_type_is_fall(int type)
{
    return (type >= CROP_EGGPLANT && type <= CROP_BELL_PEPPER) ||
           (type >= CROP_APPLE_FRUIT && type <= CROP_GRAPE_FRUIT);
}

bool crop_type_is_fruit_tree(int type)
{
    return type >= CROP_PEACH && type <= CROP_GRAPE;
}

bool crop_type_is_mushroom(int type)
{
    return (type >= CROP_SHIITAKE && type <= CROP_MATSUTAKE);
}

bool crop_type_is_grass_or_grain(int type)
{
    return (type >= CROP_GRASS && type <= CROP_BUCKWHEAT);
}

bool crop_type_is_fruit(int type)
{
    return (type >= CROP_PEACH_FRUIT && type <= CROP_GRAPE_FRUIT);
}

/* Weeds, stones, wood and rocks, also in their snowy looks: what lies on a field without growing
 * there. */
bool crop_type_is_break_object(int type)
{
    return (type >= CROP_WEEDS1 && type <= CROP_SNOW_BROKEN_MATERIAL);
}

/* Those of them that can be picked up whole. */
bool crop_type_is_pickup_item(int type)
{
    return (type >= CROP_WEEDS1 && type <= CROP_GOLD_LUMBER);
}

/* The ones that take 2x2 cells: the big stone, the rock and the big rock, and their snowy looks. */
bool crop_type_is_2x2(int type)
{
    bool is_block = (type >= CROP_BIG_STONE && type <= CROP_BIG_ROCK);
    bool is_snowy_block = (type >= CROP_SNOW_BIG_STONE && type <= CROP_SNOW_BIG_ROCK);
    return is_block | is_snowy_block;
}

bool crop_type_is_mine_rock(int type)
{
    return (type >= CROP_MINE_ROCK_FIRST && type <= CROP_MINE_ROCK_LAST);
}

CropType crop_tree_type_to_fruit(int type)
{
    if (!crop_type_is_fruit_tree(type))
        return CROP_NONE;
    switch (type) {
    case CROP_PEACH:
        return CROP_PEACH_FRUIT;
    case CROP_BANANA:
        return CROP_BANANA_FRUIT;
    case CROP_ORANGE:
        return CROP_ORANGE_FRUIT;
    case CROP_APPLE:
        return CROP_APPLE_FRUIT;
    case CROP_GRAPE:
        return CROP_GRAPE_FRUIT;
    }
    return CROP_NONE;
}

CropType crop_fruit_to_tree_type(int type)
{
    if (!crop_type_is_fruit(type))
        return CROP_NONE;
    switch (type) {
    case CROP_PEACH_FRUIT:
        return CROP_PEACH;
    case CROP_BANANA_FRUIT:
        return CROP_BANANA;
    case CROP_ORANGE_FRUIT:
        return CROP_ORANGE;
    case CROP_APPLE_FRUIT:
        return CROP_APPLE;
    case CROP_GRAPE_FRUIT:
        return CROP_GRAPE;
    }
    return CROP_NONE;
}

/* Whether a grown tree drops its fruit tonight: its needs are met, in its fruit season. */
bool crop_tree_fruit_ready(int type, int days, int sun, int water)
{
    int stage;
    CropStageRow *row;
    u8 row_days, sun_min, water_min;

    if (!crop_block_select(type))
        return false;
    stage = (s8)crop_max_stage(type);
    row = crop_stage_rows[stage];
    row_days = row->days;
    sun_min = row->sun_min;
    water_min = row->water_min;
    if (days < row_days || sun < sun_min || water < water_min)
        return false;
    switch (type) {
    case CROP_PEACH:
        return s_season == SEASON_SUMMER;
    case CROP_BANANA:
        return s_season == SEASON_SUMMER;
    case CROP_ORANGE:
        return s_season == SEASON_SUMMER;
    case CROP_APPLE:
        return s_season == SEASON_FALL;
    case CROP_GRAPE:
        return s_season == SEASON_FALL;
    default:
        return true;
    }
}

/* How many fruits a tree drops at once. */
int crop_tree_fruit_count(int type)
{
    if (!crop_type_is_fruit_tree(type)) {
        return -1;
    }
    switch (type) {
    case CROP_PEACH:
        return 1;
    case CROP_BANANA:
        return 1;
    case CROP_ORANGE:
        return 2;
    case CROP_APPLE:
        return 1;
    case CROP_GRAPE:
        return 2;
    }
    return -1;
}

/* How much a breakable object, or a fruit tree of any size, takes before it breaks. */
int break_object_hp(int type)
{
    s8 hp[BREAK_OBJECT_TYPE_COUNT] = {
        /* CROP_STONE */ 1,
        /* CROP_BRANCH */ 1,
        /* CROP_LUMBER */ 1,
        /* CROP_MATERIAL_STONE */ 1,
        /* CROP_GOLD_LUMBER */ 7,
        /* CROP_STUMP */ 6,
        /* CROP_BIG_STONE */ 3,
        /* CROP_ROCK */ 6,
        /* CROP_BIG_ROCK */ 127,
        /* CROP_BROKEN_MATERIAL */ 1,
    };

    if (crop_type_is_fruit_tree(type))
        return TREE_HP;
    return hp[type - CROP_STONE];
}

/* How much of a hit's strength is lost: only what is over it does damage. */
int break_object_hardness(int type)
{
    s8 hardness[BREAK_OBJECT_TYPE_COUNT] = {
        /* CROP_STONE */ 0,
        /* CROP_BRANCH */ 0,
        /* CROP_LUMBER */ 0,
        /* CROP_MATERIAL_STONE */ 0,
        /* CROP_GOLD_LUMBER */ 3,
        /* CROP_STUMP */ 1,
        /* CROP_BIG_STONE */ 1,
        /* CROP_ROCK */ 2,
        /* CROP_BIG_ROCK */ 127,
        /* CROP_BROKEN_MATERIAL */ 0,
    };

    if (crop_type_is_fruit_tree(type))
        return TREE_HARDNESS;
    return hardness[type - CROP_STONE];
}

/* What is left of a broken object. A fruit tree yields what a branch does; Ground::break_hit
 * multiplies it by the tree's size. */
void break_object_yield(int type, short *item, unsigned short *count)
{
    int items[BREAK_OBJECT_TYPE_COUNT] = {
        /* CROP_STONE */ ITEM_MATERIAL_STONE,
        /* CROP_BRANCH */ ITEM_LUMBER,
        /* CROP_LUMBER */ -1,
        /* CROP_MATERIAL_STONE */ -1,
        /* CROP_GOLD_LUMBER */ -1,
        /* CROP_STUMP */ ITEM_LUMBER,
        /* CROP_BIG_STONE */ ITEM_MATERIAL_STONE,
        /* CROP_ROCK */ ITEM_MATERIAL_STONE,
        /* CROP_BIG_ROCK */ -1,
        /* CROP_BROKEN_MATERIAL */ -1,
    };
    u8 counts[BREAK_OBJECT_TYPE_COUNT] = {
        /* CROP_STONE */ 1,
        /* CROP_BRANCH */ 1,
        /* CROP_LUMBER */ 0,
        /* CROP_MATERIAL_STONE */ 0,
        /* CROP_GOLD_LUMBER */ 0,
        /* CROP_STUMP */ 6,
        /* CROP_BIG_STONE */ 2,
        /* CROP_ROCK */ 3,
        /* CROP_BIG_ROCK */ 0,
        /* CROP_BROKEN_MATERIAL */ 0,
    };

    if (crop_type_is_fruit_tree(type)) {
        *item = (short)items[CROP_BRANCH - CROP_STONE];
        *count = counts[CROP_BRANCH - CROP_STONE];
    } else {
        int index = type - CROP_STONE;

        /* BUG: a rock of the mine that lies on the ranch (Player::crop_plant_from_toolbar) gives a
         * wrong item, or freezes the game. The mine's rocks (from CROP_MINE_ROCK_FIRST) are Hammer
         * targets too, and `type` is not tested: they read past both arrays, the item from the
         * caller's stack and the count from `items`. For CROP_MINE_COPPER that is the index of the
         * square being hit, so one swing gives 255 of the item with that number; 255 of a tool or
         * an animal stay one stack, whose three digits freeze the game. Nine other rocks give a
         * number that is no item, and the game stops when it loads the picture. For four of them,
         * among them CROP_MINE_ADAMANTITE, the number is the farmer's own place on the map. */
        *item = (short)items[index];
        *count = counts[index];
    }
}

bool crop_type_hammer_target(int type)
{
    int i = type - CROP_STONE;
    bool is_target = false;

    /* unsigned: a type below CROP_STONE fails too */
    if ((unsigned int)i > CROP_MINE_ROCK_LAST - CROP_STONE)
        return false;
    if (((1LL << i) & HAMMER_TARGETS) != 0)
        is_target = true;
    return is_target;
}

/* What the sickle cuts away with nothing: the vegetables and the weeds. */
bool crop_type_cut_to_nothing(int type)
{
    bool is_cut = false;

    if ((unsigned int)type <= CROP_WEEDS2) {
        if (CUT_TO_NOTHING_TYPES & (1 << type))
            is_cut = true;
        else
            is_cut = false;
    }
    return is_cut;
}

bool crop_type_axe_target(int type)
{
    int i = type - CROP_PEACH;
    bool is_target = false;

    if ((unsigned int)i <= CROP_BROKEN_MATERIAL - CROP_PEACH) {
        if (AXE_TARGETS & (1 << i))
            is_target = true;
        else
            is_target = false;
    }
    return is_target;
}

/* The effect something breaks with, -1 for none. EFFECT_SICKLE_SWING_GLASS is the sickle's. A
 * small tree has its own. */
int crop_type_cut_or_break_effect(int type, int tree_stage)
{
    int effects[CROP_MINE_ROCK_LAST + 1] = {
        /* CROP_TURNIP */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_POTATO */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_CUCUMBER */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_STRAWBERRY */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_CABBAGE */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_TOMATO */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_CORN */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_ONION */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_PUMPKIN */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_PINEAPPLE */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_EGGPLANT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_CARROT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_YAM */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_SPINACH */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_BELL_PEPPER */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_PEACH */ EFFECT_BREAK_TREE_L,
        /* CROP_BANANA */ EFFECT_BREAK_TREE_L,
        /* CROP_ORANGE */ EFFECT_BREAK_TREE_L,
        /* CROP_APPLE */ EFFECT_BREAK_TREE_L,
        /* CROP_GRAPE */ EFFECT_BREAK_TREE_L,
        /* CROP_SHIITAKE */ -1,
        /* CROP_TOADSTOOL */ -1,
        /* CROP_MATSUTAKE */ -1,
        /* CROP_GRASS */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_RICE */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_WHEAT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_SOYBEAN */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_BUCKWHEAT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_WEEDS1 */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_WEEDS2 */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_STONE */ EFFECT_BREAK_STONE,
        /* CROP_BRANCH */ EFFECT_BREAK_BRANCH,
        /* CROP_LUMBER */ EFFECT_BREAK_TIMBER_MATERIAL,
        /* CROP_MATERIAL_STONE */ EFFECT_BREAK_STONE_MATERIAL,
        /* CROP_GOLD_LUMBER */ EFFECT_BREAK_GOLD_MATERIAL,
        /* CROP_STUMP */ EFFECT_BREAK_STUMP_L,
        /* CROP_BIG_STONE */ EFFECT_BREAK_BIG_STONE,
        /* CROP_ROCK */ EFFECT_BREAK_ROCK,
        /* CROP_BIG_ROCK */ -1,
        /* CROP_BROKEN_MATERIAL */ EFFECT_BROKEN_TIMBER_MATERIAL_BREAK,
        /* CROP_SNOW_STONE */ EFFECT_BREAK_STONE,
        /* CROP_SNOW_BRANCH */ EFFECT_BREAK_BRANCH,
        /* CROP_SNOW_LUMBER */ EFFECT_BREAK_TIMBER_MATERIAL,
        /* CROP_SNOW_MATERIAL_STONE */ EFFECT_BREAK_STONE_MATERIAL,
        /* CROP_SNOW_GOLD_LUMBER */ EFFECT_BREAK_GOLD_MATERIAL,
        /* CROP_SNOW_STUMP */ EFFECT_BREAK_STUMP_L,
        /* CROP_SNOW_BIG_STONE */ EFFECT_BREAK_BIG_STONE,
        /* CROP_SNOW_ROCK */ EFFECT_BREAK_ROCK,
        /* CROP_SNOW_BIG_ROCK */ -1,
        /* CROP_SNOW_BROKEN_MATERIAL */ EFFECT_BROKEN_TIMBER_MATERIAL_BREAK,
        /* CROP_PEACH_FRUIT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_BANANA_FRUIT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_ORANGE_FRUIT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_APPLE_FRUIT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_GRAPE_FRUIT */ EFFECT_SICKLE_SWING_GLASS,
        /* CROP_MINE_ROCK */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_JUNK_ORE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_COPPER */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_SILVER */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_GOLD */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_MYSTRILE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_ADAMANTITE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_ORICHALC */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_MYTHIC_STONE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_PINK_DIAMOND */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_ALEXANDRITE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_MOON_STONE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_SAND_ROSE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_DIAMOND */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_EMERALD */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_RUBY */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_TOPAZ */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_PERIDOT */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_FLUORITE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_AGATE */ EFFECT_BREAK_ORE_STONE,
        /* CROP_MINE_AMETHYST */ EFFECT_BREAK_ORE_STONE,
    };

    if (crop_type_is_fruit_tree(type)) {
        switch (tree_stage) {
        case TREE_STAGE_BUD:
            return EFFECT_BREAK_STUMP_M;
        case TREE_STAGE_SAPLING:
            return EFFECT_BREAK_TREE_M;
        }
    }
    return effects[type];
}

/* Make `type` the crop the other crop_data calls read: find its block in cropData.bin, and its
 * stages. False for a type that does not grow. */
bool crop_block_select(int type)
{
    int ordinal;
    int offset;
    CropStageRow *row;
    int i;
    CropBlock *block;

    if (type > CROP_BUCKWHEAT)
        return false;
    if (s_cached_type == type)
        return true;

    /* The scan reads every byte: a marker's value inside a stage would count as a block. */
    ordinal = 0;
    for (offset = 0; (u32)offset < s_crop_data_size; offset++) {
        if (s_crop_data[offset] == CROP_BLOCK_MARKER) {
            if (ordinal != type) {
                ordinal++;
            } else {
                block = (CropBlock *)(s_crop_data + offset);
                s_crop_block = block;
                row = block->stages;
                for (i = 0; i < block->stage_count; i++) {
                    crop_stage_rows[i] = row;
                    row++;
                }
                s_regrow_stage = (s8 *)row;
                break;
            }
        }
    }
    /* BUG: a type with no block in cropData.bin still returns true, with the previous type's stages
     * left selected, so the caller applies that type's rules: a modded file missing a block gets
     * the wrong rules instead of a failure. In the shipped game an item sown like a seed
     * (Player::crop_plant_from_toolbar) does it: from Stuffed Cabbage up the type no longer fits
     * the square's s8 and turns negative. The next night gives the square the last crop's rules, or
     * freezes the game when it has not looked up any crop since it was started. */
    s_cached_type = type;
    return true;
}
