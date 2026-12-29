/* The ground of a map: its cells, their objects and sprites, what the tools do to them, the night's
 * weather and growth, the debris, and the mine floors. */
#include "game/field/ground.hpp"

#include <nitro/gx/gx.h>

#include "common/effect_ids.hpp"
#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/map_ids.hpp"
#include "common/object_manager.hpp"
#include "common/region_box.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/development/StructureData.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/forage_types.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground_object.hpp"
#include "game/field/map3d.hpp"
#include "game/field/scene_camera.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/game_state_record_banks.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_stack.hpp"
#include "game/mines/mine_tables.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/debug/debug_print.hpp"
#include "system/math/random.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A felled fruit tree's lumber, times its yield (break_hit): a bud's, a sapling's or young tree's,
 * a grown one's. */
#define TREE_YIELD_BUD 2
#define TREE_YIELD_YOUNG 3
#define TREE_YIELD_GROWN 6
#define TREE_SEASON_END_QUALITY_LOSS 34 /* a grown tree's quality lost when its fruit season ends */
/* fruit_spread: the cells a fruit can fall on, beside and below the tree */
#define FRUIT_DROP_CELLS 5

/* What comes out of the ground or a rock in a mine: its quality is the base plus half the floor,
 * less a random loss; its size is random from the minimum up. */
#define MINE_MINERAL_QUALITY_BASE 100
#define MINE_MINERAL_QUALITY_LOSS_MAX 50
#define MINE_MINERAL_SIZE_MIN 100
/* ground_sprite_buffer: render()'s ground sprites, one CellSprite each */
#define GROUND_SPRITE_CAPACITY 256
#define GROUND_SPRITE_BUFFER_SIZE (GROUND_SPRITE_CAPACITY * sizeof(CellSprite))
#define TARGET_MARK_ALPHA 12 /* the target marks' alpha (of 31) */

/* How often a mushroom log can be picked before it is used up. */
#define SHIITAKE_PICKS 50
#define TOADSTOOL_PICKS 30
#define MATSUTAKE_PICKS 20

#define GRID_EDGE FX32_CONST(2.2)           /* from a grid's start to its first column's edge */
#define EFFECT_2X2_OFFSET_X FX32_CONST(2.2) /* from a 2x2 object's first cell to its middle */
/* The rice field's four paddies along x, a bank between each two; the first starts at the grid's
 * corner. */
#define RICE_PADDY_WIDTH FX32_CONST(18)
#define RICE_PADDY_2_LEFT FX32_CONST(-89.0999)
#define RICE_PADDY_2_RIGHT FX32_CONST(-66.7)
#define RICE_PADDY_3_LEFT FX32_CONST(-51.7)
#define RICE_PADDY_3_RIGHT FX32_CONST(-29.3)
#define RICE_PADDY_4_LEFT FX32_CONST(-14.3)
#define RICE_PADDY_4_RIGHT FX32_CONST(8.0999)
/* find_at_touch, in pixels: how near a touch must be to a cell, and how far left of and above its
 * ground point a cell is aimed at */
#define CELL_TOUCH_REACH 22
#define CELL_TOUCH_LEFT 10
#define CELL_TOUCH_UP 11
/* tree_ring_update: a cell from here back lies above the grid; -1 is still a row's left cell,
 * just outside it */
#define TREE_RING_ROW_ABOVE_GRID (-2)

/* A storm night's damage tally (RecordsObject::storm_damage_add, debris_place): the night, each
 * piece of debris placed, each cell untilled. */
#define STORM_DAMAGE_NIGHT 20
#define STORM_DAMAGE_DEBRIS 3
#define STORM_DAMAGE_UNTILLED 2

// --------------------
// DATA
// --------------------

/* The tools' work on a cell, by the tool's selector (tool_op_run). */
static bool (Ground::*sFieldToolOps[FIELD_OP_COUNT])(int, int) = {
    /* FIELD_OP_UNTILL */ &Ground::untill,
    /* FIELD_OP_TILL */ &Ground::till,
    /* FIELD_OP_WATER */ &Ground::water,
    /* FIELD_OP_PLANT */ &Ground::plant,
    /* FIELD_OP_UNTILL_2 */ &Ground::untill,
    /* FIELD_OP_DRY */ &Ground::dry,
    /* FIELD_OP_CELL_CLEAR */ &Ground::cell_clear,
};
IOH_CHECK_COUNT(sFieldToolOps, FIELD_OP_COUNT);

// --------------------
// FUNCTIONS
// --------------------

/* The season (before 6:00 still yesterday's); then, on a map with cells, the sprites, the target
 * marks and the objects. A map without cells keeps an empty Ground. */
Ground::Ground(FieldScene *scene, MapId map_id, int value)
{
    GameDate today;
    GameDate date;
    int before_day_start;
    int i;

    map3d = 0;
    this->scene = scene;
    map = map_id;
    cells = 0;
    cell_count = 0;
    grid_x = 0;
    grid_z = 0;
    grid_w = 0;
    grid_h = 0;
    positions = 0;
    screen_positions = 0;
    released = 0;
    arrival_x = 0;
    arrival_z = 0;
    stairs_revealed = 0;
    take_requested = 0;
    mushroom_logs = 0;
    mushroom_log_positions = 0;
    mushroom_log_screen_positions = 0;
    tilled_sprite = 0;
    watered_sprite = 0;
    ground_sprite_buffer = 0;
    mushroom_log_sprite_buffer = 0;
    target_mark_template = 0;
    unk_144E4 = 0;
    draw_range_x = 0;
    draw_range_z = 0;
    unk_144F0 = value;
    picked_index = -1;
    unk_144F8 = 0;
    GroundObject::set_context(this);

    if (map == MAP_GREENHOUSE_SMALL_ROOM || map == MAP_GREENHOUSE_XL_ROOM) {
        season = GameState::instance()->stat_get(STAT_GREENHOUSE_SEASON);
    } else {
        static const signed char day_start[] = {6, 0};
        Clock *now = game_clock_get();
        int fixed = game_clock_hhmm_to_seconds((signed char *)day_start);
        before_day_start = fixed > game_clock_hhmm_to_seconds(&now->hour);
        game_date_get(&date);
        today = date;
        today.day = (before_day_start == 1) ? today.day - 1 : today.day;
        if (before_day_start && today.day == -1) {
            today.day = SEASON_DAY_COUNT - 1;
            if (today.season != SEASON_SPRING) {
                today.season--;
            } else {
                today.season = SEASON_WINTER;
            }
        }
        season = today.season;
    }
    crop_season_set(season);

    if (map == MAP_RANCH_AREA || map == MAP_RICE_FIELD_AREA ||
        (unsigned int)(map - MAP_GREENHOUSE_SMALL_ROOM) <=
            MAP_MINEE_ROOM - MAP_GREENHOUSE_SMALL_ROOM) {
        released = 0;
    } else {
        released = 1;
        return;
    }

    {
        VecFx32 zero = {0, 0, 0};
        if (map == MAP_RICE_FIELD_AREA) {
            tilled_sprite =
                sprite_create_world_files("rom/pics/GROUND_OBJECT/PLOW_RICE_FIELD.NCBR",
                                          "rom/pics/GROUND_OBJECT/PLOW_RICE_FIELD.NCLR", zero, 0);
        } else {
            tilled_sprite =
                sprite_create_world_files("rom/pics/GROUND_OBJECT/PLOW_GROUND.NCBR",
                                          "rom/pics/GROUND_OBJECT/PLOW_GROUND.NCLR", zero, 0);
        }
        watered_sprite =
            sprite_create_world_files("rom/pics/GROUND_OBJECT/PLOW_WATER_GROUND.NCBR",
                                      "rom/pics/GROUND_OBJECT/PLOW_WATER_GROUND.NCLR", zero, 0);
        target_mark_template = sprite_create_world_files(
            "rom/pics/GROUND_OBJECT/ITA.NCBR", "rom/pics/GROUND_OBJECT/ITA.NCLR", zero,
            CELL_SPRITE_TINTED | CELL_SPRITE_PROJECTED);

        for (i = 0; i < TARGET_MARK_COUNT; i++) {
            target_marks[i] = *target_mark_template;
            target_marks[i].draw_flags |= CELL_SPRITE_HIDDEN;
        }
    }

    ground_init();
    if (this->scene->event_id != EVENT_FESTIVAL_IN_YOUR_HONOR) {
        crop_season_gfx_load();
        ground_object_others_gfx_load();
        ground_object_tree_gfx_load();
        ground_object_mushroom_gfx_load();
        ground_object_break_gfx_load();
        objects_create();
        crop_season_gfx_release();
        ground_object_others_gfx_release();
        ground_object_tree_gfx_release();
        ground_object_mushroom_gfx_release();
        ground_object_break_gfx_release();
    }
    draw_range_x = FX32_CONST(30);
    draw_range_z = FX32_CONST(38);
}

Ground::~Ground()
{
    int i;

    if (!released) {
        g_object_manager.pool[POOL_GROUND_OBJECT]->release_all();
        for (i = 0; i < cell_count; i++) {
            if (cells[i].object != 0)
                cells[i].object = 0;
        }
        CellSprite::destroy(tilled_sprite);
        CellSprite::destroy(watered_sprite);
        CellSprite::destroy(target_mark_template);
        if (area_is_mine()) {
            CellSprite::destroy(ore_hole_sprite);
            CellSprite::destroy(ore_ladder_sprite);
            CellSprite::destroy(ore_step_sprite);
        }
        delete[] positions;
        delete[] screen_positions;
        delete[] ground_sprite_buffer;
        if (mushroom_logs != 0) {
            CellSprite::destroy(mushroom_log_sprites[MUSHROOM_TIMBER]);
            CellSprite::destroy(mushroom_log_sprites[MUSHROOM_S_TIMBER]);
            CellSprite::destroy(mushroom_log_sprites[MUSHROOM_W_TIMBER]);
            CellSprite::destroy(mushroom_log_sprites[MUSHROOM_S_W_TIMBER]);
            delete[] mushroom_log_positions;
            delete[] mushroom_log_screen_positions;
            delete[] mushroom_log_sprite_buffer;
        }
    }
}

/* Free the objects, sprites and tables early, before a night's passes point `cells` at the saved
 * fields. The mushroom logs' cells keep their dead `object`, and in a mine the hole, ladder and
 * stairs sprites are not freed: with `released` set, the destructor skips them too. */
void Ground::release_tables()
{
    int i;

    released = 1;
    g_object_manager.pool[POOL_GROUND_OBJECT]->release_all();
    for (i = 0; i < cell_count; i++) {
        GroundCell *cell = &cells[i];
        if (cell->object != 0)
            cell->object = 0;
    }
    CellSprite::destroy(tilled_sprite);
    CellSprite::destroy(watered_sprite);
    CellSprite::destroy(target_mark_template);
    delete[] positions;
    delete[] screen_positions;
    delete[] ground_sprite_buffer;
    if (mushroom_logs != 0) {
        CellSprite::destroy(mushroom_log_sprites[MUSHROOM_TIMBER]);
        CellSprite::destroy(mushroom_log_sprites[MUSHROOM_S_TIMBER]);
        CellSprite::destroy(mushroom_log_sprites[MUSHROOM_W_TIMBER]);
        CellSprite::destroy(mushroom_log_sprites[MUSHROOM_S_W_TIMBER]);
        delete[] mushroom_log_positions;
        delete[] mushroom_log_screen_positions;
        delete[] mushroom_log_sprite_buffer;
    }
}

/* Cache the scene's map; on the ranch, find the mushroom logs' places in the model once. */
bool Ground::update()
{
    map3d = scene->map3d;
    if (map3d == 0)
        return true;
    if (map == MAP_RANCH_AREA && mushroom_log_positions == 0) {
        mushroom_log_positions = new ("ground.cpp(327)") VecFx32[MUSHROOM_LOG_COUNT];
        {
            char *names[] = {"musa", "musb", "musc", "musd", "muse", "musf"};
            int i;

            for (i = 0; i < MUSHROOM_LOG_COUNT; i++)
                mushroom_log_positions[i] = map3d->locator_position(names[i]);
        }
    }
    return true;
}

static inline fx32 ground_abs(fx32 value)
{
    return value < 0 ? -value : value;
}

#include <nitro/itcm_begin.h>

/* Draw the soil, the target marks and the mushroom logs near the player (without one, near the
 * camera). A cell's place on the screen is kept for the tools' effects. */
void Ground::render()
{
    VecFx32 center = {0, 0, 0};

    if (scene->player == 0) {
        if (scene->camera == 0)
            return;
        center = scene->camera->position;
    } else {
        center = *scene->player->pos();
    }

    if (released)
        return;
    if (!is_field_area())
        return;

    // the soil
    int used = 0;
    for (int i = 0; i < cell_count; i++) {
        VecFx32 *position = &positions[i];
        GroundCellScreenPos *screen_pos = &screen_positions[i];
        fx32 dx = center.x - position->x;
        fx32 dz = center.z - position->z;
        if (ground_abs(dx) > draw_range_x || ground_abs(dz) > draw_range_z) {
            screen_pos->x = -128;
            screen_pos->y = -128;
            continue;
        }

        GroundCell *cell = &cells[i];
        CellSprite *sprite = &reinterpret_cast<CellSprite *>(ground_sprite_buffer)[used];
        if (!ground_sprite_select(cell, sprite))
            continue;

        int x, y;
        world_to_screen(position, &x, &y);
        screen_pos->x = x;
        screen_pos->y = y;
        sprite->world.x = position->x;
        sprite->world.y = position->y;
        sprite->world.z = position->z;
        sprite->rect.x = screen_pos->x;
        sprite->rect.y = screen_pos->y;

        if ((cell->attr & FIELD_ATTR_OBSTACLE) || (cell->attr & FIELD_ATTR_FALLEN_FRUIT))
            continue;
        sprite->draw_flags_clear(CELL_SPRITE_WORLD);
        sprite->draw_flags_clear(CELL_SPRITE_HIDDEN);
        sprite->draw_flags_set(CELL_SPRITE_WORLD_DEPTH);
        if (area_is_mine()) {
            sprite->set_z(sprite->world.z - FX32_CONST(5));
            BillboardDrawList::instance()->submit(sprite);
        } else {
            sprite->set_z(sprite->world.z - FX32_CONST(18));
            /* no soil in Winter where nothing grows, nor under the grass's stub */
            if (!(season == SEASON_WINTER && cell->type == -1) &&
                !(season == SEASON_WINTER && cell->type == CROP_GRASS)) {
                BillboardDrawList::instance()->submit(sprite);
            }
        }
        used++;
        /* The test comes one sprite late: the one past the buffer's end is already written. That
         * can't happen here: the draw range lets far fewer cells through. */
        if (used > GROUND_SPRITE_CAPACITY)
            break;
    }

    // the target marks that are shown
    for (int i = 0; i < ARRAY_COUNT(target_marks); i++) {
        if (!(target_marks[i].draw_flags & CELL_SPRITE_HIDDEN)) {
            fx32 dx = center.x - target_marks[i].world.x;
            fx32 dz = center.z - target_marks[i].world.z;
            if (ground_abs(dx) <= draw_range_x && ground_abs(dz) <= draw_range_z) {
                target_marks[i].draw_flags_set(CELL_SPRITE_WORLD_DEPTH);
                target_marks[i].set_z(target_marks[i].world.z);
                BillboardDrawList::instance()->submit(&target_marks[i]);
            }
        }
    }

    // the mushroom logs
    if (mushroom_logs == 0)
        return;
    for (int i = 0; i < MUSHROOM_LOG_COUNT; i++) {
        VecFx32 *position = &mushroom_log_positions[i];
        GroundCellScreenPos *screen_pos = &mushroom_log_screen_positions[i];
        fx32 dx = center.x - position->x;
        fx32 dz = center.z - position->z;
        if (ground_abs(dx) > draw_range_x || ground_abs(dz) > draw_range_z) {
            screen_pos->x = -128;
            screen_pos->y = -128;
            continue;
        }

        CellSprite *sprite = &reinterpret_cast<CellSprite *>(mushroom_log_sprite_buffer)[i];
        GroundCell *cell = &mushroom_logs[i];
        if (cell->attr & FIELD_ATTR_WATERED) {
            if ((cell->attr & FIELD_ATTR_PLANTED) && !(cell->attr & FIELD_ATTR_WITHERED))
                *sprite = *mushroom_log_sprites[MUSHROOM_S_W_TIMBER];
            else
                *sprite = *mushroom_log_sprites[MUSHROOM_W_TIMBER];
        } else {
            if ((cell->attr & FIELD_ATTR_PLANTED) && !(cell->attr & FIELD_ATTR_WITHERED))
                *sprite = *mushroom_log_sprites[MUSHROOM_S_TIMBER];
            else
                *sprite = *mushroom_log_sprites[MUSHROOM_TIMBER];
        }
        sprite->draw_flags |= CELL_SPRITE_LIT;

        int x, y;
        world_to_screen(position, &x, &y);
        screen_pos->x = x;
        screen_pos->y = static_cast<s16>(y) - 12;
        sprite->world.x = position->x;
        sprite->world.y = position->y;
        sprite->world.z = position->z;
        sprite->rect.x = screen_pos->x;
        sprite->rect.y = screen_pos->y;
        sprite->draw_flags_clear(CELL_SPRITE_WORLD);
        sprite->draw_flags_clear(CELL_SPRITE_HIDDEN);
        sprite->draw_flags_set(CELL_SPRITE_WORLD_DEPTH);
        sprite->set_z(sprite->world.z);
        BillboardDrawList::instance()->submit(sprite);
    }
}

