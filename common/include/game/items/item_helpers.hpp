/* Small helpers of the item screens. */
#ifndef IOH_ITEM_HELPERS_HPP
#define IOH_ITEM_HELPERS_HPP

#include "common/types.h"
#include "game/items/item_stack.hpp"

#define HEART_ROW_HEARTS 10

int heart_count(unsigned int friendship, int max);
bool game_state_map_is_indoor(void);
u8 item_grade_weighted_average(u8 current, int current_count, u8 added, int added_count);
bool item_class_is_single(ItemClass item_class);
bool item_class_is_storable(int item_class);

#endif
