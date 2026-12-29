/* game_state_item_storage.cpp: GameState's item storage: the new game's reset and starting
 * rucksack, then the rucksack, the toolbar, the five storage pieces (the Tool Box, the
 * Refrigerator, the Cabinet, the Beauty Box and the Quality Improver) and the selected tool slot.
 * item_containers.cpp reaches the (page, slot) accessors through tables indexed by
 * ItemContainer. */
#include "game/game_state/game_state_item_storage.hpp"

#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Empties the rucksack, the five storage pieces and the toolbar, and deselects the tool slot. */
void GameState::storage_clear()
{
    rucksack_clear();
    tool_box_clear();
    refrigerator_clear();
    cabinet_clear();
    beauty_box_clear();
    quality_improver_clear();
    toolbar_clear();
    toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
}

/* The rucksack's first slots: the five tools, one Wonderful slot each, and two Turnip Seeds. */
static const ItemStack rucksack_default_stacks[] = {
    {{{0, 0, 0, 0, 0, 0, 0, 1, 0, 0}}, 0, 0, ITEM_SICKLE, 1},
    {{{0, 0, 0, 0, 0, 0, 0, 1, 0, 0}}, 0, 0, ITEM_HOE, 1},
    {{{0, 0, 0, 0, 0, 0, 0, 1, 0, 0}}, 0, 0, ITEM_AXE, 1},
    {{{0, 0, 0, 0, 0, 0, 0, 1, 0, 0}}, 0, 0, ITEM_HAMMER, 1},
    {{{0, 0, 0, 0, 0, 0, 0, 1, 0, 0}}, 0, 0, ITEM_WATERING_CAN, 1},
    {{{0, 0, 0, 0, 0, 0, 0, 0, 0, 0}}, 0, 0, ITEM_TURNIP_SEEDS, 2},
};

/* The storage of a new game (the title scene's): everything emptied, no tool selected, one rucksack
 * page (STAT_RUCKSACK_PAGES), no upgrade of the Tool Box, the Refrigerator, the Cabinet or the
 * Beauty Box and their material stats 0, then rucksack_default_stacks in the first slots. */
void GameState::new_game_storage_init()
{
    unsigned char i;

    rucksack_clear();
    tool_box_clear();
    refrigerator_clear();
    cabinet_clear();
    beauty_box_clear();
    quality_improver_clear();
    toolbar_clear();
    toolbar_slot_selected_set(TOOLBAR_SLOT_NONE);
    stat_set(STAT_RUCKSACK_PAGES, 1);
    game_state_tool_box_upgrade_level_set(STORAGE_UPGRADE_NONE);
    game_state_refrigerator_upgrade_level_set(STORAGE_UPGRADE_NONE);
    game_state_cabinet_upgrade_level_set(STORAGE_UPGRADE_NONE);
    game_state_beauty_box_upgrade_level_set(STORAGE_UPGRADE_NONE);
    stat_set(STAT_TOOL_BOX_MATERIAL, 0);
    stat_set(STAT_REFRIGERATOR_MATERIAL, 0);
    stat_set(STAT_CABINET_MATERIAL, 0);
    stat_set(STAT_BEAUTY_BOX_MATERIAL, 0);
    for (i = 0; i < ARRAY_COUNT(rucksack_default_stacks); i++)
        container_stack_write(&rucksack_default_stacks[i], CONTAINER_RUCKSACK, 0, i);
}

ItemStack *GameState::rucksack_stack(u8 page, u8 slot)
{
    return &rucksack[page][slot];
}

ItemStack *GameState::tool_box_stack(u8 page, u8 slot)
{
    return &tool_box[page][slot];
}

ItemStack *GameState::refrigerator_stack(u8 page, u8 slot)
{
    return &refrigerator[page][slot];
}

ItemStack *GameState::cabinet_stack(u8 page, u8 slot)
{
    return &cabinet[page][slot];
}

ItemStack *GameState::beauty_box_stack(u8 page, u8 slot)
{
    return &beauty_box[page][slot];
}

ItemStack *GameState::quality_improver_stack(u8 page, u8 slot)
{
    return &quality_improver[page][slot];
}

/* The toolbar has one page. */
ItemStack *GameState::toolbar_stack(u8 unused, u8 slot)
{
    return toolbar_slot(slot);
}

ItemStack *GameState::toolbar_slot(u8 slot)
{
    return &toolbar[slot];
}

void GameState::rucksack_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    rucksack[page][slot] = *stack;
}

void GameState::tool_box_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    tool_box[page][slot] = *stack;
}