#include <nitro/itcm_end.h>

/* A plant's days, sun and water count from the start of its stage. */
inline void GroundCell::growth_counters_clear()
{
    growth.days = 0;
    growth.sun = 0;
    growth.water = 0;
}

/* Till a cell: a seed or cut grass on it is lost. Not in Winter, nor on an obstacle or
 * unworkable ground. On a mushroom log, clear what was sown. */
bool Ground::till(int index, int unused)
{
    bool result;
    GroundCell *cell;
    int attr;
    int stage;

    if (!area_is_mine() && this->season == SEASON_WINTER) {
        return false;
    }

    if (index >= MUSHROOM_LOG_INDEX) {
        cell = &this->mushroom_logs[index - MUSHROOM_LOG_INDEX];
        if (cell->stage) {
            return false;
        }
        cell_clear(index, -1);
        return true;
    }

    if (index >= this->cell_count) {
        return false;
    }
    if (index < 0) {
        return false;
    }
    cell = &this->cells[index];
    attr = cell->attr;
    if (attr & FIELD_ATTR_OBSTACLE) {
        return false;
    }
    if (attr & FIELD_ATTR_UNWORKABLE) {
        return false;
    }

    if (has_buried(index)) {
        if (buried_find(index) == MINE_FIND_HOLE && (attr & FIELD_ATTR_TILLED)) {
            return false;
        }
    }

    result = true;
    if (attr & FIELD_ATTR_TILLED) {
        if (cell->type == -1) {
            result = false;
        }
    }

    stage = cell->stage;
    if (stage == 0 || (cell->type == CROP_GRASS && stage == 1)) {
        cell_clear(index, -1);
    }

    cell->attr |= FIELD_ATTR_TILLED;

    /* The greenhouses have a roof: rain waters any other field's new tilling at once. */
    if (this->map != MAP_GREENHOUSE_SMALL_ROOM && this->map != MAP_GREENHOUSE_XL_ROOM) {
        if (weather_get(0) == WEATHER_RAIN || weather_get(0) == WEATHER_DRIZZLE) {
            cell->attr |= FIELD_ATTR_WATERED;
        }
    }
    return result;
}

/* What lies buried in a mine cell goes to `out`: the deeper the floor, the better. */
inline void GroundCell::buried_find_take(int find_kind, ItemStack *out)
{
    short item = mine_find_to_item(find_kind);
    out->item_id = item;
    if (out->item_id != -1) {
        unsigned int floor;
        unsigned int quality_loss;
        int mineral_quality;

        out->count = 1;
        floor = GameState::instance()->stat_get(STAT_MINE_FLOOR);
        quality_loss = rand_range(0, MINE_MINERAL_QUALITY_LOSS_MAX);
        mineral_quality = (floor >> 1) + MINE_MINERAL_QUALITY_BASE - quality_loss;
        if (mineral_quality > ITEM_GRADE_MAX)
            mineral_quality = ITEM_GRADE_MAX;
        out->quality = mineral_quality;
        out->size = rand_range(MINE_MINERAL_SIZE_MIN, ITEM_GRADE_MAX);
        out->freshness = ITEM_GRADE_MAX;
    }
    buried = 0;
    buried_find = MINE_FIND_NONE;
}

/* Dig a mine cell; what lay there goes to `out`. */
bool Ground::mine_dig(int index, ItemStack *out)
{
    GroundCell *cell;
    int find_kind;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    cell = &cells[index];
    if (cell->attr & FIELD_ATTR_OBSTACLE)
        return false;
    if (cell->attr & FIELD_ATTR_TILLED)
        return false;
    find_kind = mine_buried_find(cell->buried, cell->buried_find);
    if (find_kind == MINE_FIND_STAIRS) {
        /* Only one way down opens on a floor, however many are buried: a later one is emptied. */
        if (!stairs_revealed) {
            stairs_revealed = 1;
        } else {
            cell->buried = 0;
        }
    } else if (find_kind >= MINE_FIND_COIN && find_kind <= MINE_FIND_GOLD_COIN) {
        cell->buried_find_take(find_kind, out);
    } else if (find_kind == MINE_FIND_BLACK_GRASS || find_kind == MINE_FIND_LITHOGRAPH) {
        cell->buried_find_take(find_kind, out);
    }
    cell->attr |= FIELD_ATTR_TILLED;
    return true;
}

bool Ground::dry(int index, int unused)
{
    GroundCell *cell;

    if (index < 0) {
        return false;
    }
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT) {
            return false;
        }
        cell = &this->mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= this->cell_count) {
            return false;
        }
        cell = &this->cells[index];
    }
    cell->attr &= ~FIELD_ATTR_WATERED;
    return true;
}

/* Water a cell; what grows there takes up `amount`. Returns whether it was dry. */
bool Ground::water(int index, int amount)
{
    GroundCell *cell;
    unsigned int level;

    if (area_is_mine())
        return false;
    if (amount <= 0)
        return false;
    if (index < 0)
        return false;
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return false;
        cell = &this->mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= this->cell_count)
            return false;
        cell = &this->cells[index];
    }
    if (cell->attr & FIELD_ATTR_OBSTACLE)
        return false;
    if (index < MUSHROOM_LOG_INDEX) {
        if (index >= this->cell_count)
            return false;
        if (!(cell->attr & FIELD_ATTR_TILLED))
            return false;
    }
    if (cell->attr & FIELD_ATTR_PLANTED) {
        level = cell->growth.water + amount;
        if (level >= 0x7f)
            cell->growth.water = 0x7f;
        else
            cell->growth.water = level;
    }
    if (cell->attr & FIELD_ATTR_WATERED)
        return false;
    if (index < 0)
        return false;
    cell->attr |= FIELD_ATTR_WATERED;
    return true;
}

/* Untill a cell where nothing stands: turn its tilled soil back. */
bool Ground::untill(int index, int unused)
{
    GroundCell *cell;

    if (index >= MUSHROOM_LOG_INDEX) {
        return false;
    }
    if (index >= this->cell_count) {
        return false;
    }
    if (index < 0) {
        return false;
    }
    cell = &this->cells[index];
    if (cell->attr == 0) {
        return false;
    }
    if (cell->attr & FIELD_ATTR_PLANTED) {
        return false;
    }
    if (cell->attr & FIELD_ATTR_OBSTACLE) {
        return false;
    }
    /* A cell that is unworkable and also in a tree's ring loses FIELD_ATTR_UNWORKABLE: e.g. the
     * small greenhouse's last closed row, above a tree in the first open one. */
    if (cell->attr & FIELD_ATTR_TREE_RING) {
        cell->attr = 0;
        cell->attr |= FIELD_ATTR_TREE_RING;
    } else if (cell->attr & FIELD_ATTR_UNWORKABLE) {
        cell->attr = 0;
        cell->attr |= FIELD_ATTR_UNWORKABLE;
    } else {
        cell->attr = 0;
    }
    return true;
}

/* Plant `type` on a cell, or sow it on the block around it; mushrooms go on the logs. Sowing a
 * block also returns true when no cell of it took the seed. */
bool Ground::plant(int index, int type)
{
    GroundCell *cell;
    VecFx32 *pos;
    int i;

    if (area_is_mine())
        return false;
    if (this->season == SEASON_NONE)
        return false;

    if (crop_type_is_mushroom(type)) {
        if (index >= MUSHROOM_LOG_INDEX) {
            i = index - MUSHROOM_LOG_INDEX;
            cell = &this->mushroom_logs[i];
            pos = &this->mushroom_log_positions[i];
            if (cell->attr & FIELD_ATTR_PLANTED)
                return false;
            cell->type = (s8)type;
            cell->growth_counters_clear();
            cell->growth.stage = 0;
            cell->quality = 0;
            cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                GroundObject(pos->x, pos->y, pos->z, index, this->map);
            cell->attr |= FIELD_ATTR_PLANTED;
            return true;
        }
        return false;
    }

    if (index < 0)
        return false;

    if (type == CROP_RICE) {
        if (this->map != MAP_RICE_FIELD_AREA)
            return false;
    } else {
        if (this->map == MAP_RICE_FIELD_AREA)
            return false;
    }

    /* Vegetables, grass and grain are sown over the block around the cell, a tree takes the one
     * cell. */
    if (type <= CROP_BELL_PEPPER || type >= CROP_GRASS)
        return plant_3x3(index, type);

    if (crop_type_is_mushroom(type)) {
        if (index < MUSHROOM_LOG_INDEX)
            return false;
    }

    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return false;
        i = index - MUSHROOM_LOG_INDEX;
        cell = &this->mushroom_logs[i];
    } else {
        if (index >= this->cell_count)
            return false;
        cell = &this->cells[index];
    }
    pos = &this->positions[index];

    if (!crop_type_can_plant_now(type))
        return false;
    if (cell->attr == 0)
        return false;
    if (!(cell->attr & FIELD_ATTR_TILLED))
        return false;
    if (cell->attr & FIELD_ATTR_TREE_RING)
        return false;
    if (cell->attr & FIELD_ATTR_PLANTED)
        return false;
    if (cell->attr & FIELD_ATTR_OBSTACLE)
        return false;

    /* A tree needs room: none of its eight neighbors may lie in another tree's ring. This call
     * only checks. */
    if (crop_type_is_fruit_tree(type)) {
        if (!tree_ring_update(index, 1, 1))
            return false;
    }

    cell->type = (s8)type;
    cell->growth_counters_clear();
    cell->growth.stage = 0;
    cell->quality = 0;
    cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
        GroundObject(pos->x, pos->y, pos->z, index, this->map);
    cell->attr |= FIELD_ATTR_PLANTED;

    if (crop_type_is_fruit_tree(type)) {
        tree_ring_update(index, 1, 0);
        cell->tree.hp = TREE_HP;
        cell->tree.hardness = TREE_HARDNESS;
    }
    return true;
}

/* Plant `type` on every tilled, empty cell of the 3x3 block around `index` that no tree's ring
 * covers. Returns true also when no cell took the seed. */
bool Ground::plant_3x3(int index, int type)
{
    int pos;
    int row;
    int k;
    GroundCell *cell;
    VecFx32 *position;
    int stride;
    int start;
    int start_row;
    int count;
    int rows_done;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    cell = &cells[index];
    if (cell->attr & FIELD_ATTR_UNWORKABLE)
        return false;
    if (!crop_type_can_plant_now(type))
        return false;

    /* row: the row each row of the block must stay in. At the grid's left or right edge the
     * cells past it would otherwise wrap to the next row's far end. */
    stride = grid_w;
    start = index - stride;
    pos = start - 1;
    row = pos / stride;
    start_row = start / stride;
    if (row < start_row)
        row = start_row;
    if (pos < 0)
        row = 0;
    count = 0;
    rows_done = 0;

    do {
        for (k = 0; k < FIELD_RING_SIDE; k++) {
            if (pos <= -2)
                break;
            count = k + 1;
            if (pos < 0) {
                pos++;
                continue;
            }
            if (pos < row * grid_w || pos > grid_w * (row + 1) - 1) {
                pos++;
                continue;
            }
            if (pos >= cell_count)
                break;
            cell = &cells[pos];
            {
                position = &positions[pos];
                s8 attr = cell->attr;
                if (!(attr & FIELD_ATTR_TILLED) || (attr & FIELD_ATTR_TREE_RING) ||
                    (attr & FIELD_ATTR_OBSTACLE) || (attr & FIELD_ATTR_PLANTED) ||
                    (attr & FIELD_ATTR_UNWORKABLE)) {
                    pos++;
                    continue;
                }
                cell->type = (s8)type;
                cell->growth_counters_clear();
                cell->growth.stage = 0;
                if (crop_type_is_mushroom(type))
                    cell->growth.picks_left = 0;
                /* New wheat gets through one season start (cell_growth_update). */
                if (type == CROP_WHEAT)
                    cell->growth.season_start_spared = 1;
                cell->quality = 0;
                cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                    GroundObject(position->x, position->y, position->z, pos, map);
                cell->attr |= FIELD_ATTR_PLANTED;
            }
            pos++;
        }

        pos -= count;
        if (pos >= -1)
            row++;
        pos += grid_w;
        if (pos >= cell_count)
            break;
        rows_done++;
    } while (rows_done < FIELD_RING_SIDE);

    return true;
}

/* Empty a cell and let its object go. The tilling stays, and so does what is buried in a mine
 * cell. */
bool Ground::cell_clear(int index, int unused)
{
    GroundCell *cell;
    int type;

    if (index < 0)
        return false;
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return false;
        cell = &this->mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= this->cell_count)
            return false;
        cell = &this->cells[index];
    }
    type = cell->type;
    if (cell->attr == 0)
        return false;
    if (cell->object != 0)
        cell->object->set_done();
    cell->type = -1;
    if (crop_type_is_mushroom(type)) {
        cell->growth_counters_clear();
        cell->growth.stage = 0;
        cell->growth.picks_left = 0;
        cell->growth.season_start_spared = 0;
    } else if (crop_type_is_break_object(type) || crop_type_is_mine_rock(type)) {
        cell->rock.hp = 0;
        cell->rock.hardness = 0;
        cell->rock.origin = 0;
        cell->rock.hit = 0;
    } else {
        cell->clear.days = 0;
        cell->clear.sun = 0;
        cell->clear.water = 0;
        cell->clear.stage = 0;
        cell->clear.hp = 0;
        cell->clear.hardness = 0;
        cell->clear.rest = 0;
    }
    cell->quality = 0;
    cell->final_quality = 0;
    cell->object = 0;
    cell->attr &= ~FIELD_ATTR_PLANTED;
    cell->attr &= ~FIELD_ATTR_OBSTACLE;
    cell->attr &= ~FIELD_ATTR_FALLEN_FRUIT;
    cell->attr &= ~FIELD_ATTR_WITHERED;
    if (crop_type_is_fruit_tree(type))
        tree_ring_update(index, 0, 0);
    return true;
}

