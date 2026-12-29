/* player_tool_swing.cpp: the swing of a field tool. begin picks the tool's handler, tick runs it
 * each frame while the swing spreads over the cells, and what the cells give is gathered in
 * yield_stacks. */
#include "game/player/player_tool_swing.hpp"

#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/types.h"

#include "game/development/StructureData.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/forage_manager.hpp"
#include "game/field/ground.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/mines/mine_tables.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A swing's power: the tool's Yellow Wonderfuls plus a bonus that steps up at four and at five
 * of them. */
#define YELLOW_WONDERFULS_FOUR 4
#define YELLOW_WONDERFULS_FULL 5
#define SWING_BONUS_BASE 1
#define SWING_BONUS_FOUR 2
#define SWING_BONUS_FULL 3

// --------------------
// FUNCTIONS
// --------------------

/* A Watering Can loses water without a field too: one unit, or a charged swing's amount. With
 * five Orange Wonderfuls it keeps it. */
inline void PlayerToolSwing::can_drain()
{
    ItemStack *can = source_tool;
    int amount;

    if (can->orange != CAN_ORANGE_NO_DRAIN) {
        if (swing_charged == 0) {
            if (can->water != 0)
                can->water--;
        } else {
            amount = tool.yellow + 1;
            if ((int)can->water - amount < 0)
                can->water = 0;
            else
                can->water = can->water - amount;
        }
    }
}

/* The Hammer has no step for four Yellow Wonderfuls. */
static inline int hammer_bonus(u32 yellow)
{
    return yellow < YELLOW_WONDERFULS_FULL ? SWING_BONUS_BASE : SWING_BONUS_FULL;
}

PlayerToolSwing::PlayerToolSwing()
{
    int i;

    swing_charged = 0;
    no_yellow = 0;
    running = 0;
    for (i = 0; i < TOOL_SWING_YIELD_STACKS; i++)
        yield_stacks[i].reset();
}

PlayerToolSwing::~PlayerToolSwing()
{
}

/* Start a swing. The swing works with a copy of the tool (`tool`). Without a charge the copy loses
 * all its Wonderfuls but the Green ones (and the can's Orange ones), so only the center cell is
 * worked: the rows are laid out before that, but they join the swing by the copy's Blue. */
void PlayerToolSwing::begin(const VecFx32 *position, ItemStack *source, int quarter, u8 charged)
{
    int i;

    pos = *position;
    pos.z -= FX32_CONST(1.5);
    facing_quarter = quarter;
    tool = *source;
    source_tool = source;
    running = 1;
    swing_charged = charged;
    switch (tool.item_id) {
    case ITEM_SICKLE:
        row_setup();
        handler = &PlayerToolSwing::sickle_update;
        break;
    case ITEM_HOE:
        row_setup();
        handler = &PlayerToolSwing::hoe_update;
        break;
    case ITEM_AXE:
        row_setup();
        handler = &PlayerToolSwing::axe_update;
        break;
    case ITEM_HAMMER:
        row_setup();
        handler = &PlayerToolSwing::hammer_update;
        break;
    case ITEM_WATERING_CAN:
        row_setup();
        handler = &PlayerToolSwing::watering_can_update;
        break;
    }
    if (tool.yellow == 0)
        no_yellow = true;
    else
        no_yellow = 0;
    if (charged == 0) {
        tool.red = 0;
        tool.blue = 0;
        tool.yellow = 0;
        if (tool.item_id != ITEM_WATERING_CAN)
            tool.orange = 0;
        tool.indigo = 0;
        tool.purple = 0;
    }
    for (i = 0; i < TOOL_SWING_YIELD_STACKS; i++)
        yield_stacks[i].reset();
    yield_stacks_added = 0;
    cell_worked = 0;
    grain_touched = 0;
}

/* One frame of the swing. At its end it counts towards Worker of the Week when it worked a cell.
 * Off the ranch's grid it works the map's forage, and ends at once on a map without any. */
