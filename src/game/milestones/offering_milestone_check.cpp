/* The offerings milestone (STAT_OFFERING_RANK its rank, STAT_OFFERINGS_LIKED the total).
 *
 * When the liked offerings reach the next rank's total, queue EVENT_OFFERING_MILESTONE with that
 * rank. */
#include "game/milestones/offering_milestone_check.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The total each rank needs. */
static const u32 offering_milestone_thresholds[] = {10, 100, 200, 400, 600, 800, 1000};

// --------------------
// FUNCTIONS
// --------------------

void offering_milestone_check(void)
{
    GameState *game_state = GameState::instance();
    u32 rank = game_state->stat_get(STAT_OFFERING_RANK);

    if (rank >= game_state->stat_max_get(STAT_OFFERING_RANK))
        return;
    if (game_state->stat_get(STAT_OFFERINGS_LIKED) < offering_milestone_thresholds[rank])
        return;
    game_state->pending_event_add(EVENT_OFFERING_MILESTONE, rank + 1, 0);
    game_state->stat_add_clamped(STAT_OFFERING_RANK, 1);
}
