/* The swing of a field tool (Player::tool_swing): from the cell in front of the player it
 * spreads to rows beside it and moves on along the facing, frame by frame, by the tool's
 * Wonderfuls. Off the ranch's grid it works the map's forage. */
#ifndef IOH_PLAYER_TOOL_SWING_HPP
#define IOH_PLAYER_TOOL_SWING_HPP

#include "common/types.h"

#include "game/field/ground.hpp"
#include "game/items/item_stack.hpp"

#define TOOL_SWING_YIELD_STACKS 4
#define TOOL_SWING_ROW_CELLS 16

/* Why yield_flush gives no stacks after the Sickle touched a grain. */
enum YieldFlushResult {
    YIELD_FLUSH_NEEDS_YELLOW = -1, /* the Sickle has no Yellow Wonderful */
    YIELD_FLUSH_NEEDS_CHARGE = -2, /* it has one, but the swing was not charged */
};

class PlayerToolSwing
{
  public:
    PlayerToolSwing();
    virtual ~PlayerToolSwing();

    /* Start a swing of the toolbar's stack `source` at a point; `charged` is
     * Player::swing_charged. */
    void begin(const VecFx32 *position, ItemStack *source, int quarter, u8 charged);
    void tick(Ground *new_ground);
    bool is_running();
    int yield_flush(ItemStack *out); /* the number of stacks, or a YieldFlushResult */

  private:
    bool sickle_update();
    bool hoe_update();
    bool axe_update();
    bool hammer_update();
    bool watering_can_update();
    int row_setup();
    bool rows_apply();
    void yield_merge(ItemStack *yield);
    void cell_next(s16 *cell);
    void cell_prev(s16 *cell);
    void can_drain();

    Ground *ground; /* 0 off the ranch's grid */
    ItemStack tool; /* a copy, without the Wonderfuls that an uncharged swing does not use */
    ItemStack *source_tool; /* the toolbar's stack: the Watering Can's water */
    VecFx32 pos;
    s32 facing_quarter;
    u8 swing_charged;
    bool no_yellow; /* the tool has no Yellow Wonderful, charged or not */
    /* a ripe grain was reached, or by an uncharged swing one that is still growing */
    bool grain_touched;
    /* what the cells gave, item_id -1 for a free one */
    ItemStack yield_stacks[TOOL_SWING_YIELD_STACKS];
    s16 yield_stacks_added;
    /* The cells being worked now, -1 for none: the center one and those beside it, nearest
     * first. */
    s16 center_cell;
    s16 cells_before[TOOL_SWING_ROW_CELLS];
    s16 cells_after[TOOL_SWING_ROW_CELLS];
    s16 timer; /* frames, for the center cell; row_timers since each row joined */
    s16 row_timers[TOOL_SWING_ROW_CELLS];
    s16 unk_C2;            /* cleared, never read */
    s16 start_center_cell; /* center_cell when the swing began */
    s16 row_count;         /* the rows that have joined */
    /* Whether the Hoe can still move on, or was stopped by a cell in its way. */
    bool center_active;
    u8 cells_before_active[TOOL_SWING_ROW_CELLS];
    u8 cells_after_active[TOOL_SWING_ROW_CELLS];
    bool cell_worked;
    u8 running;
    bool (PlayerToolSwing::*handler)();
};

IOH_CHECK_SIZE(PlayerToolSwing, 0xF4);

#endif /* IOH_PLAYER_TOOL_SWING_HPP */
