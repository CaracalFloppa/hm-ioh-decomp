/* Searching a container's stacks, comparing two, and how fast storage lets items age. */
#include "game/items/container_slots.hpp"

#include "game/items/item_stack.hpp"

// --------------------
// CONSTANTS
// --------------------

/* Lumber storage divides the daily loss by the base, each better material by a step more. */
#define STORAGE_DECAY_DIVISOR_BASE 3
#define STORAGE_DECAY_DIVISOR_STEP 2

// --------------------
// FUNCTIONS
// --------------------

/* The next stack of item `id` after (*page, *slot), or the first one with `from_start`. Its
 * place goes back through `page` and `slot`, which are 0xff when there is none. */
bool stacks_find_next(int id, u8 *page, u8 *slot, ItemStack *stacks, u8 pages, u8 slots_per_page,
                      u8 from_start)
{
    ItemStack *stack;

    if (from_start) {
        *page = 0;
        *slot = 0;
    }
    stack = &stacks[*page * slots_per_page + *slot];
    if (from_start == 0)
        stack++;
    ItemStack *end = &stacks[pages * slots_per_page];
    for (; stack != end; stack++) {
        if (stack->item_id == id) {
            int stack_index = stack - stacks;
            *page = stack_index / ITEM_SLOTS_PER_PAGE;
            *slot = stack_index % ITEM_SLOTS_PER_PAGE;
            return true;
        }
    }
    *page = 0xFF;
    *slot = 0xFF;
    return false;
}

/* The same, but `page` and `slot` are 0 when there is none. */
bool stacks_find_or_reset(int id, u8 *page, u8 *slot, ItemStack *stacks, u8 pages,
                          u8 slots_per_page, u8 from_start)
{
    if (stacks_find_next(id, page, slot, stacks, pages, slots_per_page, from_start))
        return true;
    *page = 0;
    *slot = 0;
    return false;
}

/* Whether the units of `stack`, the same item, may be added: this one is not full, and graded
 * items have the same grades. */
bool ItemStack::can_merge(ItemStack *stack, int graded)
{
    if (count >= ITEM_STACK_MAX)
        return false;
    if (graded == 0)
        return true;
    return item_grades_match(&quality, &stack->quality);
}

bool item_grades_match(u8 *grades, u8 *other_grades)
{
    return grades[ITEM_GRADE_QUALITY] == other_grades[ITEM_GRADE_QUALITY] &&
           grades[ITEM_GRADE_SIZE] == other_grades[ITEM_GRADE_SIZE] &&
           grades[ITEM_GRADE_FRESHNESS] == other_grades[ITEM_GRADE_FRESHNESS];
}

/* How slowly storage of a StorageMaterial lets items age. */
int storage_decay_divisor(int material)
{
    return material * STORAGE_DECAY_DIVISOR_STEP + STORAGE_DECAY_DIVISOR_BASE;
}

/* The freshness an item loses in a day; one with a decay_class of 0 keeps. */
int freshness_daily_loss(int base, u32 decay_class, int divisor)
{
    if (decay_class == 0)
        return 0;
    /* Rounds down, so in storage a low decay_class can lose nothing: no cabinet item has a
     * decay_class above 3, and a Gold Lumber cabinet (divisor 7) keeps all of them fresh in
     * every season. */
    return (base + decay_class) / divisor;
}