void PlayerToolSwing::tick(Ground *new_ground)
{
    ground = new_ground;
    if (running == 0)
        return;
    if (ground != 0 || ForageManager::instance()->map != MAP_NONE) {
        running = (this->*handler)();
        if (running != 0)
            return;
        if (cell_worked)
            RecordsObject::instance()->worker_of_the_week_add(1);
        cell_worked = 0;
        if (ground != 0)
            ground->break_object_hits_clear();
        return;
    }
    running = 0;
    if (cell_worked)
        RecordsObject::instance()->worker_of_the_week_add(1);
    cell_worked = 0;
}

bool PlayerToolSwing::is_running()
{
    return running != 0;
}

/* Take what the swing gave: the number of stacks. None, after the Sickle touched a grain it
 * could not reap, says why not (YieldFlushResult). */
int PlayerToolSwing::yield_flush(ItemStack *out)
{
    int i;
    int j;
    ItemStack *slot;
    s16 added;

    for (i = 0; i < TOOL_SWING_YIELD_STACKS; i++) {
        if (yield_stacks[i].item_id != -1)
            out[i] = yield_stacks[i];
    }
    for (j = 0; j < TOOL_SWING_YIELD_STACKS; j++) {
        slot = &yield_stacks[j];
        slot->reset();
    }
    added = yield_stacks_added;
    yield_stacks_added = 0;
    if (!no_yellow) {
        if (swing_charged != 0)
            return (s8)added;
        if (added == 0) {
            if (grain_touched)
                return YIELD_FLUSH_NEEDS_CHARGE;
            return (s8)added;
        }
        return (s8)added;
    } else {
        if (added == 0) {
            if (grain_touched)
                return YIELD_FLUSH_NEEDS_YELLOW;
            return (s8)added;
        }
        return (s8)added;
    }
}

/* The Sickle: cut the grass and the crops. A grain that has sprouted and not withered needs a
 * charged swing with a Yellow Wonderful. */
bool PlayerToolSwing::sickle_update()
{
    ItemStack yield;
    ItemStack forage;
    bool cut_center;
    bool cut_before;
    bool cut_after;
    int i;
    int index;
    Ground *cells;
    ForageManager *forage_manager;

    yield.reset();
    cut_center = true;
    if (ground != 0) {
        if (ground->area_is_mine())
            return false;

        if (crop_type_is_grass_or_grain(ground->cell_type(center_cell))) {
            index = center_cell;
            cells = ground;
            if (cells->cell_type(index) == CROP_RICE || cells->cell_type(index) == CROP_WHEAT ||
                cells->cell_type(index) == CROP_SOYBEAN ||
                cells->cell_type(index) == CROP_BUCKWHEAT) {
                if ((cells->cell_attr(index) & FIELD_ATTR_WITHERED) == 0 &&
                    cells->cell_stage(index) != 0) {
                    if (crop_stage_max_check(cells->cell_type(index), (s8)cells->cell_stage(index)))
                        grain_touched = 1;
                    else if (swing_charged == 0)
                        grain_touched = 1;
                    if (tool.yellow == 0)
                        cut_center = false;
                }
            }
        }
        if (cut_center) {
            yield.reset();
            ground->take_requested = true;
            if (ground->cell_cut(center_cell, &yield))
                cell_worked = 1;
            yield_merge(&yield);
        }

        for (i = 0; i < row_count; i++) {
            cut_before = true;
            cut_after = true;
            if (crop_type_is_grass_or_grain(ground->cell_type(cells_before[i]))) {
                index = cells_before[i];
                cells = ground;
                if (cells->cell_type(index) == CROP_RICE || cells->cell_type(index) == CROP_WHEAT ||
                    cells->cell_type(index) == CROP_SOYBEAN ||
                    cells->cell_type(index) == CROP_BUCKWHEAT) {
                    if ((cells->cell_attr(index) & FIELD_ATTR_WITHERED) == 0 &&
                        cells->cell_stage(index) != 0) {
                        if (crop_stage_max_check(cells->cell_type(index),
                                                 (s8)cells->cell_stage(index)))
                            grain_touched = 1;
                        else if (swing_charged == 0)
                            grain_touched = 1;
                        if (tool.yellow == 0)
                            cut_before = false;
                    }
                }
            }
            if (crop_type_is_grass_or_grain(ground->cell_type(cells_after[i]))) {
                index = cells_after[i];
                cells = ground;
                if (cells->cell_type(index) == CROP_RICE || cells->cell_type(index) == CROP_WHEAT ||
                    cells->cell_type(index) == CROP_SOYBEAN ||
                    cells->cell_type(index) == CROP_BUCKWHEAT) {
                    if ((cells->cell_attr(index) & FIELD_ATTR_WITHERED) == 0 &&
                        cells->cell_stage(index) != 0) {
                        if (crop_stage_max_check(cells->cell_type(index),
                                                 (s8)cells->cell_stage(index)))
                            grain_touched = 1;
                        else if (swing_charged == 0)
                            grain_touched = 1;
                        if (tool.yellow == 0)
                            cut_after = false;
                    }
                }
            }
            if (cut_before) {
                yield.reset();
                ground->take_requested = true;
                if (ground->cell_cut(cells_before[i], &yield))
                    cell_worked = 1;
                yield_merge(&yield);
            }
            if (cut_after) {
                yield.reset();
                ground->take_requested = true;
                if (ground->cell_cut(cells_after[i], &yield))
                    cell_worked = 1;
                yield_merge(&yield);
            }
        }
        return rows_apply();
    }

    if (ForageManager::instance()->map != MAP_NONE) {
        forage.reset();
        forage_manager = ForageManager::instance();
        index = forage_manager->index_near(&pos);
        if (map_forage_type_sickle_cuts(forage_manager->type(index))) {
            u32 forage_level = tool.yellow;
            int bonus = forage_level < YELLOW_WONDERFULS_FOUR   ? SWING_BONUS_BASE
                        : forage_level < YELLOW_WONDERFULS_FULL ? SWING_BONUS_FOUR
                                                                : SWING_BONUS_FULL;
            forage_manager = ForageManager::instance();
            forage_manager->break_hit(forage_manager->index_near(&pos), forage_level + bonus,
                                      &forage, facing_quarter);
        }
        /* Off the grid the Sickle only clears weeds, flowers, grasses and mushrooms: nothing is
         * gathered. */
        forage.item_id = -1;
        return false;
    }
    return false;
}

