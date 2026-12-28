/* The items in the toolbar, the rucksack and the house's storage. */
#ifndef IOH_ITEM_CONTAINERS_HPP
#define IOH_ITEM_CONTAINERS_HPP

#include "common/types.h"

struct ItemStack;

/* What sort of thing an item is, by its id: which containers take it, and whether it shares a
 * slot. Tools and held animals never do. */
enum ItemClass {
    /* nothing, or what is never carried: the rucksacks, the six king fish, the coins */
    ITEM_CLASS_NONE = 0,
    ITEM_CLASS_TOOL = 1, /* all but the Fishing Rod; toolbar, rucksack, tool box */
    /* the Fishing Rod, the Bell, medicines, potions, seeds; kept with the tools */
    ITEM_CLASS_SUPPLY = 2,
    ITEM_CLASS_FOOD = 3,      /* crops, products, fish and dishes; refrigerator */
    ITEM_CLASS_GOODS = 4,     /* grains, flowers, ores, materials, feed; cabinet */
    ITEM_CLASS_ACCESSORY = 5, /* beauty box */
    ITEM_CLASS_ANIMAL = 6,    /* held in the hands */
};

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

/* The letter the detail panel gives an item, by its quality, size and freshness added up. */
enum QualityRank {
    QUALITY_RANK_D,
    QUALITY_RANK_C,
    QUALITY_RANK_B,
    QUALITY_RANK_A,
    QUALITY_RANK_S,
    QUALITY_RANK_COUNT,
};

/* The sums the ranks start at. */
#define QUALITY_RANK_C_MIN 300
#define QUALITY_RANK_B_MIN 400
#define QUALITY_RANK_A_MIN 500
#define QUALITY_RANK_S_MIN 590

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
u8 storage_page_count(int level);
bool item_class_is_graded(int item_class);
bool rucksack_has_free_slot(void);
void item_grades_daily_update(void);
bool item_find_in_rucksack(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_tool_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_cabinet(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_in_toolbar(int id, u8 *slot, bool from_start);
int item_count_in_rucksack(int item_id);
int item_count_in_toolbar(int item_id);
int item_count_in_tool_box(int item_id);
bool item_find_next_in_toolbar(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_rucksack(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_tool_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_cabinet(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start);
bool item_find_next_in_quality_improver(int id, u8 *page, u8 *slot, bool from_start);

#endif
