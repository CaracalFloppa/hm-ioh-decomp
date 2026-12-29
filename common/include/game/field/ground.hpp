/* The ground of a map: a grid of cells and what grows or stands on them; reached through
 * FieldScene.ground. */
#ifndef IOH_GROUND_HPP
#define IOH_GROUND_HPP

#include "common/fx.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/field/crop_data.hpp"
#include "game/items/item_stack.hpp"

#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

struct FieldScene;
struct Map3d;
struct ItemStack;

/* The size of one cell, in world units: along x and along z. */
#define GROUND_CELL_WIDTH FX32_CONST(4.5)
#define GROUND_CELL_DEPTH FX32_CONST(6.4)
#define GROUND_CELL_HALF_WIDTH FX32_CONST(2.25)
#define GROUND_CELL_HALF_DEPTH FX32_CONST(3.2)

/* A cell's place on the screen. */
struct GroundCellScreenPos {
    s16 x;
    s16 y;
};
IOH_CHECK_SIZE(GroundCellScreenPos, 0x4);

/* One cell of the ground. What its bits hold depends on what stands there: a plant (GroundCellCrop;
 * GroundCellTree for its hit points), an object to break (GroundCellRock).
 *
 * On a mine floor `type` is a mine rock (CROP_MINE_ROCK plain, the next twenty with an ore or gem),
 * FIELD_ATTR_TILLED a dug cell, `buried` and `buried_find` what lies under it (MineFind). */

/* A crop, a tree or a mushroom log. */
struct GroundCellCrop {
    u32 days : 6;  /* days in this stage, capped at the stage's length (crop_stage_days) */
    u32 sun : 7;   /* the sun since the stage began, 127 at most */
    u32 water : 7; /* the water since the stage began, 127 at most */
    u32 stage : 3;
    u32 picks_left : 7; /* a mushroom log's picks left; 0 until it first ripens */
    u32 season_start_spared
        : 2; /* wheat: 1 spares it the next season-start check (cleared there) */
};

/* An object the tools break: a rock, a stump, a boulder. */
struct GroundCellRock {
    u32 hp : 8;
    u32 hardness : 8;
    u32 origin : 7; /* how many cells back its 2x2 block starts */
    u32 hit : 1;    /* already hit by this swing */
    u32 rest : 8;
};

/* A fruit tree under the Axe. */
struct GroundCellTree {
    u32 low : 20;
    u32 stage : 3;
    u32 hp : 4;
    u32 hardness : 3;
    u32 rest : 2;
};

/* The same 32 bits, every field in it, to clear them one by one. */
struct GroundCellClearView {
    u32 days : 6;
    u32 sun : 7;
    u32 water : 7;
    u32 stage : 3;
    u32 hp : 4;
    u32 hardness : 3;
    u32 rest : 2;
};

/* What is so of a cell (GroundCell::attr). */
enum GroundCellAttr {
    /* tilled (till); in the mines, dug (mine_dig): an exit ladder or stairs shows */
    FIELD_ATTR_TILLED = 0x01,
    FIELD_ATTR_WATERED = 0x02, /* watered today (water, a day of rain or drizzle; dry dries it) */
    FIELD_ATTR_PLANTED = 0x04, /* a crop, a tree or fallen fruit stands (plant, fruit_spread) */
    /* an object stands (object_place, block_place: debris, materials, fence pieces); on an empty
     * cell: a thrown stone or piece of wood is on its way there, and the cell is taken */
    FIELD_ATTR_OBSTACLE = 0x08,
    FIELD_ATTR_WITHERED = 0x10,  /* the crop withered */
    FIELD_ATTR_TREE_RING = 0x20, /* beside a fruit tree, its 3x3 ring (tree_ring_update) */
    /* a tree's fallen fruit (fruit_spread); the daily passes leave it */
    FIELD_ATTR_FALLEN_FRUIT = 0x40,
    /* no tool or placement works it: the rice field's banks, the small greenhouse's unused rows */
    FIELD_ATTR_UNWORKABLE = 0x80,
};