/* Describe what can be picked up from the cell in `stack`; with take_requested set, also take it
 * (returns true). A crop must be ripe (soybeans from the edamame stage on), a tree is never
 * taken. */
bool Ground::item_take(int index, ItemStack *stack)
{
    GroundCell *cell;
    GroundCellScreenPos *screen_pos;

    if (index < 0)
        return false;
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return false;
        cell = &mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= cell_count)
            return false;
        cell = &cells[index];
    }

    if (cell->attr & FIELD_ATTR_WITHERED)
        return false;
    /* never holds: a stage is at most 7 */
    if (cell->growth.stage == 0x7f)
        return false;
    if (cell->type == -1)
        return false;
    if (cell->object == 0)
        return false;
    if (crop_type_is_fruit_tree(cell->type))
        return false;

    if (!crop_type_is_fruit(cell->type) && cell->type != CROP_SOYBEAN &&
        !crop_type_is_pickup_item(cell->type)) {
        if (!crop_stage_max_check(cell->type, (s8)cell->growth.stage))
            return false;
    }

    /* The items list the produce in the crops' order; a fruit is its tree's. */
    if (crop_type_is_fruit(cell->type)) {
        stack->item_id = crop_fruit_to_tree_type(cell->type) + (ITEM_TURNIP - CROP_TURNIP);
        stack->quality = cell->final_quality;
        stack->size = ITEM_GRADE_MAX;
        stack->freshness = ITEM_GRADE_MAX;
    } else if (!crop_type_is_pickup_item(cell->type)) {
        if (crop_type_is_grass_or_grain(cell->type)) {
            if (cell->type == CROP_GRASS) {
                stack->item_id = ITEM_FODDER;
            } else if (cell->type == CROP_SOYBEAN) {
                switch (cell->growth.stage) {
                case SOYBEAN_STAGE_EDAMAME:
                    stack->item_id = ITEM_EDAMAME;
                    break;
                case SOYBEAN_STAGE_EDAMAME_LATE:
                    stack->item_id = ITEM_EDAMAME;
                    break;
                case SOYBEAN_STAGE_SOYBEANS:
                    stack->item_id = ITEM_RAW_SOYBEANS;
                    break;
                default:
                    return false;
                }
            } else {
                switch (cell->type) {
                case CROP_RICE:
                    stack->item_id = ITEM_RAW_RICE;
                    break;
                case CROP_WHEAT:
                    stack->item_id = ITEM_RAW_WHEAT;
                    break;
                case CROP_BUCKWHEAT:
                    stack->item_id = ITEM_RAW_BUCKWHEAT;
                    break;
                }
            }

            /* the cut effect, when the cell is on the screen */
            screen_pos = screen_positions;
            if (screen_pos[index].x >= 0 && screen_pos[index].x <= GX_LCD_SIZE_X &&
                screen_pos[index].y >= 0 && screen_pos[index].y <= GX_LCD_SIZE_Y) {
                int effect = crop_type_cut_or_break_effect(cell->type, 0);
                if (effect == EFFECT_SICKLE_SWING_GLASS) {
                    Player *player = scene->player;
                    if (player != 0) {
                        u16 angle = (u16)(player->facing_direction / FACINGS_PER_DIRECTION);
                        EffectManager::instance()->spawn(effect, positions[index].x,
                                                         positions[index].y, positions[index].z, 2,
                                                         0, 0, angle);
                    }
                }
            }
        } else {
            stack->item_id = cell->type + (ITEM_TURNIP - CROP_TURNIP);
        }

        stack->quality = cell->final_quality;
        /* Size grows the longer a crop stands: 100, plus 100 over the days left in its stage. */
        /* BUG: no day may be left: soybeans picked at an edamame stage, whose sun or water is
         * still short of the next stage, stand at the stage's days, and the divisor is 0. The
         * runtime's division then gives back the dividend, so the size is 200, as on the last
         * day. A mushroom left on its log for all its stage's days does the same. */
        stack->size =
            (u8)(100u / (crop_stage_days(cell->type, (s8)cell->growth.stage) - cell->growth.days) +
                 100);
        stack->freshness = ITEM_GRADE_MAX;
    } else {
        stack->item_id = cell->type + (ITEM_STONE - CROP_STONE);
        stack->quality = 0;
        stack->size = 0;
        stack->freshness = 0;
    }

    stack->count = 1;
    /* Without a pickup request this is a look: the item is described, the cell keeps it. */
    if (!take_requested)
        return false;

    if (crop_type_is_mushroom(cell->type)) {
        if (cell->growth.picks_left == 1) {
            cell_clear(index, -1);
        } else {
            cell->growth.stage = crop_type_regrow_stage(cell->type);
            cell->object->regrow_sprites_create();
            if (cell->growth.picks_left > 1)
                cell->growth.picks_left = cell->growth.picks_left - 1;
            cell->growth_counters_clear();
        }
    } else if (crop_type_is_pickup_item(cell->type)) {
        cell_clear(index, -1);
    } else if (cell->object->finish_unless_regrows()) {
        cell_clear(index, -1);
    } else {
        /* A crop that regrows goes back to its regrow stage (cropData.bin). */
        cell->growth.stage = crop_type_regrow_stage(cell->type);
        cell->object->regrow_sprites_create();
        cell->growth_counters_clear();
    }

    take_requested = false;
    return true;
}

/* The sickle on a cell: ripe grass and grain are harvested. Withered ones are lost, and so is
 * grain cut before it is ripe; unripe grass stays. Vegetables and weeds are cut away with nothing.
 * Returns whether something was cut. */
bool Ground::cell_cut(int index, ItemStack *stack)
{
    GroundCellScreenPos *screen_pos;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    if (crop_type_is_grass_or_grain(cells[index].type)) {
        if (cells[index].attr & FIELD_ATTR_WITHERED) {
            screen_pos = screen_positions;
            if (screen_pos[index].x >= 0 && screen_pos[index].x <= GX_LCD_SIZE_X &&
                screen_pos[index].y >= 0 && screen_pos[index].y <= GX_LCD_SIZE_Y) {
                int effect = crop_type_cut_or_break_effect(cells[index].type, 0);
                if (effect == EFFECT_SICKLE_SWING_GLASS) {
                    Player *player = scene->player;
                    if (player != 0) {
                        u16 angle = (u16)(player->facing_direction / FACINGS_PER_DIRECTION);
                        EffectManager::instance()->spawn(effect, positions[index].x,
                                                         positions[index].y, positions[index].z, 2,
                                                         0, 0, angle);
                    }
                }
            }
            cell_clear(index, -1);
            return true;
        }
        if (cells[index].stage == 0)
            return false;
        /* Unripe grain is cut down with nothing gathered; grass survives. */
        if (!item_take(index, stack)) {
            if (cells[index].type == CROP_GRASS)
                return false;
            screen_pos = screen_positions;
            if (screen_pos[index].x >= 0 && screen_pos[index].x <= GX_LCD_SIZE_X &&
                screen_pos[index].y >= 0 && screen_pos[index].y <= GX_LCD_SIZE_Y) {
                int effect = crop_type_cut_or_break_effect(cells[index].type, 0);
                if (effect == EFFECT_SICKLE_SWING_GLASS) {
                    Player *player = scene->player;
                    if (player != 0) {
                        u16 angle = (u16)(player->facing_direction / FACINGS_PER_DIRECTION);
                        EffectManager::instance()->spawn(effect, positions[index].x,
                                                         positions[index].y, positions[index].z, 2,
                                                         0, 0, angle);
                    }
                }
            }
            cell_clear(index, -1);
            return true;
        }
        return true;
    }
    if (crop_type_cut_to_nothing(cells[index].type)) {
        if (!crop_type_is_break_object(cells[index].type)) {
            if (cells[index].stage == 0)
                return false;
        }
        screen_pos = screen_positions;
        if (screen_pos[index].x >= -FIELD_EFFECT_MARGIN &&
            screen_pos[index].x <= GX_LCD_SIZE_X + FIELD_EFFECT_MARGIN &&
            screen_pos[index].y >= -FIELD_EFFECT_MARGIN &&
            screen_pos[index].y <= GX_LCD_SIZE_Y + FIELD_EFFECT_MARGIN) {
            int effect = crop_type_cut_or_break_effect(cells[index].type, 0);
            if (effect == EFFECT_SICKLE_SWING_GLASS) {
                Player *player = scene->player;
                if (player != 0) {
                    u16 angle = (u16)(player->facing_direction / FACINGS_PER_DIRECTION);
                    EffectManager::instance()->spawn(effect, positions[index].x, positions[index].y,
                                                     positions[index].z, 2, 0, 0, angle);
                }
            }
        }
        cell_clear(index, -1);
        stack->item_id = -1;
        return true;
    }
    stack->item_id = -1;
    return false;
}

/* The eight cells around a tree: with `check`, only tell whether none is in another tree's ring;
 * otherwise mark them as this tree's (`set`) or free them. */
bool Ground::tree_ring_update(int index, bool set, bool check)
{
    int w;
    int top;
    int ring_index;
    int row;
    int columns_done;
    int x;
    int y;
    GroundCell *cell;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    w = grid_w;
    top = index - w;
    ring_index = top - 1;
    row = ring_index / w;
    if (row < top / w)
        row = top / w;
    if (ring_index < 0)
        row = 0;
    columns_done = 0;
    for (y = 0; y < FIELD_RING_SIDE; y++) {
        for (x = 0; x < FIELD_RING_SIDE; x++) {
            if (ring_index <= TREE_RING_ROW_ABOVE_GRID || ring_index >= cell_count)
                break;
            cell = &cells[ring_index];
            columns_done = x + 1;
            if (ring_index == index) {
                ring_index++;
                continue;
            }
            if (ring_index < 0) {
                ring_index++;
                continue;
            }
            if (ring_index < row * grid_w || ring_index > grid_w * (row + 1) - 1) {
                ring_index++;
                continue;
            }
            if (check) {
                if (cell->attr & FIELD_ATTR_TREE_RING)
                    return false;
            } else if (set) {
                cell->attr |= FIELD_ATTR_TREE_RING;
            } else {
                cell->attr &= ~FIELD_ATTR_TREE_RING;
            }
            ring_index++;
        }
        ring_index -= columns_done;
        if (ring_index >= -1)
            row++;
        ring_index += grid_w;
        if (ring_index >= cell_count)
            break;
    }
    return true;
}

/* A tree drops `count` fruit: each falls beside or below the tree, never twice running on the
 * same cell. An obstacle there costs the fruit; fruit already lying is replaced. */
bool Ground::fruit_spread(int index, int count)
{
    GroundCell *tree_cell;
    int width;
    int start;
    int landing_cell;
    int row1;
    int row;
    int index_row;
    int column;
    int pos;
    int loop;
    int row_cells;
    GroundCell *target_cell;
    int fall_cell;
    int ring_row;
    int prev;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;

    tree_cell = &cells[index];
    prev = -1;
    for (loop = 0; loop < count; loop++) {
        width = grid_w;
        pos = index - width;
        start = pos - 1;
        row = start / width;
        index_row = pos / width;
        if (row < index_row)
            row = index_row;
        if (start < 0)
            row = 0;
        landing_cell = row_cells = 0;
        while ((fall_cell = (unsigned int)rand_u32() % FRUIT_DROP_CELLS) == prev) {}
        prev = fall_cell;

        ring_row = 0;
        do {
            if (ring_row == 0) {
                if (start >= 0)
                    row++;
                start += grid_w;
            } else {
                column = 0;
                row1 = row + 1;
                do {
                    if (start >= cell_count)
                        break;
                    row_cells = column + 1;
                    target_cell = &cells[start];
                    if (start == index) {
                        start++;
                    } else if (start < 0) {
                        start++;
                        landing_cell++;
                    } else if (start < row * grid_w || start > grid_w * row1 - 1) {
                        start++;
                        landing_cell++;
                    } else if (target_cell->attr & FIELD_ATTR_OBSTACLE) {
                        start++;
                        landing_cell++;
                    } else {
                        if (target_cell->object != 0 && target_cell->type == tree_cell->type)
                            cell_clear(start, -1);
                        if (landing_cell == fall_cell) {
                            if (target_cell->object != 0)
                                cell_clear(start, -1);
                            target_cell->type = (s8)crop_tree_type_to_fruit(tree_cell->type);
                            target_cell->growth_counters_clear();
                            /* past the tree's last stage: the fallen fruit's sprite */
                            target_cell->growth.stage = tree_cell->growth.stage + 1;
                            target_cell->final_quality = tree_cell->final_quality;
                            target_cell->quality = tree_cell->quality;
                            /* The cell joins the ring, so nothing is planted there while the
                             * fruit lies, and loses its tilling. */
                            target_cell->attr =
                                (target_cell->attr | (FIELD_ATTR_FALLEN_FRUIT |
                                                      FIELD_ATTR_TREE_RING | FIELD_ATTR_PLANTED)) &
                                ~FIELD_ATTR_TILLED;
                        }
                        start++;
                        landing_cell++;
                    }
                    column++;
                } while (column < FIELD_RING_SIDE);
                start -= row_cells;
                start += grid_w;
                row++;
                if (start >= cell_count)
                    break;
            }
            ring_row++;
        } while (ring_row < FIELD_RING_SIDE);
    }
    return true;
}

/* Put the held stone, branch, lumber, Material Stone or Gold Lumber down on an empty cell. */
bool Ground::place_material_item(int index, ItemStack *stack)
{
    short item;
    GroundCell *slot;

    if (index >= MUSHROOM_LOG_INDEX) {
        return false;
    }
    item = stack->item_id;
    if (item != ITEM_STONE && item != ITEM_BRANCH && item != ITEM_LUMBER &&
        item != ITEM_MATERIAL_STONE && item != ITEM_GOLD_LUMBER) {
        return false;
    }
    /* An index of -1 (no cell under the stylus) reads the 12 bytes before the table;
     * can_place_object refuses it afterwards. */
    slot = &cells[index];
    if (slot->object != 0) {
        return false;
    }
    return object_place_if_free(index, item - (ITEM_STONE - CROP_STONE), true);
}

bool Ground::object_place_if_free(int index, int type, bool over_obstacle)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        return false;
    }
    if (crop_type_is_2x2(type)) {
        return block_place_if_free(index, type);
    }
    if (!can_place_object(index, type, over_obstacle)) {
        return false;
    }
    return object_place(index, type, 1);
}

bool Ground::block_place_if_free(int index, int type)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        return false;
    }
    if (!can_place_block(index, type)) {
        return false;
    }
    return block_place(index, type, 1);
}

/* Whether an object fits on the cell; with `over_obstacle`, also on top of another. */
bool Ground::can_place_object(int index, int type, int over_obstacle)
{
    GroundCell *cell;

    if (index >= MUSHROOM_LOG_INDEX) {
        return false;
    }
    if (crop_type_is_2x2(type)) {
        return can_place_block(index, type);
    }
    if (index >= cell_count) {
        return false;
    }
    if (index < 0) {
        return false;
    }
    cell = &cells[index];
    if (over_obstacle == 0 && (cell->attr & FIELD_ATTR_OBSTACLE) != 0) {
        return false;
    }
    if ((cell->attr & FIELD_ATTR_PLANTED) != 0) {
        return false;
    }
    /* A tree's ring does not stop a small object (it stops a 2x2 one): the night's debris can
     * land beside a tree, and fruit that falls on it is lost. */
    if ((cell->attr & FIELD_ATTR_UNWORKABLE) != 0) {
        return false;
    }
    return true;
}