/* The Hoe: till the cells; in the mine, dig the center cell. */
bool PlayerToolSwing::hoe_update()
{
    ItemStack unused;
    ItemStack yield;
    int i;

    unused.reset();
    if (ground != 0) {
        if (ground->area_is_mine()) {
            yield.reset();
            if (ground->mine_dig(center_cell, &yield))
                cell_worked = 1;
            yield.count = mine_find_count_roll(yield.item_id);
            yield_merge(&yield);
            /* A swing that digs nothing counts too: STAT_MINE_DUG counts swings, not holes. */
            GameState::instance()->stat_add_clamped(STAT_MINE_DUG, 1);
            return false;
        }

        if (center_active) {
            if (ground->till(center_cell, -1))
                cell_worked = 1;
            if ((ground->cell_attr(center_cell) & FIELD_ATTR_PLANTED) ||
                (ground->cell_attr(center_cell) & FIELD_ATTR_OBSTACLE) ||
                (ground->cell_attr(center_cell) & FIELD_ATTR_WITHERED) ||
                (ground->cell_attr(center_cell) & FIELD_ATTR_FALLEN_FRUIT) ||
                (ground->cell_attr(center_cell) & FIELD_ATTR_UNWORKABLE))
                center_active = false;
        }
        for (i = 0; i < row_count; i++) {
            if (cells_before_active[i] != 0) {
                if (ground->till(cells_before[i], -1))
                    cell_worked = 1;
                if ((ground->cell_attr(cells_before[i]) & FIELD_ATTR_PLANTED) ||
                    (ground->cell_attr(cells_before[i]) & FIELD_ATTR_OBSTACLE) ||
                    (ground->cell_attr(cells_before[i]) & FIELD_ATTR_WITHERED) ||
                    (ground->cell_attr(cells_before[i]) & FIELD_ATTR_FALLEN_FRUIT) ||
                    (ground->cell_attr(cells_before[i]) & FIELD_ATTR_UNWORKABLE))
                    cells_before_active[i] = 0;
            }
            if (cells_after_active[i] != 0) {
                if (ground->till(cells_after[i], -1))
                    cell_worked = 1;
                if ((ground->cell_attr(cells_after[i]) & FIELD_ATTR_PLANTED) ||
                    (ground->cell_attr(cells_after[i]) & FIELD_ATTR_OBSTACLE) ||
                    (ground->cell_attr(cells_after[i]) & FIELD_ATTR_WITHERED) ||
                    (ground->cell_attr(cells_after[i]) & FIELD_ATTR_FALLEN_FRUIT) ||
                    (ground->cell_attr(cells_after[i]) & FIELD_ATTR_UNWORKABLE))
                    cells_after_active[i] = 0;
            }
        }
        return rows_apply();
    }
    return false;
}