class GroundObject;
struct GroundCell {
    s8 type;
    s8 attr;          /* GroundCellAttr bits */
    u8 quality;       /* a crop's or tree's quality so far (the stages' gains) */
    u8 final_quality; /* its produce's quality, capped at 200 */
    union {
        struct {
            u32 : 20;
            u32 stage : 3; /* a plant's growth stage */
            u32 : 1;
            /* what is buried in a mine cell, if anything */
            u32 buried : 1;
            u32 buried_find : 7;
        };
        GroundCellCrop growth;
        GroundCellRock rock;
        GroundCellTree tree;
        GroundCellClearView clear;
        u32 raw;
    };
    GroundObject *object; /* what is drawn on the cell */

    inline void growth_counters_clear();                         /* ground.cpp */
    inline void buried_find_take(int find_kind, ItemStack *out); /* ground.cpp */
};
IOH_CHECK_SIZE(GroundCell, 0xC);

/* The fields' sizes in cells (Ground::grid_w / grid_h): a field's cells are stored row by row. */
enum GroundGridSize {
    RANCH_GRID_W = 53,
    RANCH_GRID_H = 17,
    GREENHOUSE_GRID_W = 16,
    GREENHOUSE_GRID_H = 17,
    /* the small greenhouse (MAP_GREENHOUSE_SMALL_ROOM): soil in rows 9..16 only (16 x 8) */
    GREENHOUSE_SMALL_FIRST_SOIL_ROW = 9,
    RICE_FIELD_GRID_W = 15,
    RICE_FIELD_GRID_H = 11,
    MINE_FLOOR_W = 13,
    MINE_FLOOR_H = 9,
    MINE_FLOOR_LARGE_W = 20,
    MINE_FLOOR_LARGE_H = 14
};

/* Where each field's grid starts, in world units: the first cell's middle is one cell width right
 * of X, and at Z itself. */
#define RANCH_GRID_X FX32_CONST(-111.801)
#define RANCH_GRID_Z FX32_CONST(-38.6885)
#define GREENHOUSE_GRID_X FX32_CONST(-44.4)
#define GREENHOUSE_GRID_Z FX32_CONST(-82.5)
#define RICE_FIELD_GRID_X FX32_CONST(-124.5)
#define RICE_FIELD_GRID_Z FX32_CONST(-30)
#define MINE_FLOOR_GRID_X FX32_CONST(-31.5)
#define MINE_FLOOR_GRID_Z (FX32_CONST(-31.5) + FX32_CONST(6.5))
#define MINE_FLOOR_LARGE_GRID_X FX32_CONST(-47.3)
#define MINE_FLOOR_LARGE_GRID_Z FX32_CONST(-42)

/* The rice field's banks, unworkable columns between its four paddies. */
enum RiceFieldBank {
    RICE_FIELD_BANK_1 = 3,
    RICE_FIELD_BANK_2 = 7,
    RICE_FIELD_BANK_3 = 11,
};

/* The fields' lengths in cells. */
enum GroundCellCount {
    RANCH_CELL_COUNT = RANCH_GRID_W * RANCH_GRID_H,
    GREENHOUSE_CELL_COUNT = GREENHOUSE_GRID_W * GREENHOUSE_GRID_H,
    RICE_FIELD_CELL_COUNT = RICE_FIELD_GRID_W * RICE_FIELD_GRID_H,
    MUSHROOM_LOG_COUNT = 6, /* the ranch's mushroom logs */
    MINE_FLOOR_CELL_COUNT = MINE_FLOOR_W * MINE_FLOOR_H,
    MINE_FLOOR_LARGE_CELL_COUNT = MINE_FLOOR_LARGE_W * MINE_FLOOR_LARGE_H
};

/* Indices from here are the ranch's mushroom logs instead of the grid's cells. */
#define MUSHROOM_LOG_INDEX 10000