/* Whether a 2x2 object fits with its first cell at `index`: none of the four cells is
 * unworkable, beside a tree or part of another 2x2 object. FIELD_ATTR_OBSTACLE is not asked:
 * crops, small debris and fence pieces make way. */
bool Ground::can_place_block(int index, int unused)
{
    int row;
    int line;
    int width;
    int found;
    int col;
    int i;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    line = index / grid_w;
    int block_indices[FIELD_BLOCK_CELLS] = {-1, -1, -1, -1};
    width = 0;
    found = 0;
    for (row = 0; row < FIELD_BLOCK_SIDE; row++) {
        for (col = 0; col < FIELD_BLOCK_SIDE; col++) {
            GroundCell *cell;

            if (index >= cell_count)
                break;
            width = col + 1;
            if (index < line * grid_w || index > grid_w * (line + 1) - 1) {
                index++;
                continue;
            }
            cell = &cells[index];
            if ((cell->attr & FIELD_ATTR_UNWORKABLE) != 0 ||
                (cell->attr & FIELD_ATTR_TREE_RING) != 0) {
                index++;
                continue;
            }
            /* Crops and small objects do not count: block_place overwrites them (a storm's big
             * stone or rock can land on a field). */
            if (crop_type_is_2x2(cell->type)) {
                index++;
            } else {
                block_indices[found] = index;
                found++;
                index++;
            }
        }
        index -= width;
        index += grid_w;
        line++;
        if (index >= cell_count)
            break;
    }
    for (i = 0; i < FIELD_BLOCK_CELLS; i++) {
        if (block_indices[i] == -1)
            return false;
    }
    return true;
}

/* Place an object, without its drawn object when the ground is not on the screen. */
bool Ground::object_place(int index, int type, int create_object)
{
    GroundCell *cell;
    VecFx32 *pos;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (index < 0)
        return false;
    if (crop_type_is_2x2(type))
        return block_place(index, type, true);
    cell = &cells[index];
    pos = &positions[index];
    cell->type = type;
    if (type < CROP_STONE) {
        cell->rock.hp = 1;
        cell->rock.hardness = 0;
    } else if (type >= CROP_MINE_ROCK_FIRST) {
        /* Any swing of the Hammer breaks a mine's rock. */
        cell->rock.hp = 1;
        cell->rock.hardness = 0;
    } else {
        cell->rock.hp = break_object_hp(type);
        cell->rock.hardness = break_object_hardness(type);
    }
    cell->rock.origin = 0;
    cell->rock.hit = 0;
    cell->quality = 0;
    if (create_object) {
        ground_object_break_gfx_load();
        cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
            GroundObject(pos->x, pos->y, pos->z, index, map);
        ground_object_break_gfx_release();
    } else {
        cell->object = 0;
    }
    cell->attr |= FIELD_ATTR_OBSTACLE;
    cell->attr &= ~FIELD_ATTR_TILLED;
    return true;
}

/* Place a 2x2 object: the first cell carries it, the other three count back to it (rock.origin). */
bool Ground::block_place(int index, int type, bool create_object)
{
    int pos;
    int next;
    int row;
    int col;
    int count;
    int width;
    int k;
    VecFx32 *where;
    GroundCell *cell;
    int block_index;

    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    width = grid_w;
    int block_indices[FIELD_BLOCK_CELLS] = {-1, -1, -1, -1};
    next = index;
    pos = 0;
    if (index < 0)
        return false;
    count = cell_count;
    row = 0;
    do {
        col = 0;
        do {
            block_indices[pos] = next;
            pos++;
            next++;
        } while (++col < FIELD_BLOCK_SIDE);
        next -= col;
        next += width;
    } while (next < count && ++row < FIELD_BLOCK_SIDE);

    for (k = 0; k < FIELD_BLOCK_CELLS; k++) {
        block_index = block_indices[k];
        cell = &cells[block_index];
        where = &positions[block_index];

        if (k == 0) {
            cell->type = type;
            cell->rock.hp = break_object_hp(type);
            cell->rock.hardness = break_object_hardness(type);
            cell->rock.origin = 0;
            cell->rock.hit = 0;
            cell->quality = 0;
            if (create_object) {
                ground_object_break_gfx_load();
                cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                    GroundObject(where->x, where->y, where->z, index, map);
                ground_object_break_gfx_release();
            } else {
                cell->object = 0;
            }
            cell->attr |= FIELD_ATTR_OBSTACLE;
            cell->attr &= ~FIELD_ATTR_PLANTED;
            cell->attr &= ~FIELD_ATTR_WITHERED;
            cell->attr &= ~FIELD_ATTR_TILLED;
        } else {
            cell->type = type;
            cell->rock.hp = break_object_hp(type);
            cell->rock.hardness = break_object_hardness(type);
            cell->rock.origin = block_index - index;
            cell->rock.hit = 0;
            cell->quality = 0;
            cell->object = 0;
            cell->attr |= FIELD_ATTR_OBSTACLE;
            cell->attr &= ~FIELD_ATTR_PLANTED;
            cell->attr &= ~FIELD_ATTR_WITHERED;
            cell->attr &= ~FIELD_ATTR_TILLED;
        }
    }
    return true;
}

/* A tool's hit of `strength` on a rock, a stump or a fruit tree past its seed; what it yields when
 * it breaks goes to `out`. A swing hits everything but a tree once (rock.hit). Returns whether it
 * broke. */
bool Ground::break_hit(int index, int strength, ItemStack *out)
{
    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    bool broke = false;
    if (index >= cell_count)
        return broke;
    if (index < 0)
        return broke;

    GroundCell *cell = &cells[index];
    if (cell->type == -1)
        return broke;

    if (crop_type_is_break_object(cell->type) || crop_type_is_mine_rock(cell->type)) {
        if (cell->rock.origin != 0)
            cell = &cells[index -= cell->rock.origin];
        if (cell->rock.hit)
            return false;
        cell->rock.hit = 1;
        /* Lost hit points never come back: a rock can be worn down over several days. */
        int damage = strength - (int)cell->rock.hardness;
        if (damage < 0)
            return false;
        if ((int)cell->rock.hp - damage <= 0) {
            broke = true;
            cell->rock.hp = 0;
        } else {
            broke = false;
            cell->rock.hp -= damage;
        }
    } else if (crop_type_is_fruit_tree(cell->type) && cell->tree.stage != 0) {
        /* A tree takes no damage until the Axe holds three Yellow Wonderfuls. */
        int damage = strength - (int)cell->tree.hardness;
        if (damage < 0)
            return broke;
        if ((int)cell->tree.hp - damage <= 0) {
            cell->tree.hp = 0;
            broke = true;
        } else {
            cell->tree.hp -= damage;
        }
    }

    if (broke) {
        if (area_is_mine()) {
            out->item_id = mine_rock_type_to_item(cell->type);
            if (out->item_id != -1) {
                out->count = 1;
                u32 mine_floor = GameState::instance()->stat_get(STAT_MINE_FLOOR);
                int quality = (mine_floor >> 1) + MINE_MINERAL_QUALITY_BASE -
                              rand_range(0, MINE_MINERAL_QUALITY_LOSS_MAX);
                if (quality > ITEM_GRADE_MAX)
                    quality = ITEM_GRADE_MAX;
                out->quality = quality;
                out->size = rand_range(MINE_MINERAL_SIZE_MIN, ITEM_GRADE_MAX);
                out->freshness = ITEM_GRADE_MAX;
            }
        } else {
            /* Lumber, Material Stone and Gold Lumber on the ground yield nothing: only picking
             * them up by touch returns them. */
            break_object_yield(cell->type, &out->item_id, &out->count);
            out->quality = 0;
            out->size = 0;
            out->freshness = 0;
        }
        if (crop_type_is_fruit_tree(cell->type)) {
            if (cell->tree.stage == TREE_STAGE_BUD)
                out->count *= TREE_YIELD_BUD;
            else if (cell->tree.stage <= TREE_STAGE_YOUNG)
                out->count *= TREE_YIELD_YOUNG;
            else
                out->count *= TREE_YIELD_GROWN;
        }

        int effect = crop_type_cut_or_break_effect(cell->type, cell->tree.stage);
        Player *player;
        if (effect == EFFECT_SICKLE_SWING_GLASS && (player = scene->player) != 0) {
            GroundCellScreenPos *screen_pos = screen_positions;
            if (screen_pos[index].x >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].x <= GX_LCD_SIZE_X + FIELD_EFFECT_MARGIN &&
                screen_pos[index].y >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].y <= GX_LCD_SIZE_Y + FIELD_EFFECT_MARGIN) {
                EffectManager::instance()->spawn(
                    effect, positions[index].x, positions[index].y, positions[index].z, 2, 0, 0,
                    (u16)(player->facing_direction / FACINGS_PER_DIRECTION));
            }
        } else if (crop_type_is_2x2(cell->type)) {
            GroundCellScreenPos *screen_pos = screen_positions;
            if (screen_pos[index].x >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].x <= GX_LCD_SIZE_X + FIELD_EFFECT_MARGIN &&
                screen_pos[index].y >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].y <= GX_LCD_SIZE_Y + FIELD_EFFECT_MARGIN) {
                EffectManager::instance()->spawn(
                    effect, positions[index].x + EFFECT_2X2_OFFSET_X, positions[index].y,
                    positions[index].z + GROUND_CELL_DEPTH, 2, 0, 0, 0);
            }
        } else {
            GroundCellScreenPos *screen_pos = screen_positions;
            if (screen_pos[index].x >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].x <= GX_LCD_SIZE_X + FIELD_EFFECT_MARGIN &&
                screen_pos[index].y >= -FIELD_EFFECT_MARGIN &&
                screen_pos[index].y <= GX_LCD_SIZE_Y + FIELD_EFFECT_MARGIN) {
                EffectManager::instance()->spawn(effect, positions[index].x, positions[index].y,
                                                 positions[index].z, 2, 0, 0, 0);
            }
        }

        if (crop_type_is_2x2(cell->type)) {
            cell_clear(index, -1);
            cell_clear(index + 1, -1);
            cell_clear(index + grid_w, -1);
            cell_clear(index + grid_w + 1, -1);
        } else {
            cell_clear(index, -1);
        }
    }
    return broke;
}

/* The swing is over: everything can be hit again. */
void Ground::break_object_hits_clear()
{
    int i;

    for (i = 0; i < cell_count; i++) {
        GroundCell *cell = &cells[i];
        /* Mine rocks are left out: they break at the first hit. With more hit points they would
         * stay unbreakable after it. */
        if (crop_type_is_break_object(cell->type))
            cell->rock.hit = 0;
    }
}

void Ground::tool_op_run(int index, FieldToolOp operation, int value)
{
    (this->*sFieldToolOps[operation])(index, value);
}

void Ground::tool_op_run_at_point(VecFx32 *point, FieldToolOp operation, int value)
{
    (this->*sFieldToolOps[operation])(index_at_point(point), value);
}

/* Show which cells the held tool or seeds would work, from `point` facing `facing`: with
 * `preview` the one cell ahead of a tool; else the area it is charged for, as long and wide as
 * its Red and Blue Wonderfuls make it. A seed bag shows the free cells of the 3x3 around the
 * player, none beside a tree; a tree's seed the player's own cell, when the tree has room.
 * Returns false when the held item has no target. */
bool Ground::target_marks_show(VecFx32 *point, ItemStack *stack, int facing, bool preview)
{
    int placed;
    int candidate;
    int next_row;
    bool center_square;
    bool need_empty;
    bool needs_tree_room;
    int rows;
    int visited_cols;
    int scan_row;
    int row_start;
    int length_offset;
    unsigned int length;
    unsigned int width;
    bool from_player;
    int index;
    int cell_index;
    int row;
    int cols;
    int scan_col;

    target_marks_hide();
    center_square = false;
    from_player = false;
    need_empty = false;
    length = (u8)(stack->red + 1);
    width = stack->blue;
    needs_tree_room = false;

    if (preview) {
        switch (stack->item_id) {
        case ITEM_TURNIP_SEEDS:
        case ITEM_POTATO_SEEDS:
        case ITEM_CUCUMBER_SEEDS:
        case ITEM_STRAWBERRY_SEEDS:
        case ITEM_CABBAGE_SEEDS:
        case ITEM_TOMATO_SEEDS:
        case ITEM_CORN_SEEDS:
        case ITEM_ONION_SEEDS:
        case ITEM_PUMPKIN_SEEDS:
        case ITEM_PINEAPPLE_SEEDS:
        case ITEM_EGGPLANT_SEEDS:
        case ITEM_CARROT_SEEDS:
        case ITEM_YAM_SEEDS:
        case ITEM_SPINACH_SEEDS:
        case ITEM_BELL_PEPPER_SEEDS:
        case ITEM_GRASS_SEEDS:
        case ITEM_RICE_SEEDS:
        case ITEM_WHEAT_SEEDS:
        case ITEM_SOYBEAN_SEEDS:
        case ITEM_BUCKWHEAT_SEEDS:
            if (area_is_mine())
                return false;
            width = 1;
            center_square = true;
            from_player = true;
            need_empty = true;
            length = 3;
            break;
        case ITEM_PEACH_SEEDS:
        case ITEM_BANANA_SEEDS:
        case ITEM_ORANGE_SEEDS:
        case ITEM_APPLE_SEEDS:
        case ITEM_GRAPE_SEEDS:
            if (area_is_mine())
                return false;
            length = 1;
            from_player = true;
            need_empty = true;
            needs_tree_room = true;
            width = 0;
            break;
        case ITEM_SHIITAKE_SEEDS:
        case ITEM_TOADSTOOL_SEEDS:
        case ITEM_MATSUTAKE_SEEDS:
            if (area_is_mine())
                return false;
            break;
        case ITEM_SICKLE:
        case ITEM_HOE:
        case ITEM_AXE:
        case ITEM_HAMMER:
        case ITEM_WATERING_CAN:
            length = 1;
            width = 0;
            break;
        default:
            return false;
        }
    }
    if (area_is_mine()) {
        if (stack->item_id == ITEM_SICKLE || stack->item_id == ITEM_AXE ||
            stack->item_id == ITEM_WATERING_CAN)
            return false;
        length = 1;
        width = 0;
    }

    VecFx32 pos = *point;
    if (from_player) {
        Player *player = scene->player;

        if (player != 0)
            pos = *player->pos();
    }
    pos.z -= FX32_CONST(1.5);
    index = index_at_point(&pos);
    index_at_point(&pos); /* the answer is not used */
    visited_cols = 0;
    placed = 0;
    if (index < 0)
        return false;
    if (index >= MUSHROOM_LOG_INDEX)
        return false;
    if (index >= cell_count)
        return false;
    if (cells[index].attr & FIELD_ATTR_UNWORKABLE)
        return false;

    if (map == MAP_RICE_FIELD_AREA) {
        if (width > 9)
            width = 9;
        if (length > 9)
            length = 9;
    }
    if (from_player)
        facing = FACING_QUARTER_RIGHT;
    switch (facing) {
    case FACING_QUARTER_DOWN:
        row = index / grid_w;
        rows = length;
        cell_index = index - width;
        width = (u8)(width * 2);
        cols = width + 1;
        break;
    case FACING_QUARTER_RIGHT:
        index -= width * grid_w;
        width = (u8)(width * 2);
        row = index / grid_w;
        if (center_square)
            index--;
        if (index < 0)
            row = 0;
        cell_index = index;
        cols = length;
        rows = width + 1;
        break;
    case FACING_QUARTER_UP:
        index -= (length - 1) * grid_w;
        row = index / grid_w;
        if (index < 0)
            row = 0;
        cell_index = index;
        width = (u8)(width * 2);
        rows = length;
        cols = width + 1;
        break;
    case FACING_QUARTER_LEFT:
        index -= width * grid_w;
        width = (u8)(width * 2);
        row = index / grid_w;
        if (index < 0)
            row = 0;
        cell_index = index;
        cols = length;
        rows = width + 1;
        break;
    }

    scan_row = 0;
    if (rows > 0) {
        length_offset = length - 1;
        do {
            row_start = cell_index;
            scan_col = 0;
            if (cols > 0) {
                next_row = row + 1;
                do {
                    candidate = cell_index;
                    switch (facing) {
                    case FACING_QUARTER_LEFT:
                        candidate = cell_index - length_offset;
                        break;
                    case FACING_QUARTER_UP:
                        candidate = cell_index - (width >> 1);
                        break;
                    }
                    if (candidate >= cell_count)
                        break;
                    visited_cols = scan_col + 1;
                    if (candidate < 0) {
                        cell_index++;
                        continue;
                    }
                    /* BUG: a reach past the field's top starts at a negative cell, and `row` is 0
                     * then. Cells to the right of that upper row's end are 0, 1 ... and pass as
                     * cells of row 0: with the player at the field's right edge, marks show at the
                     * left end of the first row. Nothing but the drawing reads them. */
                    if (candidate < row * grid_w || candidate > grid_w * next_row - 1) {
                        cell_index++;
                        continue;
                    }
                    if (facing == FACING_QUARTER_RIGHT && !from_player) {
                        if (row_start < 0) {
                            cell_index++;
                            continue;
                        }
                    }
                    GroundCell *cell = &cells[candidate];
                    int attr = cell->attr;
                    if (attr & FIELD_ATTR_UNWORKABLE) {
                        cell_index++;
                        continue;
                    }
                    if (need_empty) {
                        if (attr & FIELD_ATTR_TREE_RING) {
                            cell_index++;
                            continue;
                        }
                        if (cell->type != -1) {
                            cell_index++;
                            continue;
                        }
                    }
                    if (needs_tree_room && !tree_ring_update(candidate, 1, 1)) {
                        cell_index++;
                        continue;
                    }
                    target_mark_place(&candidate, &placed, preview);
                    placed++;
                    cell_index++;
                } while (++scan_col < cols);
            }
            cell_index -= visited_cols;
            if (facing == FACING_QUARTER_DOWN)
                row++;
            else if (from_player) {
                if (cell_index >= -1)
                    row++;
            } else {
                if (cell_index >= 0)
                    row++;
            }
            cell_index += grid_w;
            if (cell_index >= cell_count)
                break;
        } while (++scan_row < rows);
    }
    return true;
}