void GameState::refrigerator_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    refrigerator[page][slot] = *stack;
}

void GameState::cabinet_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    cabinet[page][slot] = *stack;
}

void GameState::beauty_box_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    beauty_box[page][slot] = *stack;
}

void GameState::quality_improver_stack_store(const ItemStack *stack, u8 page, u8 slot)
{
    quality_improver[page][slot] = *stack;
}

void GameState::toolbar_slot_store(const ItemStack *stack, int slot)
{
    toolbar[slot] = *stack;
}

void GameState::toolbar_stack_store(const ItemStack *stack, u8 unused, u8 slot)
{
    toolbar_slot_store(stack, slot);
}

/* The toolbar slot in the player's hand, TOOLBAR_SLOT_NONE: none (the player's own copy is the
 * authoritative one). */
u8 GameState::toolbar_slot_selected()
{
    return toolbar_slot_ui_mirror;
}

void GameState::toolbar_slot_selected_set(int slot)
{
    toolbar_slot_ui_mirror = slot;
}

ItemStack *GameState::rucksack_base()
{
    return rucksack[0];
}

ItemStack *GameState::tool_box_base()
{
    return tool_box[0];
}

ItemStack *GameState::refrigerator_base()
{
    return refrigerator[0];
}

ItemStack *GameState::cabinet_base()
{
    return cabinet[0];
}

ItemStack *GameState::beauty_box_base()
{
    return beauty_box[0];
}

ItemStack *GameState::quality_improver_base()
{
    return quality_improver[0];
}

ItemStack *GameState::toolbar_base()
{
    return toolbar;
}

void GameState::rucksack_stack_reset(u8 page, u8 slot)
{
    rucksack[page][slot].reset();
}

void GameState::tool_box_stack_reset(u8 page, u8 slot)
{
    tool_box[page][slot].reset();
}

void GameState::refrigerator_stack_reset(u8 page, u8 slot)
{
    refrigerator[page][slot].reset();
}

void GameState::cabinet_stack_reset(u8 page, u8 slot)
{
    cabinet[page][slot].reset();
}

void GameState::beauty_box_stack_reset(u8 page, u8 slot)
{
    beauty_box[page][slot].reset();
}

void GameState::quality_improver_stack_reset(u8 page, u8 slot)
{
    quality_improver[page][slot].reset();
}

/* Emptying the selected slot puts the tool away. */
void GameState::toolbar_slot_clear(int slot)
{
    if (toolbar_slot_ui_mirror == slot)
        toolbar_slot_ui_mirror = TOOLBAR_SLOT_NONE;
    toolbar[slot].reset();
}

void GameState::toolbar_stack_reset(u8 unused, u8 slot)
{
    toolbar_slot_clear(slot);
}

/* The upgrades built, 0 to 3 (STAT_TOOL_BOX_UPGRADE_1 and the two after it, and so for each piece).
 * Each opens three more pages (storage_page_count). */
StorageUpgrade GameState::tool_box_upgrade_level()
{
    if (stat_get(STAT_TOOL_BOX_UPGRADE_3) == BUILD_DONE)
        return STORAGE_UPGRADE_3;
    if (stat_get(STAT_TOOL_BOX_UPGRADE_2) == BUILD_DONE)
        return STORAGE_UPGRADE_2;
    return stat_get(STAT_TOOL_BOX_UPGRADE_1) == BUILD_DONE ? STORAGE_UPGRADE_1
                                                           : STORAGE_UPGRADE_NONE;
}

StorageUpgrade GameState::refrigerator_upgrade_level()
{
    if (stat_get(STAT_REFRIGERATOR_UPGRADE_3) == BUILD_DONE)
        return STORAGE_UPGRADE_3;
    if (stat_get(STAT_REFRIGERATOR_UPGRADE_2) == BUILD_DONE)
        return STORAGE_UPGRADE_2;
    return stat_get(STAT_REFRIGERATOR_UPGRADE_1) == BUILD_DONE ? STORAGE_UPGRADE_1
                                                               : STORAGE_UPGRADE_NONE;
}

StorageUpgrade GameState::cabinet_upgrade_level()
{
    if (stat_get(STAT_CABINET_UPGRADE_3) == BUILD_DONE)
        return STORAGE_UPGRADE_3;
    if (stat_get(STAT_CABINET_UPGRADE_2) == BUILD_DONE)
        return STORAGE_UPGRADE_2;
    return stat_get(STAT_CABINET_UPGRADE_1) == BUILD_DONE ? STORAGE_UPGRADE_1
                                                          : STORAGE_UPGRADE_NONE;
}

