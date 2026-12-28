/* Start the next shipping milestone when an item's shipped count reaches its threshold, then check
 * whether every item has been shipped (not for an item already at its last rank). */
#include "game/milestones/shipping_milestone_check.hpp"

#include "common/event_ids.hpp"

#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/milestones/completion_checks.hpp"

#include "system/scene/scene_manager.hpp"

// --------------------
// DATA
// --------------------

/* The shipped count each rank of an item needs. */
static const int shipping_rank_thresholds[SHIPPING_RANKS] = {1000, 2000, 4000, 6000, 8000, 10000};

// --------------------
// FUNCTIONS
// --------------------

static inline FieldScene &first_field_scene(ObjectPool &pool)
{
    return static_cast<FieldScene &>(*pool.live_head->next);
}

void shipping_milestone_check(int item_id)
{
    GameState *game_state = GameState::instance();
    s8 rank = game_state->shipping_rank_get(item_id);

    if (static_cast<unsigned>(rank) >= SHIPPING_RANKS)
        return;
    if (game_state->shipping_count_get(item_id) >= shipping_rank_thresholds[rank]) {
        FieldScene &scene = first_field_scene(*g_scene_pool_table[WORLD_SCENE_FIELD]);
        /* start_event loads the milestone's script over the running one: EVENT_SHIPPING_BIN,
         * which calls this through SCRIPT_CMD_SHIPPING_MILESTONE, stops here and never runs its
         * last command (PLAYER_INPUT_ENABLE). */
        scene.start_event(EVENT_SHIPPING_MILESTONE, rank + 1, item_id, 0, 0, 0, 0, 0);
        rank = game_state->shipping_rank_get(item_id);
        if (rank < SHIPPING_RANKS)
            game_state->shipping_rank_set(item_id, static_cast<s8>(rank + 1));
    }
    shipping_complete_check();
}