void Ground::target_marks_hide()
{
    int i;
    CellSprite *entry = target_marks;

    for (i = 0; i < TARGET_MARK_COUNT; i++) {
        entry->draw_flags_set(CELL_SPRITE_HIDDEN);
        entry++;
    }
}

/* The next mark, a copy of the template, on the cell `*candidate`. */
void Ground::target_mark_place(int *candidate, int *mark_count, bool preview)
{
    int index = *candidate;
    CellSprite *mark;
    VecFx32 *pos;

    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return;
    } else if (index >= cell_count) {
        return;
    }
    pos = &positions[index];
    mark = &target_marks[*mark_count];
    mark->world.x = pos->x;
    mark->world.y = pos->y;
    mark->world.z = pos->z;
    mark->image = target_mark_template->image;
    mark->chr = target_mark_template->chr;
    mark->image_data = target_mark_template->image_data;
    mark->vram_key = target_mark_template->vram_key;
    mark->image_attr = target_mark_template->image_attr;
    mark->palette = target_mark_template->palette;
    mark->palette_data = target_mark_template->palette_data;
    mark->palette_key = target_mark_template->palette_key;
    mark->rect.alpha = TARGET_MARK_ALPHA;
    mark->tint =
        preview ? GX_RGB(8, 8, 31) : GX_RGB(31, 4, 4); /* blue, or red for the charged tool */
    mark->draw_flags = target_mark_template->draw_flags;
}

/* The night's weather on the saved fields: every cell dries, things beside a tree are cleared,
 * and the crops get the day's sun and water (in a greenhouse one sun and no water). */
void Ground::daily_weather_pass()
{
    int i;
    int j;

    for (i = 0; i < SAVED_GROUND_SLOTS; i++) {
        if (i == SAVED_GROUND_RANCH) {
            grid_set(RANCH_CELL_COUNT, RANCH_GRID_X, RANCH_GRID_Z, RANCH_GRID_W, RANCH_GRID_H);
            cells = GameState::instance()->ranch_cells_get();
            crop_season_set(season = game_date_season_get());
        } else if (i == SAVED_GROUND_GREENHOUSE) {
            grid_set(GREENHOUSE_CELL_COUNT, GREENHOUSE_GRID_X, GREENHOUSE_GRID_Z, GREENHOUSE_GRID_W,
                     GREENHOUSE_GRID_H);
            cells = GameState::instance()->greenhouse_cells_get();
            crop_season_set(season = GameState::instance()->stat_get(STAT_GREENHOUSE_SEASON));
        } else if (i == SAVED_GROUND_RICE_FIELD) {
            grid_set(RICE_FIELD_CELL_COUNT, RICE_FIELD_GRID_X, RICE_FIELD_GRID_Z, RICE_FIELD_GRID_W,
                     RICE_FIELD_GRID_H);
            cells = GameState::instance()->rice_field_cells_get();
            crop_season_set(season = game_date_season_get());
        } else {
            continue;
        }
        for (j = 0; j < cell_count; j++) {
            cell_weather_update(j, i);
        }
    }
    mushroom_logs = GameState::instance()->mushroom_log_cells_get();
    crop_season_set(season = game_date_season_get());
    for (j = MUSHROOM_LOG_INDEX; j < MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT; j++) {
        cell_weather_update(j, SAVED_GROUND_MUSHROOM_LOGS);
    }
}

void Ground::cell_weather_update(int index, int saved_ground)
{
    GroundCell *cell;
    int attr;
    int type;
    unsigned int origin;
    unsigned int counter;

    if (index < 0)
        return;
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return;
        cell = &mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= cell_count)
            return;
        cell = &cells[index];
    }

    /* The watered look lasts one day; what the crop took up stays. */
    tool_op_run(index, FIELD_OP_DRY, -1);

    attr = cell->attr;
    if (attr == 0)
        return;
    type = cell->type;
    if (type == -1) {
        if (season == SEASON_WINTER)
            cell->attr = attr & ~FIELD_ATTR_TILLED;
        return;
    }
    if (attr & FIELD_ATTR_FALLEN_FRUIT)
        return;
    /* Anything standing in a tree's ring is removed, a 2x2 object from its first cell. */
    if (attr & FIELD_ATTR_TREE_RING) {
        if (crop_type_is_2x2(type)) {
            origin = cell->rock.origin;
            if (origin != 0)
                index -= origin;
            cell_clear(index, -1);
            cell_clear(index + 1, -1);
            cell_clear(index + grid_w, -1);
            cell_clear(index + grid_w + 1, -1);
        } else {
            cell_clear(index, -1);
        }
    }

    type = cell->type;
    if (crop_type_is_break_object(type))
        return;

    /* Indoors the weather does not count: one sun a day, and water only from the watering can. */
    if (saved_ground == SAVED_GROUND_GREENHOUSE) {
        if (season == SEASON_WINTER)
            return;
        if (season == SEASON_NONE)
            return;
        counter = cell->growth.sun;
        if (counter >= 0x7f) {
            cell->growth.sun = 0x7f;
            return;
        }
        cell->growth.sun = counter + 1;
    } else {
        if (season == SEASON_WINTER) {
            if (!crop_type_is_mushroom(type))
                return;
        }
        counter = cell->growth.sun + weather_sun_points();
        if (counter >= 0x7f) {
            cell->growth.sun = 0x7f;
        } else {
            cell->growth.sun = cell->growth.sun + weather_sun_points();
        }
        counter = cell->growth.water + weather_water_points();
        if (counter >= 0x7f) {
            cell->growth.water = 0x7f;
            return;
        }
        cell->growth.water = cell->growth.water + weather_water_points();
    }
}

/* The night's growth on the same fields, with the new day's rain. */
void Ground::daily_growth_pass()
{
    int i;
    int j;

    for (i = 0; i < SAVED_GROUND_SLOTS; i++) {
        if (i == SAVED_GROUND_RANCH) {
            grid_set(RANCH_CELL_COUNT, RANCH_GRID_X, RANCH_GRID_Z, RANCH_GRID_W, RANCH_GRID_H);
            cells = GameState::instance()->ranch_cells_get();
            crop_season_set(season = game_date_season_get());
        } else if (i == SAVED_GROUND_GREENHOUSE) {
            grid_set(GREENHOUSE_CELL_COUNT, GREENHOUSE_GRID_X, GREENHOUSE_GRID_Z, GREENHOUSE_GRID_W,
                     GREENHOUSE_GRID_H);
            cells = GameState::instance()->greenhouse_cells_get();
            crop_season_set(season = GameState::instance()->stat_get(STAT_GREENHOUSE_SEASON));
        } else if (i == SAVED_GROUND_RICE_FIELD) {
            grid_set(RICE_FIELD_CELL_COUNT, RICE_FIELD_GRID_X, RICE_FIELD_GRID_Z, RICE_FIELD_GRID_W,
                     RICE_FIELD_GRID_H);
            cells = GameState::instance()->rice_field_cells_get();
            crop_season_set(season = game_date_season_get());
        } else {
            continue;
        }
        for (j = 0; j < cell_count; j++) {
            cell_growth_update(j, i);
        }
    }
    mushroom_logs = GameState::instance()->mushroom_log_cells_get();
    crop_season_set(season = game_date_season_get());
    for (j = MUSHROOM_LOG_INDEX; j < MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT; j++) {
        cell_growth_update(j, SAVED_GROUND_MUSHROOM_LOGS);
    }
}

/* What a fruit tree keeps of its quality when its season ends. */
static inline int season_end_quality(int quality)
{
    quality -= TREE_SEASON_END_QUALITY_LOSS;
    return quality <= 0 ? 0 : quality;
}