StorageUpgrade GameState::beauty_box_upgrade_level()
{
    if (stat_get(STAT_BEAUTY_BOX_UPGRADE_3) == BUILD_DONE)
        return STORAGE_UPGRADE_3;
    if (stat_get(STAT_BEAUTY_BOX_UPGRADE_2) == BUILD_DONE)
        return STORAGE_UPGRADE_2;
    return stat_get(STAT_BEAUTY_BOX_UPGRADE_1) == BUILD_DONE ? STORAGE_UPGRADE_1
                                                             : STORAGE_UPGRADE_NONE;
}

void GameState::rucksack_clear()
{
    item_stack_array_clear(rucksack[0], RUCKSACK_PAGE_MAX * ITEM_SLOTS_PER_PAGE);
}

void GameState::tool_box_clear()
{
    item_stack_array_clear(tool_box[0], STORAGE_PAGE_MAX * ITEM_SLOTS_PER_PAGE);
}

void GameState::refrigerator_clear()
{
    item_stack_array_clear(refrigerator[0], STORAGE_PAGE_MAX * ITEM_SLOTS_PER_PAGE);
}

void GameState::cabinet_clear()
{
    item_stack_array_clear(cabinet[0], STORAGE_PAGE_MAX * ITEM_SLOTS_PER_PAGE);
}

void GameState::beauty_box_clear()
{
    item_stack_array_clear(beauty_box[0], STORAGE_PAGE_MAX * ITEM_SLOTS_PER_PAGE);
}

void GameState::quality_improver_clear()
{
    item_stack_array_clear(quality_improver[0], QUALITY_IMPROVER_PAGES * ITEM_SLOTS_PER_PAGE);
}

void GameState::toolbar_clear()
{
    item_stack_array_clear(toolbar, TOOLBAR_SLOT_COUNT);
}

/* Set an upgrade level: the first `level` of its three stats BUILD_DONE, the rest BUILD_NONE. */
void game_state_tool_box_upgrade_level_set(StorageUpgrade level)
{
    GameState *game = GameState::instance();

    switch (level) {
    case STORAGE_UPGRADE_NONE:
        game->stat_set(STAT_TOOL_BOX_UPGRADE_1, BUILD_NONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_1:
        game->stat_set(STAT_TOOL_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_2:
        game->stat_set(STAT_TOOL_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_3:
        game->stat_set(STAT_TOOL_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_TOOL_BOX_UPGRADE_3, BUILD_DONE);
        break;
    }
}

void game_state_refrigerator_upgrade_level_set(StorageUpgrade level)
{
    GameState *game = GameState::instance();

    switch (level) {
    case STORAGE_UPGRADE_NONE:
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_1, BUILD_NONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_1:
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_2:
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_3:
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_REFRIGERATOR_UPGRADE_3, BUILD_DONE);
        break;
    }
}

void game_state_cabinet_upgrade_level_set(StorageUpgrade level)
{
    GameState *game = GameState::instance();

    switch (level) {
    case STORAGE_UPGRADE_NONE:
        game->stat_set(STAT_CABINET_UPGRADE_1, BUILD_NONE);
        game->stat_set(STAT_CABINET_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_CABINET_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_1:
        game->stat_set(STAT_CABINET_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_CABINET_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_CABINET_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_2:
        game->stat_set(STAT_CABINET_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_CABINET_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_CABINET_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_3:
        game->stat_set(STAT_CABINET_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_CABINET_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_CABINET_UPGRADE_3, BUILD_DONE);
        break;
    }
}

void game_state_beauty_box_upgrade_level_set(StorageUpgrade level)
{
    GameState *game = GameState::instance();

    switch (level) {
    case STORAGE_UPGRADE_NONE:
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_1, BUILD_NONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_1:
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_2, BUILD_NONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_2:
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_3, BUILD_NONE);
        break;
    case STORAGE_UPGRADE_3:
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_1, BUILD_DONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_2, BUILD_DONE);
        game->stat_set(STAT_BEAUTY_BOX_UPGRADE_3, BUILD_DONE);
        break;
    }
}

/* Empty `count` stacks (zeroed, item id -1); returns the count. */
int item_stack_array_clear(ItemStack *stacks, u32 count)
{
    MI_CpuFill8(stacks, 0, count * sizeof(ItemStack));
    /* i is a byte: a count above 255 never ends the loop. */
    u8 i = 0;
    ItemStack *stack = stacks;

    for (; i < count; i++, stack++)
        stack->item_id = -1;
    return i;
}