/* The Axe: chop the stumps and branches. */
bool PlayerToolSwing::axe_update()
{
    ItemStack yield;
    ItemStack yield_before;
    ItemStack yield_after;
    ItemStack forage;
    u32 level;
    int bonus;
    int index;
    int i;
    ForageManager *forage_manager;

    if (ground != 0 && !ground->area_is_mine()) {
        index = center_cell;
        if (crop_type_axe_target(ground->cell_type(index))) {
            yield.reset();
            level = tool.yellow;
            if (level < YELLOW_WONDERFULS_FOUR)
                bonus = SWING_BONUS_BASE;
            else if (level < YELLOW_WONDERFULS_FULL)
                bonus = SWING_BONUS_FOUR;
            else
                bonus = SWING_BONUS_FULL;
            if (ground->break_hit(center_cell, level + bonus, &yield)) {
                cell_worked = 1;
                yield_merge(&yield);
            }
        }
        for (i = 0; i < row_count; i++) {
            if (crop_type_axe_target(ground->cell_type(cells_before[i]))) {
                yield_before.reset();
                level = tool.yellow;
                if (level < YELLOW_WONDERFULS_FOUR)
                    bonus = SWING_BONUS_BASE;
                else if (level < YELLOW_WONDERFULS_FULL)
                    bonus = SWING_BONUS_FOUR;
                else
                    bonus = SWING_BONUS_FULL;
                if (ground->break_hit(cells_before[i], level + bonus, &yield_before)) {
                    cell_worked = 1;
                    yield_merge(&yield_before);
                }
            }
            if (crop_type_axe_target(ground->cell_type(cells_after[i]))) {
                yield_after.reset();
                level = tool.yellow;
                if (level < YELLOW_WONDERFULS_FOUR)
                    bonus = SWING_BONUS_BASE;
                else if (level < YELLOW_WONDERFULS_FULL)
                    bonus = SWING_BONUS_FOUR;
                else
                    bonus = SWING_BONUS_FULL;
                if (ground->break_hit(cells_after[i], level + bonus, &yield_after)) {
                    cell_worked = 1;
                    yield_merge(&yield_after);
                }
            }
        }
        return rows_apply();
    }

    if (ForageManager::instance()->map != MAP_NONE) {
        forage.reset();
        forage_manager = ForageManager::instance();
        index = forage_manager->index_near(&pos);
        if (crop_type_axe_target(map_forage_type_crop_type(forage_manager->type(index)))) {
            u32 forage_level = tool.yellow;
            if (forage_level < YELLOW_WONDERFULS_FOUR)
                bonus = SWING_BONUS_BASE;
            else if (forage_level < YELLOW_WONDERFULS_FULL)
                bonus = SWING_BONUS_FOUR;
            else
                bonus = SWING_BONUS_FULL;
            forage_manager = ForageManager::instance();
            forage_manager->break_hit(forage_manager->index_near(&pos), forage_level + bonus,
                                      &forage, facing_quarter);
        }
        yield_merge(&forage);
        return false;
    }
    return false;
}

/* The Hammer: break the rocks, on the ranch also flatten tilled cells; in the mine only the
 * center cell. */