/* How far off the screen (pixels) a cell's work effect still spawns (Ground's tool work). */
#define FIELD_EFFECT_MARGIN 32

/* How far off the screen (pixels) GroundObject::render still draws a cell: further past the left
 * and top edges than past the right and bottom ones. */
#define GROUND_OBJECT_MARGIN_BEFORE 96
#define GROUND_OBJECT_MARGIN_AFTER 64

/* A mushroom log's sprite (Ground::mushroom_log_sprites; rom/pics/GROUND_OBJECT/<name>_MATERIAL): S
 * once planted (FIELD_ATTR_PLANTED, not withered), W when watered. */
enum MushroomTimberSprite {
    MUSHROOM_TIMBER,     /* a mushroom log */
    MUSHROOM_S_TIMBER,   /* a planted mushroom log */
    MUSHROOM_W_TIMBER,   /* a watered mushroom log */
    MUSHROOM_S_W_TIMBER, /* a planted, watered mushroom log */
    MUSHROOM_TIMBER_SPRITE_COUNT
};

/* The saved fields the night's passes walk; the slots past the mushroom logs are empty. */
enum SavedGround {
    SAVED_GROUND_RANCH,
    SAVED_GROUND_GREENHOUSE,
    SAVED_GROUND_RICE_FIELD,
    SAVED_GROUND_MUSHROOM_LOGS,
    SAVED_GROUND_SLOTS = 6,
};

/* A crop's or tree's growth stages (GroundCellCrop::stage; how many a crop has is
 * cropData.bin's). */
#define CROP_STAGE_WITHERED 7    /* the daily growth pass's withered crop (FIELD_ATTR_WITHERED) */
#define FIELD_GROWTH_DAYS_MAX 63 /* GroundCellCrop::days' six bits */
/* A fruit tree's stages (tree_growth_sprite_create's BUD, FRUIT_TREE_1 / _2 sprites; the felled
 * yields). */
enum TreeStage {
    TREE_STAGE_BUD = 1,
    TREE_STAGE_SAPLING = 2,
    TREE_STAGE_YOUNG = 3,
    /* the grown tree, waiting for the season before its fruit's; back here when the fruit season
     * ends. Stage 5 waits for the fruit season, stage 6, the last, is the tree in fruit */
    TREE_STAGE_GROWN = 4,
};
#define TREE_HP 12      /* a planted fruit tree's hit points (GroundCellTree::hp) */
#define TREE_HARDNESS 3 /* and its hardness */
/* A grain's stages (Rice, Wheat, Soybean, Buckwheat: cropData.bin's six rows): the seed, four
 * sprouts, grown. */
enum GrainStage {
    GRAIN_STAGE_SEED = 0,
    GRAIN_STAGE_SPROUT_1 = 1,
    GRAIN_STAGE_SPROUT_2 = 2,
    GRAIN_STAGE_SPROUT_3 = 3,
    GRAIN_STAGE_SPROUT_4 = 4,
    GRAIN_STAGE_GROWN = 5,
};
/* A mushroom log's stages (cropData.bin's five rows): the seed, two sprouts, grown, then the regrow
 * stage a pick sends the log back to; passing the regrow stage makes it grown again. */
enum MushroomStage {
    MUSHROOM_STAGE_SEED = 0,
    MUSHROOM_STAGE_SPROUT_1 = 1,
    MUSHROOM_STAGE_SPROUT_2 = 2,
    MUSHROOM_STAGE_GROWN = 3,
    MUSHROOM_STAGE_REGROW = 4,
};
/* The soybean's stages: edamame to pick at the first two, dry soybeans at the last. */
enum SoybeanStage {
    SOYBEAN_STAGE_EDAMAME = 3,
    SOYBEAN_STAGE_EDAMAME_LATE = 4,
    SOYBEAN_STAGE_SOYBEANS = 5,
};

/* The neighborhoods the tools and the trees work on: a 3x3 block around a cell (a tree's ring, the
 * seeds' planting, the fruit's spread), a 2x2 object's block. */