void Ground::cell_growth_update(int index, int saved_ground)
{
    GroundCell *cell;
    GameDate date;
    int type;
    unsigned int counter;
    bool cleared;
    bool unseasonal;
    bool untilled;

    if (index < 0)
        return;
    if (index >= MUSHROOM_LOG_INDEX) {
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return;
        cell = &mushroom_logs[index - MUSHROOM_LOG_INDEX];
    } else {
        if (index >= cell_count)
            return;
        cell = &cells[index];
    }

    // rain waters the fields and the logs
    if (saved_ground == SAVED_GROUND_RANCH || saved_ground == SAVED_GROUND_RICE_FIELD) {
        if (weather_get(0) == WEATHER_RAIN || weather_get(0) == WEATHER_DRIZZLE) {
            if (cell->attr & FIELD_ATTR_TILLED)
                cell->attr |= FIELD_ATTR_WATERED;
        }
    } else if (saved_ground == SAVED_GROUND_MUSHROOM_LOGS) {
        if (weather_get(0) == WEATHER_RAIN || weather_get(0) == WEATHER_DRIZZLE) {
            if (index >= MUSHROOM_LOG_INDEX)
                cell->attr |= FIELD_ATTR_WATERED;
        }
    }

    if (cell->attr == 0)
        return;
    if (cell->attr & FIELD_ATTR_WITHERED)
        return;

    /* stage is three bits wide and never reads 0x7F, so only the test of the type can be true */
    if (cell->growth.stage == 0x7f || (type = cell->type) == -1)
        return;
    if (cell->attr & FIELD_ATTR_FALLEN_FRUIT)
        return;
    if (crop_type_is_break_object(type))
        return;

    // one day older, up to the stage's length
    if (season != SEASON_NONE) {
        if (season != SEASON_WINTER || crop_type_is_mushroom(type)) {
            counter = cell->growth.days + 1;
            cell->growth.days = counter;
            /* The limit comes too late for a 64th day, which has already wrapped to 0. No stage
             * that counts its days is that long. One that waits for a season can be, but does not
             * look at them. */
            if (cell->growth.days >= FIELD_GROWTH_DAYS_MAX)
                cell->growth.days = FIELD_GROWTH_DAYS_MAX;
            int stage_days = crop_stage_days(cell->type, (signed char)cell->growth.stage);
            if ((unsigned char)stage_days < cell->growth.days) {
                cell->growth.days = (unsigned char)stage_days;
            }
        }
    }

    // the first day of a season: crops out of season wither or go
    game_date_get(&date);
    if (date.day == 0) {
        cleared = false;
        untilled = false;
        if (!crop_type_is_fruit_tree(cell->type) && !crop_type_is_mushroom(cell->type)) {
            unseasonal = false;
            if (crop_type_is_grass_or_grain(cell->type)) {
                signed char grain = cell->type;
                /* New wheat gets through one season start, even Winter's. */
                if (grain == CROP_WHEAT && cell->growth.season_start_spared == 1) {
                    cell->growth.season_start_spared = 0;
                } else {
                    /* Soybeans and buckwheat are Summer and Fall crops: in Spring a seed is
                     * cleared and a sprout withers. */
                    if (grain == CROP_SOYBEAN || grain == CROP_BUCKWHEAT) {
                        if (season != SEASON_SUMMER && season != SEASON_FALL) {
                            if (cell->growth.stage == 0)
                                cleared = true;
                            else
                                unseasonal = true;
                        }
                    }
                    if (season == SEASON_WINTER)
                        cleared = true;
                    if (season == SEASON_NONE) {
                        cleared = true;
                        untilled = true;
                        cell->attr &= ~FIELD_ATTR_TILLED;
                    }
                }
            } else {
                switch (season) {
                case SEASON_SPRING:
                    if (!crop_type_is_spring(cell->type))
                        unseasonal = true;
                    break;
                case SEASON_SUMMER:
                    if (!crop_type_is_summer(cell->type))
                        unseasonal = true;
                    break;
                case SEASON_FALL:
                    if (!crop_type_is_fall(cell->type))
                        unseasonal = true;
                    break;
                case SEASON_WINTER:
                default:
                    cell->attr &= ~FIELD_ATTR_TILLED;
                    cleared = true;
                    break;
                }
            }

            if (unseasonal == true) {
                if (crop_type_is_fruit(cell->type))
                    cleared = true;
            }
            if (cleared) {
                /* Grass lives through Winter as its stub; a seed or withered grass is cleared,
                 * and all grass where the field has no season. */
                if (cell->type == CROP_GRASS) {
                    if (untilled) {
                        cell_clear(index, -1);
                        return;
                    }
                    if ((cell->attr & FIELD_ATTR_WITHERED) || cell->growth.stage == 0) {
                        cell_clear(index, -1);
                        return;
                    }
                    cell->growth.stage = 1;
                    return;
                }
                cell_clear(index, -1);
                return;
            }
            if (unseasonal) {
                if (cell->growth.stage == 0) {
                    cell_clear(index, -1);
                    return;
                }
                cell->growth.stage = CROP_STAGE_WITHERED;
                cell->growth_counters_clear();
                cell->attr |= FIELD_ATTR_WITHERED;
                return;
            }
        }
    }

    // too much sun or water, or ripe for too long
    if (!(cell->attr & FIELD_ATTR_WITHERED) &&
        crop_stage_withers(cell->type, (signed char)cell->growth.stage, cell->growth.days,
                           cell->growth.sun, cell->growth.water)) {
        if (crop_type_is_fruit_tree(cell->type)) {
            int last_stage = crop_max_stage(cell->type);
            /* A tree in fruit does not die: its counters start over. */
            if (last_stage == cell->growth.stage) {
                cell->growth_counters_clear();
                return;
            }
            /* BUG: a young fruit tree that dies of too much sun or water vanishes without its
             * stump: cell_clear has already zeroed the stage, so the test for a stage of 0
             * always returns before object_place. */
            cell_clear(index, -1);
            if (cell->growth.stage == 0)
                return;
            object_place(index, CROP_STUMP, 0);
            return;
        }
        if (crop_type_is_mushroom(cell->type)) {
            /* BUG: a mushroom log that loses its last mushroom to the sun or to too much water gets
             * all its picks back. picks_left is tested before one is taken off, so 1 becomes 0 and
             * the log stays; 0 is also what a newly planted log has, and its next ripe mushroom
             * fills it up again (SHIITAKE_PICKS and the like). The last mushroom picked by hand
             * ends the log (item_take). */
            if (cell->growth.picks_left == 0) {
                cell_clear(index, -1);
                return;
            }
            cell->growth_counters_clear();
            cell->growth.stage = MUSHROOM_STAGE_REGROW;
            counter = cell->growth.picks_left - 1;
            cell->growth.picks_left = counter;
            return;
        }
        if (cell->growth.stage == 0) {
            cell_clear(index, -1);
            return;
        }
        cell->growth_counters_clear();
        cell->growth.stage = CROP_STAGE_WITHERED;
        cell->attr |= FIELD_ATTR_WITHERED;
        return;
    }

    // a tree in fruit: in the season after its own it is only a grown tree again, else its fruit
    // falls when ready
    if (crop_type_is_fruit_tree(type) &&
        crop_stage_max_check(type, (signed char)cell->growth.stage)) {
        switch (type) {
        case CROP_PEACH:
            if (season != SEASON_FALL)
                break;
            cell->growth.stage = TREE_STAGE_GROWN;
            cell->quality = season_end_quality(cell->quality);
            return;
        case CROP_BANANA:
            if (season != SEASON_FALL)
                break;
            cell->growth.stage = TREE_STAGE_GROWN;
            cell->quality = season_end_quality(cell->quality);
            return;
        case CROP_ORANGE:
            if (season != SEASON_FALL)
                break;
            cell->growth.stage = TREE_STAGE_GROWN;
            cell->quality = season_end_quality(cell->quality);
            return;
        case CROP_APPLE:
            if (season != SEASON_WINTER)
                break;
            cell->growth.stage = TREE_STAGE_GROWN;
            cell->quality = season_end_quality(cell->quality);
            return;
        case CROP_GRAPE:
            if (season != SEASON_WINTER)
                break;
            cell->growth.stage = TREE_STAGE_GROWN;
            cell->quality = season_end_quality(cell->quality);
            return;
        }
        bool fruit_ready =
            crop_tree_fruit_ready(type, cell->growth.days, cell->growth.sun, cell->growth.water);
        if (!fruit_ready)
            return;
        fruit_spread(index, crop_tree_fruit_count(type));
        cell->growth_counters_clear();
        return;
    }

    // the next stage
    if (crop_stage_max_check(type, (signed char)cell->growth.stage))
        return;
    if (!crop_stage_can_grow(type, (signed char)cell->growth.stage, cell->growth.days,
                             cell->growth.sun, cell->growth.water))
        return;
    counter = cell->growth.stage;
    /* Always true: a stage is at most 7. */
    if (counter < 0x7f) {
        cell->growth.stage = counter + 1;
    }
    if (crop_type_is_mushroom(type)) {
        /* a log growing on from its regrow stage is grown again */
        if (cell->growth.stage == MUSHROOM_STAGE_REGROW + 1)
            cell->growth.stage = MUSHROOM_STAGE_GROWN;
    }
    if (type == CROP_SOYBEAN) {
        /* Soybeans can be picked from the edamame stage on, so their produce's quality is set
         * there. */
        if (cell->growth.stage == SOYBEAN_STAGE_EDAMAME) {
            int gain = crop_stage_quality_gain(type, (signed char)counter, cell->growth.sun,
                                               cell->growth.water);
            if ((cell->final_quality = cell->quality + gain) > ITEM_GRADE_MAX)
                cell->final_quality = ITEM_GRADE_MAX;
        } else {
            int gain = crop_stage_quality_gain(type, (signed char)counter, cell->growth.sun,
                                               cell->growth.water);
            cell->quality += gain;
        }
    } else if (crop_stage_max_check(type, (signed char)cell->growth.stage)) {
        int gain = crop_stage_quality_gain(type, (signed char)counter, cell->growth.sun,
                                           cell->growth.water);
        if ((cell->final_quality = cell->quality + gain) > ITEM_GRADE_MAX)
            cell->final_quality = ITEM_GRADE_MAX;
        if (crop_type_is_fruit_tree(type)) {
            fruit_spread(index, crop_tree_fruit_count(type));
        } else if (crop_type_is_mushroom(type) && cell->growth.picks_left == 0) {
            switch (type) {
            case CROP_SHIITAKE:
                cell->growth.picks_left = SHIITAKE_PICKS;
                break;
            case CROP_TOADSTOOL:
                cell->growth.picks_left = TOADSTOOL_PICKS;
                break;
            case CROP_MATSUTAKE:
                cell->growth.picks_left = MATSUTAKE_PICKS;
                break;
            }
        }
    } else {
        int gain = crop_stage_quality_gain(type, (signed char)counter, cell->growth.sun,
                                           cell->growth.water);
        cell->quality += gain;
    }

    cell->growth_counters_clear();
}

void Ground::debris_place_new_game()
{
    debris_place(true);
}

void Ground::debris_place_daily()
{
    debris_place(false);
}

/* The night's debris on the ranch: how many of each kind comes from the season's table. Each
 * pass places one of every kind still owed on a random free cell; a kind that finds none is
 * dropped. Three kinds change a cell instead: they untill soil, break lumber and fell trees. On
 * Winter's first day the weeds go. After a storm the damage is counted. */
void Ground::debris_place(bool new_game)
{
    bool storm;
    int area;
    int counts[FORAGE_TYPE_COUNT];
    GameDate date;

    map_drop_data_load();
    storm = false;
    if (!new_game) {
        if (weather_get(0) == WEATHER_TYPHOON || weather_get(0) == WEATHER_BLIZZARD) {
            RecordsObject::instance()->storm_damage_add(STORM_DAMAGE_NIGHT);
            storm = true;
        }
    }
    for (area = 0; area < SAVED_GROUND_SLOTS; area++) {
        u16 *tilled_cells;
        u16 *lumber_cells;
        u16 *tree_cells;
        u16 *free_cells;
        u16 *free_blocks;
        u16 tilled_count;
        u16 lumber_count;
        u16 tree_count;
        u16 free_cell_count;
        u16 free_block_count;
        int i;
        bool done;

        if (area != SAVED_GROUND_RANCH) // only the ranch gets debris
            continue;
        grid_set(RANCH_CELL_COUNT, RANCH_GRID_X, RANCH_GRID_Z, RANCH_GRID_W, RANCH_GRID_H);
        cells = GameState::instance()->ranch_cells_get();
        for (int entry = 0; entry < FORAGE_TYPE_COUNT; entry++)
            counts[entry] = map_forage_quota_roll(entry, MAP_RANCH_AREA, new_game);
        if (game_date_season_get() == SEASON_WINTER) {
            game_date_get(&date);
            if (date.day == 0) {
                for (i = 0; i < cell_count; i++) {
                    if (cells[i].type == CROP_WEEDS1 || cells[i].type == CROP_WEEDS2)
                        cell_clear(i, -1);
                }
            }
        }
        tilled_cells = new ("ground.cpp(3506)") u16[cell_count];
        tilled_count = 0;
        lumber_cells = new ("ground.cpp(3508)") u16[cell_count];
        lumber_count = 0;
        tree_cells = new ("ground.cpp(3510)") u16[cell_count];
        tree_count = 0;
        free_cells = new ("ground.cpp(3512)") u16[cell_count];
        free_cell_count = 0;
        free_blocks = new ("ground.cpp(3514)") u16[cell_count];
        free_block_count = 0;
        do {
            for (int group = 0; group < FORAGE_TYPE_COUNT; group++) {
                bool placed = false;
                CropType type = map_forage_type_crop_type(group);

                /* The FORAGE_NIGHT_ kinds run on any night: the season's table untills a few cells
                 * and breaks some lumber on ordinary days. A storm only raises the counts. */
                if (group == FORAGE_NIGHT_UNTILL) {
                    if (counts[group] > 0) {
                        for (int index = 0; index < cell_count; index++) {
                            if (cells[index].type == -1 &&
                                (cells[index].attr & FIELD_ATTR_TILLED) != 0)
                                tilled_cells[tilled_count++] = index;
                        }
                        if (tilled_count != 0) {
                            int index = tilled_cells[rand_up_to(tilled_count - 1)];
                            cells[index].attr &= ~FIELD_ATTR_TILLED;
                            placed = true;
                        }
                        tilled_count = 0;
                    }
                } else if (group == FORAGE_NIGHT_LUMBER_BREAK) {
                    if (counts[group] > 0) {
                        for (int index = 0; index < cell_count; index++) {
                            if (cells[index].type == CROP_LUMBER)
                                lumber_cells[lumber_count++] = index;
                        }
                        if (lumber_count != 0) {
                            i = lumber_cells[rand_up_to(lumber_count - 1)];
                            cell_clear(i, -1);
                            placed = object_place(i, CROP_BROKEN_MATERIAL, 0);
                        }
                        lumber_count = 0;
                    }
                } else if (group == FORAGE_NIGHT_TREE_FELL) {
                    if (counts[group] > 0) {
                        for (i = 0; i < cell_count; i++) {
                            if (crop_type_is_fruit_tree(cells[i].type) && cells[i].stage != 0)
                                tree_cells[tree_count++] = i;
                        }
                        if (tree_count != 0) {
                            i = tree_cells[rand_up_to(tree_count - 1)];
                            cell_clear(i, -1);
                            placed = object_place(i, CROP_STUMP, 0);
                        }
                        tree_count = 0;
                    }
                }
                if (type != CROP_NONE) {
                    if (!crop_type_is_2x2(type)) {
                        if (counts[group] > 0) {
                            for (i = 0; i < cell_count; i++) {
                                if (can_place_object(i, type, 0))
                                    free_cells[free_cell_count++] = i;
                            }
                            if (free_cell_count != 0)
                                placed = object_place(free_cells[rand_up_to(free_cell_count - 1)],
                                                      type, 0);
                            free_cell_count = 0;
                        }
                    } else if (counts[group] > 0) {
                        for (i = 0; i < cell_count; i++) {
                            if (can_place_block(i, type))
                                free_blocks[free_block_count++] = i;
                        }
                        if (free_block_count != 0)
                            placed =
                                block_place(free_blocks[rand_up_to(free_block_count - 1)], type, 0);
                        free_block_count = 0;
                    }
                }
                if (placed) {
                    if (counts[group] > 0)
                        counts[group]--;
                    if (storm) {
                        int amount = 0;

                        if (group <= FORAGE_ROCK)
                            amount = STORM_DAMAGE_DEBRIS;
                        else if (group == FORAGE_NIGHT_UNTILL)
                            amount = STORM_DAMAGE_UNTILLED;
                        if (amount > 0)
                            RecordsObject::instance()->storm_damage_add(amount);
                    }
                } else {
                    counts[group] = 0;
                }
            }
            done = 1;
            for (int entry = 0; entry < FORAGE_TYPE_COUNT; entry++) {
                if (counts[entry] != 0)
                    done = 0;
            }
        } while (!done);
        delete[] tilled_cells;
        delete[] lumber_cells;
        delete[] tree_cells;
        delete[] free_cells;
        delete[] free_blocks;
    }
    map_drop_data_free();
}

/* Build a new mine floor: how many finds are buried, how many rocks stand and how many ores and
 * gems they hold is rolled from the floor's number, then each goes to a random cell. Last, the
 * cell where the player arrives, with the ladder up beside it. */
void Ground::mine_floor_build(MapId map_id)
{
    int buried[MINE_FIND_BURY_COUNT];
    int ores[MINE_MINERAL_COUNT];
    u16 *candidates;
    u16 candidate_count;
    int level;
    int rocks;
    int kind;
    int i;
    bool done;

    mine_table_load();
    if (map_id == MAP_MINEA_ROOM || map_id == MAP_MINEB_ROOM || map_id == MAP_MINEC_ROOM ||
        map_id == MAP_MINEE_ROOM) {
        grid_set(MINE_FLOOR_CELL_COUNT, MINE_FLOOR_GRID_X, MINE_FLOOR_GRID_Z, MINE_FLOOR_W,
                 MINE_FLOOR_H);
        cells = GameState::instance()->mine_floor_cells_get();
        GameState::instance()->mine_floor_cells_clear(cells);
    } else if (map_id == MAP_MINED_ROOM) {
        grid_set(MINE_FLOOR_LARGE_CELL_COUNT, MINE_FLOOR_LARGE_GRID_X, MINE_FLOOR_LARGE_GRID_Z,
                 MINE_FLOOR_LARGE_W, MINE_FLOOR_LARGE_H);
        cells = GameState::instance()->mine_floor_large_cells_get();
        GameState::instance()->mine_floor_large_cells_clear(cells);
    }
    positions = new ("ground.cpp(3720)") VecFx32[cell_count];
    screen_positions = new ("ground.cpp(3721)") GroundCellScreenPos[cell_count];
    ground_sprite_buffer = new ("ground.cpp(3722)") u8[GROUND_SPRITE_BUFFER_SIZE];
    field_cell_positions_fill(positions, grid_x, grid_z, grid_w, grid_h);
    candidates = new ("ground.cpp(3725)") u16[cell_count];
    candidate_count = 0;
    level = GameState::instance()->stat_get(STAT_MINE_FLOOR);
    for (kind = 0; kind < MINE_FIND_BURY_COUNT; kind++)
        buried[kind] = mine_bury_roll(kind, level);
    rocks = mine_rock_roll(level);
    for (kind = 0; kind < MINE_MINERAL_COUNT; kind++)
        ores[kind] = mine_break_roll(kind, level);

    do {
        for (kind = 0; kind < MINE_FIND_BURY_COUNT; kind++) {
            int placed = 0;

            if (buried[kind] > 0) {
                for (i = 0; i < cell_count; i++) {
                    if (mine_buried_find(cells[i].buried, cells[i].buried_find) == -1) {
                        candidates[candidate_count] = i;
                        candidate_count++;
                    }
                }
                if (candidate_count != 0) {
                    i = candidates[rand_up_to(candidate_count - 1)];
                    cells[i].buried = 1;
                    cells[i].buried_find = kind;
                    placed = 1;
                }
                candidate_count = 0;
            }
            if (placed) {
                if (buried[kind] > 0)
                    buried[kind]--;
            } else {
                buried[kind] = 0;
            }
        }
        done = 1;
        for (kind = 0; kind < MINE_FIND_BURY_COUNT; kind++) {
            if (buried[kind] != 0)
                done = 0;
        }
    } while (!done);

    do {
        if (rocks == 0)
            break;

        int placed = 0;

        for (i = 0; i < cell_count; i++) {
            if (can_place_object(i, CROP_MINE_ROCK, 0)) {
                candidates[candidate_count] = i;
                candidate_count++;
            }
        }
        if (candidate_count != 0)
            placed = object_place(candidates[rand_up_to(candidate_count - 1)], CROP_MINE_ROCK, 0);
        candidate_count = 0;
        if (placed) {
            if (rocks > 0)
                rocks--;
        } else {
            rocks = 0;
        }
        done = 1;
        if (rocks != 0)
            done = 0;
    } while (!done);

    bool ores_done;
    do {
        for (int ore = 0; ore < MINE_MINERAL_COUNT; ore++) {
            int placed = 0;

            if (ores[ore] > 0) {
                for (int index = 0; index < cell_count; index++) {
                    if (cells[index].type == CROP_MINE_ROCK) {
                        candidates[candidate_count] = index;
                        candidate_count++;
                    }
                }
                if (candidate_count != 0) {
                    cells[candidates[rand_up_to(candidate_count - 1)]].type =
                        mine_mineral_to_rock_type(ore);
                    placed = 1;
                }
                candidate_count = 0;
            }
            if (placed) {
                if (ores[ore] > 0)
                    ores[ore]--;
            } else {
                ores[ore] = 0;
            }
        }
        ores_done = true;
        /* The passes go on until the metals are placed, not the gems (MINE_MINERAL_PINK_DIAMOND
         * on): a gem kind with more pieces than the metals need passes loses the rest. On a loaded
         * floor that is a bug (mine_floor_restore). */
        for (int ore = 0; ore < MINE_MINERAL_PINK_DIAMOND; ore++) {
            if (ores[ore] != 0)
                ores_done = false;
        }
    } while (!ores_done);

    i = rand_up_to(cell_count - 1);
    {
        VecFx32 *entry = position_at_index(i);

        arrival_x = entry->x;
        arrival_z = entry->z;
    }
    /* cell_clear leaves what is buried: the arrival cell can still hide a pitfall or a coin. */
    if (cells[i].type != -1)
        cell_clear(i, -1);
    mine_floor_ladder_place(i);
    delete[] candidates;
    mine_table_free();
}

