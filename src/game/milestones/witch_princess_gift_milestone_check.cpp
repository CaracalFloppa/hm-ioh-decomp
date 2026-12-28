/* The Witch Princess gifts milestone (STAT_WITCH_PRINCESS_GIFT_RANK its rank).
 *
 * When the gifts to the Witch Princess (STAT_WITCH_PRINCESS_GIFTS) reach the next rank's total,
 * queue EVENT_WITCH_PRINCESS_GIFT_MILESTONE with that rank. */
#include "game/milestones/witch_princess_gift_milestone_check.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The total each rank needs. */
static const u32 witch_princess_gift_milestone_thresholds[] = {10, 100, 200, 400, 600, 800, 1000};

// --------------------
// FUNCTIONS
// --------------------

void witch_princess_gift_milestone_check(void)
{
    GameState *game_state = GameState::instance();
    u32 rank = game_state->stat_get(STAT_WITCH_PRINCESS_GIFT_RANK);

    if (rank >= game_state->stat_max_get(STAT_WITCH_PRINCESS_GIFT_RANK))
        return;
    if (game_state->stat_get(STAT_WITCH_PRINCESS_GIFTS) <
        witch_princess_gift_milestone_thresholds[rank])
        return;
    game_state->pending_event_add(EVENT_WITCH_PRINCESS_GIFT_MILESTONE, rank + 1, 0);
    game_state->stat_add_clamped(STAT_WITCH_PRINCESS_GIFT_RANK, 1);
}
