/* player_collapse_handle.cpp: counts a collapse when a gauge is empty and starts its event. */
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/milestones/collapse_milestone_check.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* A gauge is empty: count the collapse and start its event. A milestone's event goes first. Next
 * comes Chelsea's disillusionment, if she is on the island with a yellow heart or more, her second
 * blue heart event ended without the friendly answer, and her fourth yellow one has not been seen.
 * Otherwise it is the usual collapse. */
void player_collapse_handle(void)
{
    GameState *game_state = GameState::instance();

    if (game_state->stamina > 0 && game_state->fullness > 0)
        return;
    game_state->stat_add_clamped(STAT_COLLAPSES, 1);
    if (collapse_milestone_check())
        return;
    if (game_state->inhabitant_state_get(NPC_CHELSEA) == INHABITANT_PRESENT &&
        game_state->inhabitant_friendship_get(NPC_CHELSEA) >= HEART_YELLOW_FRIENDSHIP &&
        game_state->stat_get(STAT_HEART_EVENTS_CHELSEA + HEART_BLUE_2_SEEN) == 1 &&
        game_state->stat_get(STAT_HEART_EVENTS_CHELSEA + HEART_BLUE_2_FRIENDLY_ANSWER) == 0 &&
        game_state->stat_get(STAT_HEART_EVENTS_CHELSEA + HEART_YELLOW_4_SEEN) == 0)
        game_state->pending_event_add(EVENT_DISILLUSIONMENT, 0, 0);
    else
        game_state->pending_event_add(EVENT_COLLAPSE, 0, 0);
}
