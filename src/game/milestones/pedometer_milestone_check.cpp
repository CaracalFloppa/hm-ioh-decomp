/* The pedometer milestone: STAT_PEDOMETER_RANK against its cap and the step count against the table
 * pedometer_rank_thresholds; queues EVENT_PEDOMETER_MILESTONE and bumps the statistic. */
#include "game/milestones/pedometer_milestone_check.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The step count each pedometer rank needs. */
static const s32 pedometer_rank_thresholds[] = {10000,    100000,    1000000,
                                                10000000, 100000000, 1000000000};

// --------------------
// FUNCTIONS
// --------------------

void pedometer_milestone_check(void)
{
    GameState *game_state = GameState::instance();
    u32 rank = game_state->stat_get(STAT_PEDOMETER_RANK);

    if (rank >= game_state->stat_max_get(STAT_PEDOMETER_RANK))
        return;
    if (game_state->pedometer_steps < pedometer_rank_thresholds[rank])
        return;
    game_state->pending_event_add(EVENT_PEDOMETER_MILESTONE, rank + 1, 0);
    game_state->stat_add_clamped(STAT_PEDOMETER_RANK, 1);
}