/* The floor of a loaded save: leave what is dug up (stairs, pitfalls, the ladder) where it is, move
 * every other find to a new cell and every ore to another rock. Once stairs are dug the floor's
 * other stairs are removed. */
void Ground::mine_floor_reshuffle()
{
    int buried[MINE_FIND_BURY_COUNT];
    int ores[MINE_MINERAL_COUNT];
    u16 *candidates;
    int kind;
    int ore_cell;
    bool stairs_dug;
    bool buried_done;
    u16 candidate_count;

    candidates = new ("ground.cpp(3909)") u16[cell_count];
    candidate_count = 0;
    stairs_dug = false;
    for (kind = 0; kind < MINE_FIND_BURY_COUNT; kind++)
        buried[kind] = 0;
    for (int i = 0; i < cell_count; i++) {
        if (cells[i].buried == 0)
            continue;
        const int find_kind = cells[i].buried_find;
        if (find_kind == MINE_FIND_STAIRS && stairs_dug) {
            cells[i].buried = 0;
            cells[i].buried_find = MINE_FIND_NONE;
            continue;
        }
        /* BUG: the ladder's cell (MINE_FIND_LADDER) counts into buried[] one past its end. The
         * shipped game gets away with it, since the loop that counts the ores clears what it
         * hits; a change to these locals, or another build of this code, can corrupt the stack
         * instead. */
        buried[cells[i].buried_find]++;
        if ((cells[i].attr & FIELD_ATTR_TILLED) != 0) {
            if (find_kind == MINE_FIND_STAIRS) {
                stairs_dug = true;
                buried[find_kind] = 0;
            } else if (find_kind == MINE_FIND_HOLE) {
                buried[find_kind]--;
            }
        } else {
            cells[i].buried = 0;
            cells[i].buried_find = MINE_FIND_NONE;
        }
    }
    for (kind = 0; kind < MINE_MINERAL_COUNT; kind++)
        ores[kind] = 0;
    for (ore_cell = 0; ore_cell < cell_count; ore_cell++) {
        kind = mine_rock_type_to_mineral(cells[ore_cell].type);
        if (kind != -1) {
            ores[kind]++;
            cells[ore_cell].type = CROP_MINE_ROCK;
        }
    }

    do {
        for (int find_kind = 0; find_kind < MINE_FIND_BURY_COUNT; find_kind++) {
            int placed = 0;

            if (buried[find_kind] > 0) {
                for (int i = 0; i < cell_count; i++) {
                    if (mine_buried_find(cells[i].buried, cells[i].buried_find) == -1 &&
                        (cells[i].attr & FIELD_ATTR_TILLED) == 0) {
                        candidates[candidate_count] = i;
                        candidate_count++;
                    }
                }
                if (candidate_count != 0) {
                    int chosen_cell = candidates[rand_up_to(candidate_count - 1)];
                    cells[chosen_cell].buried = 1;
                    cells[chosen_cell].buried_find = find_kind;
                    placed = 1;
                }
                candidate_count = 0;
            }
            if (placed) {
                if (buried[find_kind] > 0)
                    buried[find_kind]--;
            } else {
                buried[find_kind] = 0;
            }
        }
        buried_done = 1;
        for (int find_kind = 0; find_kind < MINE_FIND_BURY_COUNT; find_kind++) {
            if (buried[find_kind] != 0)
                buried_done = 0;
        }
    } while (!buried_done);

    bool ore_done;
    candidate_count = 0;
    do {
        for (int mineral = 0; mineral < MINE_MINERAL_COUNT; mineral++) {
            int placed = 0;

            if (ores[mineral] > 0) {
                for (int i = 0; i < cell_count; i++) {
                    if (cells[i].type == CROP_MINE_ROCK) {
                        candidates[candidate_count] = i;
                        candidate_count++;
                    }
                }
                if (candidate_count != 0) {
                    cells[candidates[rand_up_to(candidate_count - 1)]].type =
                        mine_mineral_to_rock_type(mineral);
                    placed = 1;
                }
                candidate_count = 0;
            }
            if (placed) {
                if (ores[mineral] > 0)
                    ores[mineral]--;
            } else {
                ores[mineral] = 0;
            }
        }
        ore_done = 1;
        /* BUG: the rounds end when the metals are placed, and each places one rock of a kind: of
         * the gems (MINE_MINERAL_PINK_DIAMOND and up) only as many of a kind come back as the
         * metals needed rounds, and at least one. Break the metal rocks, save on the floor and
         * load, and the other gem rocks are plain ones. */
        for (int mineral = 0; mineral < MINE_MINERAL_PINK_DIAMOND; mineral++) {
            if (ores[mineral] != 0)
                ore_done = 0;
        }
    } while (!ore_done);
    delete[] candidates;
}

/* Put the ladder up on a random cell around the arrival cell `index`, in place of what is there;
 * only stairs and the Lithograph stay. When all around must stay, it goes on `index` itself.
 * MAP_MINEA_ROOM gets none. */
bool Ground::mine_floor_ladder_place(int index)
{
    int current;
    int group;
    int slot;
    int found;
    int inner;
    int candidates[FIELD_RING_SIDE * FIELD_RING_SIDE - 1];
    int outer;
    GroundCell *cell;
    int target;

    if (index < 0) {
        return false;
    }
    if (index >= cell_count) {
        return false;
    }
    if (map == MAP_MINEA_ROOM) {
        return false;
    }

    /* BUG: group is not raised to the row above index, as tree_ring_update does. For an arrival
     * cell in column 0 of row 2 or below, the window then takes the far-right cell of the two
     * rows above and of its own row, and rejects the cells beside it: the up-ladder appears on
     * the floor's far right edge. */
    current = (index - grid_w) - 1;
    group = current / grid_w;
    slot = 0;
    found = 0;
    outer = 0;
    do {
        inner = 0;
        do {
            cell = &cells[current];
            if (current == index) {
                current++;
            } else if (current < 0) {
                current++;
            } else if (current < group * grid_w || current > grid_w * (group + 1) - 1) {
                current++;
            } else {
                /* Only the stairs and the Lithograph are safe: the ladder replaces a pitfall,
                 * coin or Black Grass. */
                if (mine_buried_find(cell->buried, cell->buried_find) == MINE_FIND_STAIRS ||
                    mine_buried_find(cell->buried, cell->buried_find) == MINE_FIND_LITHOGRAPH) {
                    current++;
                } else {
                    candidates[slot] = current;
                    found++;
                    current++;
                    slot++;
                }
            }
        } while (++inner < FIELD_RING_SIDE);
        current = current - inner;
        current = current + grid_w;
        group++;
    } while (current < cell_count && ++outer < FIELD_RING_SIDE);

    if (found <= 0) {
        target = 0;
    } else {
        target = candidates[rand_up_to(found - 1)];
    }
    if (found == 0) {
        target = index;
    }

    if (cells[target].type != -1) {
        cell_clear(target, -1);
    }
    cells[target].buried = 1;
    cells[target].buried_find = MINE_FIND_LADDER;
    cells[target].attr = 0;
    cells[target].attr |= FIELD_ATTR_TILLED;
    return true;
}

/* Whether `point` is on the workable part of the ground: in the small greenhouse the lower half,
 * in the rice field one of the four paddies. */
