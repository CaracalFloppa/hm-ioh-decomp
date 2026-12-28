/* The fish book milestones: a fish's catches against the next rank's threshold. */
#include "game/milestones/fish_book_milestone_check.hpp"

#include "common/event_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* The catches each fish-book rank of a fish needs. */
static const u32 fish_book_catch_thresholds[FISH_BOOK_RANKS] = {100, 200, 400, 600, 800, 1000};

// --------------------
// FUNCTIONS
// --------------------

void fish_book_milestone_check(int fish)
{
    GameState *game_state = GameState::instance();
    int rank;

    rank = game_state->fish_rank_get(fish);
    if ((u32)rank >= FISH_BOOK_RANKS)
        return;
    if (game_state->fish_catches_get(fish) < (int)fish_book_catch_thresholds[rank])
        return;
    /* pending_event_add drops the event while another EVENT_FISH_BOOK_MILESTONE (any fish) is
     * waiting or all PENDING_EVENT_COUNT slots are taken; the rank rises either way, so that
     * rank's event is lost. */
    game_state->pending_event_add(EVENT_FISH_BOOK_MILESTONE, rank + 1, fish);
    rank = game_state->fish_rank_get(fish);
    if (rank >= FISH_BOOK_RANKS)
        return;
    game_state->fish_rank_set(fish, (s8)(rank + 1));
}
