/* completion_checks.cpp: the collection-completion milestones: every shippable item shipped, every
 * fish caught, every mine find found. Each queues its event once and sets its statistic. */
#include "game/milestones/completion_checks.hpp"

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"

#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Shipping completion achievement.
 *
 * Once every shippable item (ITEM_TURNIP to ITEM_INDIGO_WONDERFUL, except ITEM_ALEXANDRITE_2,
 * ITEM_BIRD_FEED_2 and ITEM_PET_FOOD_2) has a positive count, queue EVENT_ALL_SHIPPED and set
 * STAT_ALL_SHIPPED_SCENE. */
void shipping_complete_check(void)
{
    GameState *game_state = GameState::instance();
    int id;

    if (game_state->stat_get(STAT_ALL_SHIPPED_SCENE) == 1)
        return;
    for (id = ITEM_TURNIP; id < ITEM_PEDOMETER; id++) {
        if (id == ITEM_ALEXANDRITE_2 || id == ITEM_BIRD_FEED_2 || id == ITEM_PET_FOOD_2)
            continue;
        if (game_state->shipping_count_get(id) <= 0)
            return;
    }
    game_state->pending_event_add(EVENT_ALL_SHIPPED, 0, 0);
    game_state->stat_set(STAT_ALL_SHIPPED_SCENE, 1);
}

/* The fish book complete (every fish caught).
 *
 * When every one of the FISH_BOOK_COUNT fish has been caught, queue EVENT_ALL_FISH and set
 * STAT_ALL_FISH_SCENE. */
void fish_book_complete_check(void)
{
    GameState *game_state = GameState::instance();
    int i;

    if (game_state->stat_get(STAT_ALL_FISH_SCENE) == 1)
        return;
    /* FISH_BOOK_COUNT is every record: the six king fish and the seven junk catches count toward
     * the full book. */
    for (i = 0; i < FISH_BOOK_COUNT; i++) {
        if (game_state->fish_catches_get(i) <= 0)
            return;
    }
    game_state->pending_event_add(EVENT_ALL_FISH, 0, 0);
    game_state->stat_set(STAT_ALL_FISH_SCENE, 1);
}

/* Every mine find found.
 *
 * Every mineral's counter (except ITEM_ALEXANDRITE_2's) and ITEM_LITHOGRAPH's must be positive;
 * then queue EVENT_ALL_MINE_FINDS and set STAT_ALL_MINE_FINDS_SCENE. */
void mine_finds_complete_check(void)
{
    GameState *game_state = GameState::instance();
    int id;

    if (game_state->stat_get(STAT_ALL_MINE_FINDS_SCENE) == 1)
        return;
    for (id = ITEM_JUNK_ORE; id < ITEM_THE_SPRING_SUN; id++) {
        if (id == ITEM_ALEXANDRITE_2)
            continue;
        if (game_state->minerals_dug_get(id) <= 0)
            return;
    }
    if (game_state->minerals_dug_get(ITEM_LITHOGRAPH) <= 0)
        return;
    game_state->pending_event_add(EVENT_ALL_MINE_FINDS, 0, 0);
    game_state->stat_set(STAT_ALL_MINE_FINDS_SCENE, 1);
}
