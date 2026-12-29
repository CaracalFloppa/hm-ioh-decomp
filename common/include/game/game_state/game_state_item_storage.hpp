/* game_state_item_storage.hpp: the storage upgrade setters and the stack-array clear. The file's
 * GameState members (the rucksack, toolbar and storage stacks) are declared in
 * game/game_state/game_state.hpp. */
#ifndef IOH_GAME_STATE_ITEM_STORAGE_HPP
#define IOH_GAME_STATE_ITEM_STORAGE_HPP

#include "common/types.h"
#include "game/items/item_stack.hpp"

struct ItemStack;
void game_state_tool_box_upgrade_level_set(StorageUpgrade level);
void game_state_refrigerator_upgrade_level_set(StorageUpgrade level);
void game_state_cabinet_upgrade_level_set(StorageUpgrade level);
void game_state_beauty_box_upgrade_level_set(StorageUpgrade level);
int item_stack_array_clear(ItemStack *stacks, u32 count);

#endif
