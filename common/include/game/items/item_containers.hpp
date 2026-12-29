/* The items in the toolbar, the rucksack and the house's storage. */
#ifndef IOH_ITEM_CONTAINERS_HPP
#define IOH_ITEM_CONTAINERS_HPP

#include "common/item_ids.hpp"
#include "common/types.h"
#include "game/items/item_stack.hpp"

/* The item containers: the toolbar's four slots, the rucksack, and the house's storage pieces. */
enum ContainerKind {
    CONTAINER_NONE = 0,
    CONTAINER_TOOLBAR = 1,
    CONTAINER_RUCKSACK = 2,
    CONTAINER_TOOL_BOX = 3,
    CONTAINER_REFRIGERATOR = 4,
    CONTAINER_CABINET = 5,
    CONTAINER_BEAUTY_BOX = 6,
    CONTAINER_QUALITY_IMPROVER = 7,
    CONTAINER_KIND_COUNT = 8,
};

/* `id` and `item_id` are ItemIds, `container` a ContainerKind. */
ItemStack *container_stack_read(int container, u8 page, u8 slot);
void container_stack_write(const ItemStack *stack, int container, u8 page, u8 slot);
void container_stack_clear(int container, u8 page, u8 slot);
int item_count_owned(int item_id);
int containers_count_units(int item_id, const int *containers, int container_count);
int container_count_units(int item_id, int container);
int container_free_slots(int container);
bool item_find_next(int id, int container, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_list(int item_id, const int *containers, int count, int *container_index,
                            u8 *page, u8 *slot, bool from_start);
u8 storage_page_count(StorageUpgrade level);
bool item_class_is_graded(int item_class);
bool rucksack_has_free_slot(void);
void item_grades_daily_update(void);
bool item_find_in_rucksack(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_tool_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_cabinet(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_toolbar(int id, u8 *slot, bool from_start);
int item_count_in_rucksack(ItemId item_id);
int item_count_in_toolbar(ItemId item_id);
int item_count_in_tool_box(ItemId item_id);
bool item_find_next_in_toolbar(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_rucksack(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_tool_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_cabinet(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_quality_improver(int id, u8 *page, u8 *slot, bool from_start);

#endif