bool PlayerToolSwing::hammer_update()
{
    ItemStack mine_reset;
    ItemStack mine_yield;
    ItemStack yield;
    ItemStack yield_before;
    ItemStack yield_after;
    ItemStack forage;
    u32 level;
    int bonus;
    int index;
    int i;
    ForageManager *forage_manager;

    if (ground != 0) {
        if (ground->area_is_mine()) {
            mine_reset.reset();
            if (crop_type_hammer_target(ground->cell_type(center_cell))) {
                mine_yield.reset();
                level = tool.yellow;
                bonus = hammer_bonus(level);
                if (ground->break_hit(center_cell, level + bonus, &mine_yield)) {
                    yield_merge(&mine_yield);
                    if (ground->area_is_mine())
                        GameState::instance()->stat_add_clamped(STAT_ROCKS_SMASHED, 1);
                    cell_worked = 1;
                }
            }
            return false;
        }

        /* The mine has returned above, so the area_is_mine tests from here on always pass, and
         * only the mine's branch counts STAT_ROCKS_SMASHED: rocks broken on the ranch never
         * count. */
        if (!ground->area_is_mine())
            ground->untill(center_cell, -1);
        if (crop_type_hammer_target(ground->cell_type(center_cell))) {
            yield.reset();
            level = tool.yellow;
            bonus = hammer_bonus(level);
            if (ground->break_hit(center_cell, level + bonus, &yield)) {
                yield_merge(&yield);
                cell_worked = 1;
            }
        }
        for (i = 0; i < row_count; i++) {
            if (!ground->area_is_mine())
                ground->untill(cells_before[i], -1);
            if (crop_type_hammer_target(ground->cell_type(cells_before[i]))) {
                yield_before.reset();
                level = tool.yellow;
                bonus = hammer_bonus(level);
                if (ground->break_hit(cells_before[i], level + bonus, &yield_before)) {
                    yield_merge(&yield_before);
                    if (ground->area_is_mine())
                        GameState::instance()->stat_add_clamped(STAT_ROCKS_SMASHED, 1);
                    cell_worked = 1;
                }
            }
            if (!ground->area_is_mine())
                ground->untill(cells_after[i], -1);
            if (crop_type_hammer_target(ground->cell_type(cells_after[i]))) {
                yield_after.reset();
                level = tool.yellow;
                bonus = hammer_bonus(level);
                if (ground->break_hit(cells_after[i], level + bonus, &yield_after)) {
                    yield_merge(&yield_after);
                    if (ground->area_is_mine())
                        GameState::instance()->stat_add_clamped(STAT_ROCKS_SMASHED, 1);
                    cell_worked = 1;
                }
            }
        }
        return rows_apply();
    }

    if (ForageManager::instance()->map != MAP_NONE) {
        forage.reset();
        forage_manager = ForageManager::instance();
        index = forage_manager->index_near(&pos);
        if (crop_type_hammer_target(map_forage_type_crop_type(forage_manager->type(index)))) {
            u32 forage_level = tool.yellow;
            bonus = hammer_bonus(forage_level);
            forage_manager = ForageManager::instance();
            forage_manager->break_hit(forage_manager->index_near(&pos), forage_level + bonus,
                                      &forage, facing_quarter);
        }
        yield_merge(&forage);
        return false;
    }
    return false;
}

/* The Watering Can: water the cells. Each takes the Yellow Wonderfuls and one more unit of
 * water, and the swing ends when the can is empty; with five Orange Wonderfuls it uses none. */
