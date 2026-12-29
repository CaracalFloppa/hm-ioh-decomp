/* Searching a container's stacks, comparing two, and how fast storage lets items age. */
#ifndef IOH_CONTAINER_SLOTS_HPP
#define IOH_CONTAINER_SLOTS_HPP

#include "common/types.h"

struct ItemStack;

/* `id` is an ItemId. */
bool stacks_find_next(int id, u8 *page, u8 *slot, ItemStack *stacks, u8 pages, u8 slots_per_page,
                      u8 from_start);
bool stacks_find_or_reset(int id, u8 *page, u8 *slot, ItemStack *stacks, u8 pages,
                          u8 slots_per_page, u8 from_start);
bool item_grades_match(u8 *grades, u8 *other_grades);
int storage_decay_divisor(int material);
int freshness_daily_loss(int base, u32 decay_class, int divisor);

#endif