bool Ground::point_in_area(VecFx32 *point)
{
    if (!is_field_area())
        return false;
    if (map == MAP_GREENHOUSE_SMALL_ROOM) {
        fx32 origin_x = grid_x;
        if (origin_x + GRID_EDGE <= point->x &&
            origin_x + FX_Mul(grid_w << FX32_SHIFT, GROUND_CELL_WIDTH) + GROUND_CELL_WIDTH >=
                point->x) {
            int height = grid_h;
            fx32 origin_z = grid_z;
            if (origin_z + FX_Mul((height / 2) << FX32_SHIFT, GROUND_CELL_DEPTH) +
                        GROUND_CELL_HALF_DEPTH <=
                    point->z &&
                origin_z + FX_Mul((height - 1) << FX32_SHIFT, GROUND_CELL_DEPTH) +
                        GROUND_CELL_DEPTH >=
                    point->z)
                return true;
        }
        return false;
    }
    if (map == MAP_RICE_FIELD_AREA) {
        fx32 origin_x = grid_x;
        if (origin_x - GRID_EDGE <= point->x &&
            origin_x + (RICE_PADDY_WIDTH + GRID_EDGE) >= point->x) {
            fx32 origin_z = grid_z;
            if (origin_z - GROUND_CELL_DEPTH <= point->z &&
                origin_z + FX_Mul(grid_h << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH >=
                    point->z)
                return true;
        }
        if (RICE_PADDY_2_LEFT <= point->x && RICE_PADDY_2_RIGHT >= point->x) {
            fx32 origin_z = grid_z;
            if (origin_z - GROUND_CELL_DEPTH <= point->z &&
                origin_z + FX_Mul(grid_h << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH >=
                    point->z)
                return true;
        }
        if (RICE_PADDY_3_LEFT <= point->x && RICE_PADDY_3_RIGHT >= point->x) {
            fx32 origin_z = grid_z;
            if (origin_z - GROUND_CELL_DEPTH <= point->z &&
                origin_z + FX_Mul(grid_h << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH >=
                    point->z)
                return true;
        }
        if (RICE_PADDY_4_LEFT <= point->x && RICE_PADDY_4_RIGHT >= point->x) {
            fx32 origin_z = grid_z;
            if (origin_z - GROUND_CELL_DEPTH <= point->z &&
                origin_z + FX_Mul(grid_h << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH >=
                    point->z)
                return true;
        }
        return false;
    }

    fx32 origin_x = grid_x;
    fx32 origin_z;
    if (origin_x + GRID_EDGE > point->x ||
        origin_x + FX_Mul(grid_w << FX32_SHIFT, GROUND_CELL_WIDTH) + GROUND_CELL_WIDTH < point->x ||
        (origin_z = grid_z) - GROUND_CELL_HALF_DEPTH > point->z ||
        origin_z + FX_Mul((grid_h - 1) << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH <
            point->z)
        return false;
    debug_print_at(1, 0, 23, "@"); /* left over from the developers' tests */
    return true;
}

/* The cell at `point`, a mushroom log before the soil it stands on, or -1. The rice field's
 * cells and the logs do not fill a grid: the cell is the one whose middle is near enough. */
int Ground::index_at_point(VecFx32 *point)
{
    int best_dz = FX32_CONST(10);
    int best = -1;
    int i;
    int j;
    int dx;

    if (point_in_area(point)) {
        if (map == MAP_RICE_FIELD_AREA) {
            for (i = 0; i < cell_count; i++) {
                dx = positions[i].x - point->x;
                int dz = positions[i].z - point->z;

                if (dx < 0)
                    dx = -dx;
                if (dx < GROUND_CELL_HALF_WIDTH) {
                    int adz = dz < 0 ? -dz : dz;

                    if (adz < GROUND_CELL_HALF_DEPTH && dz < best_dz) {
                        best_dz = dz;
                        best = i;
                    }
                }
            }
        } else {
            const int height = grid_h;
            RegionBox grid(
                grid_x + GRID_EDGE, grid_z - GROUND_CELL_HALF_DEPTH,
                grid_x + FX_Mul(grid_w << FX32_SHIFT, GROUND_CELL_WIDTH) + GROUND_CELL_WIDTH,
                grid_z + FX_Mul((height - 1) << FX32_SHIFT, GROUND_CELL_DEPTH) + GROUND_CELL_DEPTH);
            int col = (point->x - grid.left) / GROUND_CELL_WIDTH;
            int row = (point->z - grid.top) / GROUND_CELL_DEPTH;
            /* one test in steps: the compiler makes the original's code only from this shape */
            enum GridBounds { OUT_OF_BOUNDS, IN_BOUNDS };
            GridBounds in_grid = OUT_OF_BOUNDS;
            GridBounds below_top = OUT_OF_BOUNDS;
            GridBounds in_columns = OUT_OF_BOUNDS;

            if (col > -1 && col < grid_w)
                in_columns = IN_BOUNDS;
            if (in_columns && row > -1)
                below_top = IN_BOUNDS;
            if (below_top && row < height)
                in_grid = IN_BOUNDS;
            if (in_grid)
                best = col + row * grid_w;
        }
    }
    if (mushroom_logs != 0) {
        for (j = 0; j < MUSHROOM_LOG_COUNT; j++) {
            dx = mushroom_log_positions[j].x - point->x;
            int dz = mushroom_log_positions[j].z - point->z;

            if (dx < 0)
                dx = -dx;
            if (dx < GROUND_CELL_HALF_WIDTH) {
                int adz = dz < 0 ? -dz : dz;

                if (adz < GROUND_CELL_HALF_DEPTH && dz < best_dz) {
                    best_dz = dz;
                    best = MUSHROOM_LOG_INDEX + j;
                }
            }
        }
    }
    return best;
}

/* The cell or mushroom log under a touch, or -1; only those near the player count. */
int Ground::find_at_touch(u16 *touch_x, u16 *touch_y)
{
    VecFx32 player = *scene->player->pos();

    for (int i = 0; i < cell_count; i++) {
        int dx = player.x - positions[i].x;
        int dz = player.z - positions[i].z;
        int x;
        int y;

        if (dx < 0)
            dx = -dx;
        if (dx > draw_range_x)
            continue;
        if (dz < 0)
            dz = -dz;
        if (dz > draw_range_z)
            continue;
        world_to_screen(&positions[i], &x, &y);
        if (x < 0 || x > GX_LCD_SIZE_X || y < 0 || y > GX_LCD_SIZE_Y)
            continue;
        dx = (s16)(x - CELL_TOUCH_LEFT - *touch_x);
        dz = (s16)(y - CELL_TOUCH_UP - *touch_y);
        if (dx < 0)
            dx = -dx;
        if (dx >= CELL_TOUCH_REACH)
            continue;
        if (dz < 0)
            dz = -dz;
        if (dz < CELL_TOUCH_REACH)
            return i;
    }
    if (mushroom_logs != 0) {
        for (int i = 0; i < MUSHROOM_LOG_COUNT; i++) {
            int dx = player.x - mushroom_log_positions[i].x;
            int dz = player.z - mushroom_log_positions[i].z;
            int x;
            int y;

            if (dx < 0)
                dx = -dx;
            if (dx > draw_range_x)
                continue;
            if (dz < 0)
                dz = -dz;
            if (dz > draw_range_z)
                continue;
            world_to_screen(&mushroom_log_positions[i], &x, &y);
            if (x < 0 || x > GX_LCD_SIZE_X || y < 0 || y > GX_LCD_SIZE_Y)
                continue;
            dx = (s16)(x - *touch_x);
            dz = (s16)(y - *touch_y);
            if (dx < 0)
                dx = -dx;
            if (dx >= CELL_TOUCH_REACH)
                continue;
            if (dz < 0)
                dz = -dz;
            if (dz < CELL_TOUCH_REACH)
                return MUSHROOM_LOG_INDEX + i;
        }
    }
    return -1;
}

VecFx32 *Ground::position_at_index(int index)
{
    if (index >= MUSHROOM_LOG_INDEX)
        return &mushroom_log_positions[index - MUSHROOM_LOG_INDEX];
    return &positions[index];
}

bool Ground::area_is_mine()
{
    return map == MAP_MINEA_ROOM || map == MAP_MINEB_ROOM || map == MAP_MINEC_ROOM ||
           map == MAP_MINED_ROOM || map == MAP_MINEE_ROOM;
}

/* Copy the cell's soil sprite into `sprite`: tilled or watered, in a mine dug, a pitfall, stairs
 * or a ladder. False when there is nothing to draw. A cell with fallen fruit, and an untilled one
 * with an obstacle, give true with no sprite copied; render skips them. */
bool Ground::ground_sprite_select(GroundCell *cell, CellSprite *sprite)
{
    if (cell->attr == 0)
        return false;
    if (cell->attr & FIELD_ATTR_UNWORKABLE)
        return false;
    if (area_is_mine()) {
        if (cell->attr & FIELD_ATTR_TILLED) {
            if (mine_buried_find(cell->buried, cell->buried_find) == MINE_FIND_STAIRS)
                *sprite = *ore_step_sprite;
            else if (mine_buried_find(cell->buried, cell->buried_find) == MINE_FIND_HOLE)
                *sprite = *ore_hole_sprite;
            else if (mine_buried_find(cell->buried, cell->buried_find) == MINE_FIND_LADDER)
                *sprite = *ore_ladder_sprite;
            else
                *sprite = *tilled_sprite;
        } else if (!(cell->attr & FIELD_ATTR_OBSTACLE)) {
            return false;
        }
    } else if (!(cell->attr & FIELD_ATTR_FALLEN_FRUIT)) {
        if (cell->attr & FIELD_ATTR_WATERED) {
            if (map == MAP_RICE_FIELD_AREA)
                *sprite = *tilled_sprite;
            else if (cell->attr & FIELD_ATTR_TILLED)
                *sprite = *watered_sprite;
            else if (!(cell->attr & FIELD_ATTR_OBSTACLE))
                return false;
        } else if (cell->attr & FIELD_ATTR_TILLED) {
            *sprite = *tilled_sprite;
        } else if (!(cell->attr & FIELD_ATTR_OBSTACLE)) {
            return false;
        }
    }
    sprite->draw_flags |= CELL_SPRITE_HIDDEN | CELL_SPRITE_LIT;
    return true;
}

/* Make the objects of what stands on the saved cells. The season may have changed since the last
 * night (the greenhouse's sun): crops out of season wither or go here too. */
void Ground::objects_create()
{
    int i;

    for (i = 0; i < cell_count; i++) {
        GroundCell *cell = &cells[i];
        VecFx32 *pos = &positions[i];
        bool clear;
        bool untilled;
        int wither;

        if (cell->type != -1) {
            if (crop_type_is_break_object(cell->type) || crop_type_is_mine_rock(cell->type)) {
                if (cell->rock.origin == 0) {
                    cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                        GroundObject(pos->x, pos->y, pos->z, i, map);
                }
            } else {
                if (!crop_type_is_fruit(cell->type) && (cell->attr & FIELD_ATTR_TILLED) == 0)
                    cell->attr |= FIELD_ATTR_TILLED;
                clear = 0;
                untilled = 0;
                if (!crop_type_is_fruit_tree(cell->type) && !crop_type_is_mushroom(cell->type)) {
                    wither = 0;
                    if (crop_type_is_grass_or_grain(cell->type)) {
                        /* Wheat is spared here in every season. */
                        if (cell->type != CROP_WHEAT) {
                            if (cell->type == CROP_SOYBEAN || cell->type == CROP_BUCKWHEAT) {
                                if (season != SEASON_SUMMER && season != SEASON_FALL) {
                                    if (cell->growth.stage == 0)
                                        clear = 1;
                                    else
                                        wither = 1;
                                }
                            }
                            if (season == SEASON_WINTER) {
                                clear = 1;
                            } else if (season == SEASON_NONE) {
                                cell->attr &= ~FIELD_ATTR_TILLED;
                                clear = 1;
                                untilled = 1;
                            }
                        }
                    } else {
                        switch (season) {
                        case SEASON_SPRING:
                            if (!crop_type_is_spring(cell->type))
                                wither = 1;
                            break;
                        case SEASON_SUMMER:
                            if (!crop_type_is_summer(cell->type))
                                wither = 1;
                            break;
                        case SEASON_FALL:
                            if (!crop_type_is_fall(cell->type))
                                wither = 1;
                            break;
                        case SEASON_WINTER:
                        default:
                            clear = 1;
                            cell->attr &= ~FIELD_ATTR_TILLED;
                            break;
                        }
                    }
                    if (wither == 1 && crop_type_is_fruit(cell->type))
                        clear = 1;
                    if (clear) {
                        if (cell->type == CROP_GRASS) {
                            if (untilled) {
                                cell_clear(i, -1);
                                continue;
                            }
                            if ((cell->attr & FIELD_ATTR_WITHERED) != 0 ||
                                cell->growth.stage == 0) {
                                cell_clear(i, -1);
                                continue;
                            }
                            cell->growth.stage = 1;
                            continue;
                        }
                        cell_clear(i, -1);
                        continue;
                    }
                    if (wither != 0) {
                        cell->growth.stage = CROP_STAGE_WITHERED;
                        cell->growth_counters_clear();
                        cell->attr |= FIELD_ATTR_WITHERED;
                    }
                }
                cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                    GroundObject(pos->x, pos->y, pos->z, i, map);
            }
        } else {
            cell->object = 0;
        }
    }

    if (mushroom_logs != 0) {
        int j;
        for (j = 0; j < MUSHROOM_LOG_COUNT; j++) {
            GroundCell *cell = &mushroom_logs[j];
            /* The logs' objects get the first six cells' positions: their own are not known
             * before the first update, and GroundObject::render looks them up itself. */
            VecFx32 *pos = &positions[j];

            if (cell->type != -1) {
                cell->object = new (g_object_manager.pool[POOL_GROUND_OBJECT])
                    GroundObject(pos->x, pos->y, pos->z, j + MUSHROOM_LOG_INDEX, map);
            } else {
                cell->object = 0;
            }
        }
    }
}

/* Whether the player is on a map with cells. The chain is one || over the maps; the compiler makes
 * the original's code only from this shape. */
bool Ground::is_field_area()
{
    Map3d *map = map3d;
    bool result = false;
    bool or_minee, or_mined, or_minec, or_mineb, or_minea, or_greenhouse_xl, or_greenhouse_small,
        ranch;
    MapId map_id;

    if (map == 0)
        return result;
    map_id = map->type;
    ranch = or_greenhouse_small = or_greenhouse_xl = or_minea = or_mineb = or_minec = or_mined =
        or_minee = true;
    if (map_id != MAP_RANCH_AREA && map_id != MAP_RICE_FIELD_AREA)
        ranch = false;
    if (!ranch && map_id != MAP_GREENHOUSE_SMALL_ROOM)
        or_greenhouse_small = false;
    if (!or_greenhouse_small && map_id != MAP_GREENHOUSE_XL_ROOM)
        or_greenhouse_xl = false;
    if (!or_greenhouse_xl && map_id != MAP_MINEA_ROOM)
        or_minea = false;
    if (!or_minea && map_id != MAP_MINEB_ROOM)
        or_mineb = false;
    if (!or_mineb && map_id != MAP_MINEC_ROOM)
        or_minec = false;
    if (!or_minec && map_id != MAP_MINED_ROOM)
        or_mined = false;
    if (!or_mined && map_id != MAP_MINEE_ROOM)
        or_minee = false;
    if (or_minee)
        result = true;
    return result;
}

/* Point the ground at the map's saved cells and make its tables. A mine floor is built new,
 * unless the player loads a save made there: then its finds and ores are only moved. */
void Ground::ground_init()
{
    if (map == MAP_RANCH_AREA) {
        grid_set(RANCH_CELL_COUNT, RANCH_GRID_X, RANCH_GRID_Z, RANCH_GRID_W, RANCH_GRID_H);
        cells = GameState::instance()->ranch_cells_get();
        mushroom_logs = GameState::instance()->mushroom_log_cells_get();
        mushroom_log_positions = 0;
        mushroom_log_screen_positions =
            new ("ground.cpp(4836)") GroundCellScreenPos[MUSHROOM_LOG_COUNT];
        mushroom_log_sprite_buffer =
            new ("ground.cpp(4837)") u8[MUSHROOM_LOG_COUNT * sizeof(CellSprite)];
        VecFx32 z = {0, 0, 0};
        mushroom_log_sprites[MUSHROOM_TIMBER] =
            sprite_create_world_files("rom/pics/GROUND_OBJECT/MUSHROOM_TIMBER_MATERIAL.NCBR",
                                      "rom/pics/GROUND_OBJECT/MUSHROOM_TIMBER_MATERIAL.NCLR", z, 0);
        mushroom_log_sprites[MUSHROOM_W_TIMBER] = sprite_create_world_files(
            "rom/pics/GROUND_OBJECT/MUSHROOM_W_TIMBER_MATERIAL.NCBR",
            "rom/pics/GROUND_OBJECT/MUSHROOM_W_TIMBER_MATERIAL.NCLR", z, 0);
        mushroom_log_sprites[MUSHROOM_S_TIMBER] = sprite_create_world_files(
            "rom/pics/GROUND_OBJECT/MUSHROOM_S_TIMBER_MATERIAL.NCBR",
            "rom/pics/GROUND_OBJECT/MUSHROOM_S_TIMBER_MATERIAL.NCLR", z, 0);
        mushroom_log_sprites[MUSHROOM_S_W_TIMBER] = sprite_create_world_files(
            "rom/pics/GROUND_OBJECT/MUSHROOM_S_W_TIMBER_MATERIAL.NCBR",
            "rom/pics/GROUND_OBJECT/MUSHROOM_S_W_TIMBER_MATERIAL.NCLR", z, 0);
    } else if (map == MAP_RICE_FIELD_AREA) {
        grid_set(RICE_FIELD_CELL_COUNT, RICE_FIELD_GRID_X, RICE_FIELD_GRID_Z, RICE_FIELD_GRID_W,
                 RICE_FIELD_GRID_H);
        cells = GameState::instance()->rice_field_cells_get();
    } else if (map == MAP_GREENHOUSE_SMALL_ROOM) {
        int i;
        grid_set(GREENHOUSE_CELL_COUNT, GREENHOUSE_GRID_X, GREENHOUSE_GRID_Z, GREENHOUSE_GRID_W,
                 GREENHOUSE_GRID_H);
        cells = GameState::instance()->greenhouse_cells_get();
        for (i = 0; i < GREENHOUSE_SMALL_FIRST_SOIL_ROW * GREENHOUSE_GRID_W; i++) {
            cells[i].attr |= FIELD_ATTR_UNWORKABLE;
        }
    } else if (map == MAP_GREENHOUSE_XL_ROOM) {
        int i;
        grid_set(GREENHOUSE_CELL_COUNT, GREENHOUSE_GRID_X, GREENHOUSE_GRID_Z, GREENHOUSE_GRID_W,
                 GREENHOUSE_GRID_H);
        cells = GameState::instance()->greenhouse_cells_get();
        for (i = 0; i < GREENHOUSE_SMALL_FIRST_SOIL_ROW * GREENHOUSE_GRID_W; i++) {
            cells[i].attr &= ~FIELD_ATTR_UNWORKABLE;
        }
    } else if (map == MAP_MINEA_ROOM || map == MAP_MINEB_ROOM || map == MAP_MINEC_ROOM ||
               map == MAP_MINED_ROOM || map == MAP_MINEE_ROOM) {
        if (scene->event_id != EVENT_MAP_ENTRY) {
            mine_floor_build(map);
        } else {
            if (map == MAP_MINEA_ROOM || map == MAP_MINEB_ROOM || map == MAP_MINEC_ROOM ||
                map == MAP_MINEE_ROOM) {
                grid_set(MINE_FLOOR_CELL_COUNT, MINE_FLOOR_GRID_X, MINE_FLOOR_GRID_Z, MINE_FLOOR_W,
                         MINE_FLOOR_H);
                cells = GameState::instance()->mine_floor_cells_get();
            } else if (map == MAP_MINED_ROOM) {
                grid_set(MINE_FLOOR_LARGE_CELL_COUNT, MINE_FLOOR_LARGE_GRID_X,
                         MINE_FLOOR_LARGE_GRID_Z, MINE_FLOOR_LARGE_W, MINE_FLOOR_LARGE_H);
                cells = GameState::instance()->mine_floor_large_cells_get();
            }
            positions = new ("ground.cpp(4949)") VecFx32[cell_count];
            screen_positions = new ("ground.cpp(4950)") GroundCellScreenPos[cell_count];
            ground_sprite_buffer = new ("ground.cpp(4951)") u8[GROUND_SPRITE_BUFFER_SIZE];
            field_cell_positions_fill(positions, grid_x, grid_z, grid_w, grid_h);
            mine_floor_reshuffle();
        }
        ore_hole_sprite = mine_ore_hole_sprite_load();
        ore_ladder_sprite = mine_ore_ladder_sprite_load();
        ore_step_sprite = mine_ore_step_sprite_load();
        CellSprite::destroy(tilled_sprite);
        tilled_sprite = mine_ore_dig_sprite_load();
        return;
    }
    positions = new ("ground.cpp(4965)") VecFx32[cell_count];
    screen_positions = new ("ground.cpp(4966)") GroundCellScreenPos[cell_count];
    ground_sprite_buffer = new ("ground.cpp(4967)") u8[GROUND_SPRITE_BUFFER_SIZE];
    field_cell_positions_fill(positions, grid_x, grid_z, grid_w, grid_h);
}

/* Never used. */
static const s32 s_unk_0219f2b4[] = {0x22};
