/* Small helpers: the hearts of a heart row, the indoor test, the toolbar's icons and the item
 * grades. */
#include "game/items/item_helpers.hpp"

#include "common/map_ids.hpp"

#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/player/PlayerUser.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The hearts of a heart row: one for each tenth of `max` begun. */
int heart_count(unsigned int friendship, int max)
{
    int hearts;
    if (friendship == 0)
        return 0;
    hearts = 1.0f + (float)(int)(friendship - 1) / (float)(max / HEART_ROW_HEARTS);
    return hearts >= HEART_ROW_HEARTS ? HEART_ROW_HEARTS : hearts;
}

/* Whether the player is indoors: in a building or the mine. Elsewhere the Alexandrite shows its
 * other picture. */
bool game_state_map_is_indoor(void)
{
    return GameState::instance()->current_map >= MAP_ROOM_FIRST;
}

/* After a menu: the toolbar's icons again, from what its slots now hold, and the held item. */
void FieldScene::player_toolbar_rebuild()
{
    int i;
    Player *current_player = player;
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        ItemStack *stack;
        current_player->toolbar_ctx.slot_teardown(i);
        stack = container_stack_read(CONTAINER_TOOLBAR, 0, i);
        if (!stack->is_empty())
            current_player->toolbar_ctx.slot_install(stack, i);
    }
    current_player->toolbar_ctx.circle_sequences_set();
    current_player->held_item_sync_from_toolbar();
}

/* The grade of two stacks put together: the average over their items, rounded up. */
u8 item_grade_weighted_average(u8 current, int current_count, u8 added, int added_count)
{
    int total = ((current << FX32_SHIFT) * current_count + (added << FX32_SHIFT) * added_count) /
                (current_count + added_count);

    current = total >> FX32_SHIFT;
    if (total - (current << FX32_SHIFT))
        current++;
    return current;
}

/* Whether each takes a slot of its own: tools and held animals. Nothing (ITEM_CLASS_NONE) counts
 * too. */
bool item_class_is_single(ItemClass item_class)
{
    bool result = false;
    switch (item_class) {
    case ITEM_CLASS_NONE:
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_ANIMAL:
        result = true;
        break;
    case ITEM_CLASS_SUPPLY:
    case ITEM_CLASS_FOOD:
    case ITEM_CLASS_GOODS:
    case ITEM_CLASS_ACCESSORY:
        break;
    }
    return result;
}

/* Whether it can be put into storage: all but a held animal. */
bool item_class_is_storable(int item_class)
{
    bool result = false;
    switch (item_class) {
    case ITEM_CLASS_NONE:
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
    case ITEM_CLASS_FOOD:
    case ITEM_CLASS_GOODS:
    case ITEM_CLASS_ACCESSORY:
        result = true;
        break;
    case ITEM_CLASS_ANIMAL:
        break;
    }
    return result;
}