#define FIELD_RING_SIDE 3
#define FIELD_BLOCK_SIDE 2
#define FIELD_BLOCK_CELLS 4

#define TARGET_MARK_COUNT                                                                          \
    561 /* more than any tool needs. Ground::target_marks: copies of the target mark's sprite */

/* The tools' work on a cell (Ground::tool_op_run's selector: sFieldToolOps' rows). */
enum FieldToolOp {
    FIELD_OP_UNTILL,
    FIELD_OP_TILL,
    FIELD_OP_WATER,
    FIELD_OP_PLANT,
    FIELD_OP_UNTILL_2, /* untill again */
    FIELD_OP_DRY,
    FIELD_OP_CELL_CLEAR,
    FIELD_OP_COUNT,
};

/* The ground of the map the player is on: a grid of cells and what grows or stands on them.
 * Indices from MUSHROOM_LOG_INDEX are the ranch's six mushroom logs. */
struct Ground : ObjectNode {
    Ground(struct FieldScene *scene, MapId map_id, int value);
    virtual ~Ground();
    virtual bool update();
    virtual void render(); /* ITCM */

    bool till(int index, int unused);
    bool dry(int index, int unused);
    bool water(int index, int amount);
    bool untill(int index, int unused);
    /* A `type` here is a CropType, a number because the cells keep it in a signed byte. */
    bool plant(int index, int type);
    bool cell_clear(int index, int unused);

    /* Free the objects, sprites and tables before the night's passes, which work on the saved
     * fields; the destructor then does nothing. In a mine the hole, ladder and stairs sprites are
     * left. */
    void release_tables();

    /* The tools' work, picking up, planting, placing and breaking. */
    bool mine_dig(int index, ItemStack *out);
    bool plant_3x3(int index, int type);
    bool item_take(int index, ItemStack *stack);
    bool cell_cut(int index, ItemStack *stack);
    bool tree_ring_update(int index, bool set, bool check);
    bool fruit_spread(int index, int count);
    bool place_material_item(int index, ItemStack *stack);
    bool object_place_if_free(int index, int type, bool over_obstacle);
    bool block_place_if_free(int index, int type);
    bool can_place_object(int index, int type, int over_obstacle);
    bool can_place_block(int index, int unused);
    bool object_place(int index, int type, int create_object);
    bool block_place(int index, int type, bool create_object);
    bool break_hit(int index, int strength, ItemStack *out);
    void break_object_hits_clear();
    void tool_op_run(int index, FieldToolOp operation, int value);
    void tool_op_run_at_point(VecFx32 *point, FieldToolOp operation, int value);
    bool target_marks_show(VecFx32 *point, ItemStack *stack, int facing, bool preview);
    void target_marks_hide();
    void target_mark_place(int *candidate, int *mark_count, bool preview);

    /* The night's passes: weather, growth and debris. */
    void daily_weather_pass();
    void cell_weather_update(int index, int saved_ground);
    void daily_growth_pass();
    void cell_growth_update(int index, int saved_ground);
    void debris_place_new_game();
    void debris_place_daily();
    void debris_place(bool new_game);

    /* The mine floors. */
    void mine_floor_build(MapId map_id);
    void mine_floor_reshuffle();
    bool mine_floor_ladder_place(int index);

    /* Which cell is where, and what the map's ground is made of. */
    bool point_in_area(VecFx32 *point);
    int index_at_point(VecFx32 *point);
    int find_at_touch(u16 *touch_x, u16 *touch_y);
    VecFx32 *position_at_index(int index);
    bool area_is_mine();
    bool ground_sprite_select(GroundCell *cell, CellSprite *sprite);
    void objects_create();
    bool is_field_area();
    void ground_init();
    void grid_set(int count, fx32 x, fx32 z, int w, int h)
    {
        cell_count = count;
        grid_x = x;
        grid_z = z;
        grid_w = w;
        grid_h = h;
    }