bool PlayerToolSwing::watering_can_update()
{
    int i;
    int amount;
    int water;

    if (ground != 0) {
        if (source_tool->orange == CAN_ORANGE_NO_DRAIN) {
            if (ground->water(center_cell, tool.yellow + 1))
                cell_worked = 1;
        } else {
            water = source_tool->water;
            amount = tool.yellow + 1;
            if (water - amount < 0) {
                if (ground->water(center_cell, water))
                    cell_worked = 1;
                /* Water is spent on every cell with an index of 0 or more, whether water() takes
                 * it or not: untilled ground, a blocked cell and, facing down, cells past the
                 * grid's last row. */
                if (center_cell >= 0)
                    source_tool->water = 0;
            } else {
                if (ground->water(center_cell, amount))
                    cell_worked = 1;
                if (center_cell >= 0)
                    source_tool->water = source_tool->water - (tool.yellow + 1);
            }
            if (source_tool->water == 0)
                return false;
        }

        for (i = 0; i < row_count; i++) {
            if (source_tool->orange == CAN_ORANGE_NO_DRAIN) {
                if (ground->water(cells_before[i], tool.yellow + 1))
                    cell_worked = 1;
            } else {
                water = source_tool->water;
                amount = tool.yellow + 1;
                if (water - amount < 0) {
                    if (ground->water(cells_before[i], water))
                        cell_worked = 1;
                    if (cells_before[i] >= 0)
                        source_tool->water = 0;
                } else {
                    if (ground->water(cells_before[i], amount))
                        cell_worked = 1;
                    if (cells_before[i] >= 0)
                        source_tool->water = source_tool->water - (tool.yellow + 1);
                }
                if (source_tool->water == 0)
                    return false;
            }

            if (source_tool->orange == CAN_ORANGE_NO_DRAIN) {
                if (ground->water(cells_after[i], tool.yellow + 1))
                    cell_worked = 1;
            } else {
                water = source_tool->water;
                amount = tool.yellow + 1;
                if (water - amount < 0) {
                    if (ground->water(cells_after[i], water))
                        cell_worked = 1;
                    if (cells_after[i] >= 0)
                        source_tool->water = 0;
                } else {
                    if (ground->water(cells_after[i], amount))
                        cell_worked = 1;
                    if (cells_after[i] >= 0)
                        source_tool->water = source_tool->water - (tool.yellow + 1);
                }
                if (source_tool->water == 0)
                    return false;
            }
        }
        return rows_apply();
    } else {
        if (ForageManager::instance()->map != MAP_NONE) {
            if (source_tool->orange != CAN_ORANGE_NO_DRAIN) {
                amount = tool.yellow + 1;
                water = source_tool->water - amount;
                if (water < 0)
                    source_tool->water = 0;
                else
                    source_tool->water = water;
            }
            return false;
        }
        if (source_tool->orange != CAN_ORANGE_NO_DRAIN) {
            amount = tool.yellow + 1;
            water = source_tool->water - amount;
            if (water < 0)
                source_tool->water = 0;
            else
                source_tool->water = water;
        }
        return false;
    }
}

/* Find the center cell and lay out the rows beside it, as many on each side as Blue Wonderfuls;
 * the Hoe's stop at the first cell that cannot be tilled. Nonzero when there is anything to
 * work. */
