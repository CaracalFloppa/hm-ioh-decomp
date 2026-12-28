/* The thrown-items milestone (STAT_THROWN_ITEM_RANK its rank).
 *
 * When the items thrown (STAT_ITEMS_THROWN) reach the next rank's total, queue
 * EVENT_THROWN_ITEM_MILESTONE with that rank. */
#include "game/milestones/thrown_item_milestone_check.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The total each rank needs. */
static const u32 thrown_item_milestone_thresholds[] = {10, 100, 200, 400, 600, 800, 1000};

// --------------------
// FUNCTIONS
// --------------------

void thrown_item_milestone_check(void)
{
    GameState *game_state = GameState::instance();
    u32 rank = game_state->stat_get(STAT_THROWN_ITEM_RANK);

    if (rank >= game_state->stat_max_get(STAT_THROWN_ITEM_RANK))
        return;
    if (game_state->stat_get(STAT_ITEMS_THROWN) < thrown_item_milestone_thresholds[rank])
        return;
    game_state->pending_event_add(EVENT_THROWN_ITEM_MILESTONE, rank + 1, 0);
    game_state->stat_add_clamped(STAT_THROWN_ITEM_RANK, 1);
}