    /* Lookups in functions of their own (the animals call these); most give the same answers as
     * the inline ones below. */
    signed char cell_type_at(int index); /* -1 = none */
    u32 cell_hp_at_index(int index);
    int cell_stage_at(int index);
    signed char cell_attr_at(int index);
    int type_at_point(VecFx32 *point);
    bool is_cell_index_at(int index);
    /* Whether what stands at `point` stops a step: anything but grass, weeds, a seed or a tree
     * that has not sprouted yet (stage 0); an empty cell only when it is an obstacle. */
    bool point_blocks_step(VecFx32 *point);

    /* The cell lookups: -1 for the type and 0 for the rest outside the tables. */
    int count() const
    {
        return cell_count;
    }
    bool is_cell_index(int index) const
    {
        return index >= 0 && index < cell_count;
    }
    int cell_type(int index) const
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return -1;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return -1;
            return mushroom_logs[index - MUSHROOM_LOG_INDEX].type;
        }
        if (index < 0 || index >= count())
            return -1;
        return cells[index].type;
    }
    int cell_attr(int index) const
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return mushroom_logs[index - MUSHROOM_LOG_INDEX].attr;
        }
        if (index < 0 || index >= count())
            return 0;
        return cells[index].attr;
    }
    int cell_stage(int index) const
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return mushroom_logs[index - MUSHROOM_LOG_INDEX].stage;
        }
        if (index < 0 || index >= count())
            return 0;
        return cells[index].stage;
    }
    /* Whether something is buried in the cell, and what (MineFind). */
    int has_buried(int index)
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return mushroom_logs[index - MUSHROOM_LOG_INDEX].buried;
        }
        if (index < 0 || index >= count())
            return 0;
        return cells[index].buried;
    }
    int buried_find(int index)
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return mushroom_logs[index - MUSHROOM_LOG_INDEX].buried_find;
        }
        if (index < 0 || index >= count())
            return 0;
        return cells[index].buried_find;
    }
    VecFx32 *cell_position(int index) const
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return &mushroom_log_positions[index - MUSHROOM_LOG_INDEX];
        }
        if (index < 0 || index >= count())
            return 0;
        return &positions[index];
    }
    GroundCellScreenPos *screen_position(int index) const
    {
        if (index >= MUSHROOM_LOG_INDEX) {
            if (mushroom_logs == 0)
                return 0;
            if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
                return 0;
            return &mushroom_log_screen_positions[index - MUSHROOM_LOG_INDEX];
        }
        if (index < 0 || index >= count())
            return 0;
        return &screen_positions[index];
    }

    struct Map3d *map3d; /* the scene's map, cached by update */
    struct FieldScene *scene;
    int season; /* the calendar's, or STAT_GREENHOUSE_SEASON in the greenhouses */
    MapId map;
    /* the grid: its cells row by row, where it starts in world units (RANCH_GRID_X) and its size
     * in cells */
    GroundCell *cells;
    int cell_count;
    int grid_x;
    int grid_z;
    int grid_w;
    int grid_h;
    VecFx32 *positions;                    /* the cells' middles */
    GroundCellScreenPos *screen_positions; /* where render last drew them */
    bool released;                         /* release_tables ran, or the map has no cells */
    /* mine floor: where the player arrives */
    int arrival_x;
    int arrival_z;
    bool stairs_revealed; /* this floor's stairs down have been dug up */
    bool take_requested;  /* the next item_take takes the item, not only looks */
    /* the mushroom logs, NULL away from the ranch */
    GroundCell *mushroom_logs;
    VecFx32 *mushroom_log_positions;
    GroundCellScreenPos *mushroom_log_screen_positions;
    CellSprite *tilled_sprite; /* tilled soil; in a mine a dug cell */
    CellSprite *watered_sprite;
    CellSprite *mushroom_log_sprites[MUSHROOM_TIMBER_SPRITE_COUNT];
    CellSprite *ore_hole_sprite;   /* a pitfall */
    CellSprite *ore_ladder_sprite; /* the ladder up */
    CellSprite *ore_step_sprite;   /* the stairs down */
    u8 *ground_sprite_buffer;      /* the CellSprites render draws the soil with */
    u8 *mushroom_log_sprite_buffer;
    CellSprite *target_mark_template;
    CellSprite target_marks[TARGET_MARK_COUNT]; /* the squares that show what a tool will work */
    u8 unk_144E4;                               /* the constructor clears it; nothing reads it */
    /* the farthest a cell is drawn from the player */
    int draw_range_x;
    int draw_range_z;
    int unk_144F0;    /* the constructor's last argument; nothing reads it */
    int picked_index; /* where the last item was picked up */
    int unk_144F8;    /* the constructor clears it; nothing reads it */
};

