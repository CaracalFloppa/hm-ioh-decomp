/* The collapse-count milestone (STAT_COLLAPSE_RANK its rank).
 *
 * True when it raised the rank; false when the collapse count (STAT_COLLAPSES) has not reached the
 * next threshold, and at the last rank. EVENT_COLLAPSE_MILESTONE's message says pitfalls; it counts
 * collapses from any cause. */
#include "game/milestones/collapse_milestone_check.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The total each rank needs. */
static const u32 collapse_milestone_thresholds[] = {50, 100, 150, 200, 250, 300, 350};

// --------------------
// FUNCTIONS
// --------------------

bool collapse_milestone_check(void)
{
    GameState *game_state = GameState::instance();
    u32 rank = game_state->stat_get(STAT_COLLAPSE_RANK);

    if (rank >= game_state->stat_max_get(STAT_COLLAPSE_RANK))
        return false;
    if (game_state->stat_get(STAT_COLLAPSES) < collapse_milestone_thresholds[rank])
        return false;
    game_state->pending_event_add(EVENT_COLLAPSE_MILESTONE, rank + 1, 0);
    game_state->stat_add_clamped(STAT_COLLAPSE_RANK, 1);
    return true;
}