int PlayerToolSwing::row_setup()
{
    int i;
    int j;
    bool keep_before;
    bool keep_after;

    if (ground == 0) {
        if (tool.item_id != ITEM_WATERING_CAN)
            return tool.item_id;
        can_drain();
        running = 0;
        return 0;
    }

    center_cell = ground->index_at_point(&pos);
    if (center_cell == -1) {
        if (tool.item_id == ITEM_WATERING_CAN)
            can_drain();
        running = 0;
        return 0;
    }
    if (ground->cell_attr(center_cell) & FIELD_ATTR_UNWORKABLE) {
        running = 0;
        return 0;
    }

    for (i = 0; i < TOOL_SWING_ROW_CELLS; i++) {
        cells_before_active[i] = 0;
        cells_after_active[i] = 0;
        cells_before[i] = -1;
        cells_after[i] = -1;
    }

    if (center_cell < MUSHROOM_LOG_INDEX) {
        keep_before = true;
        keep_after = true;
        for (j = 0; j < tool.blue; j++) {
            cells_before_active[j] = keep_before;
            cells_after_active[j] = keep_after;
            switch (facing_quarter) {
            /* Division truncates toward zero, so left of column 0 on the grid's first row an
             * index still passes the same-line test; the `< -1` tests below catch it. */
            case FACING_QUARTER_DOWN:
            case FACING_QUARTER_UP: {
                int width = ground->grid_w;
                int index = center_cell - (j + 1);
                if (center_cell / width != index / width)
                    cells_before[j] = -1;
                else
                    cells_before[j] = index;
                width = ground->grid_w;
                index = center_cell + (j + 1);
                if (center_cell / width != index / width)
                    cells_after[j] = -1;
                else
                    cells_after[j] = index;
                break;
            }
            case FACING_QUARTER_LEFT:
            case FACING_QUARTER_RIGHT:
                cells_before[j] = center_cell - (j + 1) * ground->grid_w;
                if (cells_before[j] < 0 || cells_before[j] >= ground->cell_count)
                    cells_before[j] = -1;
                cells_after[j] = center_cell + (j + 1) * ground->grid_w;
                if (cells_after[j] < 0 || cells_after[j] >= ground->cell_count)
                    cells_after[j] = -1;
                break;
            }

            /* Only hoe_update reads cells_before_active / cells_after_active: the Sickle, Axe,
             * Hammer and can work every laid-out cell, blocked or not. */
            if (cells_before[j] < -1) {
                cells_before_active[j] = 0;
                cells_before[j] = -1;
                keep_before = false;
            } else if ((ground->cell_attr(cells_before[j]) & FIELD_ATTR_PLANTED) ||
                       (ground->cell_attr(cells_before[j]) & FIELD_ATTR_OBSTACLE) ||
                       (ground->cell_attr(cells_before[j]) & FIELD_ATTR_WITHERED) ||
                       (ground->cell_attr(cells_before[j]) & FIELD_ATTR_FALLEN_FRUIT) ||
                       (ground->cell_attr(cells_before[j]) & FIELD_ATTR_UNWORKABLE)) {
                /* BUG: ground that can't be worked is tested for, but doesn't close the side: only a
                 * breakable object or a crop past its first stage does, and the rice field's banks have
                 * neither. The Hoe tills the paddy behind the bank, too. */
                if (ground->cell_type(cells_before[j]) != CROP_GRASS ||
                    ground->cell_stage(cells_before[j]) != 1) {
                    if (crop_type_is_break_object(ground->cell_type(cells_before[j])) ||
                        ground->cell_stage(cells_before[j]) != 0) {
                        cells_before_active[j] = 0;
                        keep_before = false;
                    }
                }
            }

            if (cells_after[j] < -1) {
                cells_after_active[j] = 0;
                cells_after[j] = -1;
                keep_after = false;
            } else if ((ground->cell_attr(cells_after[j]) & FIELD_ATTR_PLANTED) ||
                       (ground->cell_attr(cells_after[j]) & FIELD_ATTR_OBSTACLE) ||
                       (ground->cell_attr(cells_after[j]) & FIELD_ATTR_WITHERED) ||
                       (ground->cell_attr(cells_after[j]) & FIELD_ATTR_FALLEN_FRUIT) ||
                       (ground->cell_attr(cells_after[j]) & FIELD_ATTR_UNWORKABLE)) {
                if (ground->cell_type(cells_after[j]) != CROP_GRASS ||
                    ground->cell_stage(cells_after[j]) != 1) {
                    if (crop_type_is_break_object(ground->cell_type(cells_after[j])) ||
                        ground->cell_stage(cells_after[j]) != 0) {
                        cells_after_active[j] = 0;
                        keep_after = false;
                    }
                }
            }
        }
    } else {
        for (j = 0; j < tool.blue; j++) {
            cells_before_active[j] = 0;
            cells_after_active[j] = 0;
        }
        tool.red = 0;
        tool.blue = 0;
    }

    start_center_cell = center_cell;
    unk_C2 = 0;
    timer = 0;
    for (i = 0; i < TOOL_SWING_ROW_CELLS; i++)
        row_timers[i] = 0;
    row_count = 0;
    center_active = true;
    return 1;
}

/* One cell to the east (west), or -1 past the end of the grid's line. */
inline void PlayerToolSwing::cell_next(s16 *cell)
{
    s32 index = *cell;
    int line = index / ground->grid_w;

    if (index != -1)
        (*cell)++;
    if (*cell / ground->grid_w > line)
        *cell = -1;
}

inline void PlayerToolSwing::cell_prev(s16 *cell)
{
    s32 index = *cell;
    int line = index / ground->grid_w;

    if (index != -1)
        (*cell)--;
    if (*cell / ground->grid_w < line)
        *cell = -1;
}