IOH_CHECK_OFFSET(Ground, release, 0x10);
IOH_CHECK_OFFSET(Ground, map3d, 0x14);
IOH_CHECK_OFFSET(Ground, scene, 0x18);
IOH_CHECK_OFFSET(Ground, map, 0x20);
IOH_CHECK_OFFSET(Ground, cells, 0x24);
IOH_CHECK_OFFSET(Ground, cell_count, 0x28);
IOH_CHECK_OFFSET(Ground, grid_x, 0x2C);
IOH_CHECK_OFFSET(Ground, grid_z, 0x30);
IOH_CHECK_OFFSET(Ground, grid_w, 0x34);
IOH_CHECK_OFFSET(Ground, grid_h, 0x38);
IOH_CHECK_OFFSET(Ground, positions, 0x3C);
IOH_CHECK_OFFSET(Ground, screen_positions, 0x40);
IOH_CHECK_OFFSET(Ground, arrival_x, 0x48);
IOH_CHECK_OFFSET(Ground, arrival_z, 0x4C);
IOH_CHECK_OFFSET(Ground, take_requested, 0x51);
IOH_CHECK_OFFSET(Ground, mushroom_logs, 0x54);
IOH_CHECK_OFFSET(Ground, mushroom_log_positions, 0x58);
IOH_CHECK_OFFSET(Ground, mushroom_log_screen_positions, 0x5C);
IOH_CHECK_OFFSET(Ground, tilled_sprite, 0x60);
IOH_CHECK_OFFSET(Ground, ore_hole_sprite, 0x78);
IOH_CHECK_OFFSET(Ground, ore_ladder_sprite, 0x7C);
IOH_CHECK_OFFSET(Ground, ore_step_sprite, 0x80);
IOH_CHECK_OFFSET(Ground, ground_sprite_buffer, 0x84);
IOH_CHECK_OFFSET(Ground, draw_range_x, 0x144E8);
IOH_CHECK_OFFSET(Ground, draw_range_z, 0x144EC);
IOH_CHECK_OFFSET(Ground, picked_index, 0x144F4);
IOH_CHECK_OFFSET(Ground, released, 0x44);
IOH_CHECK_OFFSET(Ground, target_mark_template, 0x8C);
IOH_CHECK_OFFSET(Ground, target_marks, 0x90);
IOH_CHECK_OFFSET(Ground, unk_144E4, 0x144E4);
IOH_CHECK_SIZE(Ground, 0x144FC); /* its object pool's block size */

inline bool Ground::point_blocks_step(VecFx32 *point)
{
    int index = index_at_point(point);
    if (!is_cell_index_at(index))
        return false;

    switch (type_at_point(point)) {
    case CROP_GRASS:
    case CROP_WEEDS1:
    case CROP_WEEDS2:
        return false;
    case CROP_NONE:
        return (cell_attr_at(index) & FIELD_ATTR_OBSTACLE) != 0;
    }

    if (cell_stage_at(index) == 0 && cell_hp_at_index(index) == 0)
        return false;
    if (cell_stage_at(index) == 0 && crop_type_is_fruit_tree(cell_type_at(index)))
        return false;
    return true;
}

#endif