/* One frame of the spreading swing: the center cell and the rows that have joined move one cell
 * along the facing, Red Wonderfuls' many times, and one more row joins. False once the last row
 * has run its course. */
bool PlayerToolSwing::rows_apply()
{
    int i;

    switch (facing_quarter) {
    case FACING_QUARTER_DOWN:
        if (timer < tool.red)
            center_cell = center_cell + ground->grid_w;
        else
            center_cell = -1;
        for (i = 0; i < row_count; i++) {
            if (row_timers[i] <= tool.red) {
                if (cells_before[i] != -1)
                    cells_before[i] += ground->grid_w;
                if (cells_after[i] != -1)
                    cells_after[i] += ground->grid_w;
            } else {
                cells_before[i] = -1;
                cells_after[i] = -1;
            }
        }
        break;
    case FACING_QUARTER_RIGHT:
        if (timer < tool.red)
            cell_next(&center_cell);
        else
            center_cell = -1;
        for (i = 0; i < row_count; i++) {
            if (row_timers[i] <= tool.red) {
                cell_next(&cells_before[i]);
                cell_next(&cells_after[i]);
            } else {
                cells_before[i] = -1;
                cells_after[i] = -1;
            }
        }
        break;
    case FACING_QUARTER_UP:
        if (timer < tool.red)
            center_cell = center_cell - ground->grid_w;
        else
            center_cell = -1;
        for (i = 0; i < row_count; i++) {
            if (row_timers[i] <= tool.red) {
                if (cells_before[i] != -1)
                    cells_before[i] -= ground->grid_w;
                if (cells_after[i] != -1)
                    cells_after[i] -= ground->grid_w;
            } else {
                cells_before[i] = -1;
                cells_after[i] = -1;
            }
        }
        break;
    case FACING_QUARTER_LEFT:
        if (timer < tool.red)
            cell_prev(&center_cell);
        else
            center_cell = -1;
        for (i = 0; i < row_count; i++) {
            if (row_timers[i] <= tool.red) {
                cell_prev(&cells_before[i]);
                cell_prev(&cells_after[i]);
            } else {
                cells_before[i] = -1;
                cells_after[i] = -1;
            }
        }
        break;
    }

    timer++;
    for (i = 0; i < TOOL_SWING_ROW_CELLS; i++) {
        if (row_timers[i] <= tool.red)
            row_timers[i]++;
        if (i == row_count)
            break;
    }
    if (row_count < tool.blue)
        row_count++;
    if (tool.red + 1 == row_timers[row_count])
        return false;
    return true;
}

/* Add what a cell gave to yield_stacks; the Orange Wonderfuls multiply it. */
void PlayerToolSwing::yield_merge(ItemStack *yield)
{
    int i;
    int j;
    bool found;

    if (yield->item_id == -1)
        return;

    yield->count = yield->count * (tool.orange + 1);

    found = false;
    for (i = 0; i < TOOL_SWING_YIELD_STACKS; i++) {
        if (yield->item_id == yield_stacks[i].item_id) {
            yield_stacks[i].count += yield->count;
            /* The newest cell always weighs half, however many units the stack has. */
            yield_stacks[i].quality = (yield->quality + yield_stacks[i].quality) / 2;
            yield_stacks[i].size = (yield->size + yield_stacks[i].size) / 2;
            yield_stacks[i].freshness = (yield->freshness + yield_stacks[i].freshness) / 2;
            found = true;
            break;
        }
    }

    if (found)
        return;

    /* BUG: a fifth kind of item in one swing finds no free stack and is dropped, though its
     * cell has already given it up: a wide charged Sickle swing over Fodder grass, wheat,
     * buckwheat and soybeans at both the edamame and the ripe stage loses the last kind it
     * reaches. */
    for (j = 0; j < TOOL_SWING_YIELD_STACKS; j++) {
        if (yield_stacks[j].item_id == -1) {
            yield_stacks[j].item_id = yield->item_id;
            yield_stacks[j].count = yield->count;
            yield_stacks[j].quality = yield->quality;
            yield_stacks[j].size = yield->size;
            yield_stacks[j].freshness = yield->freshness;
            yield_stacks_added++;
            return;
        }
    }
}
