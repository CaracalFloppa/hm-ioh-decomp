/* BoxItemRuck.cpp: the storage screen's rucksack cells, a StorageCell.
 *
 * The class is in ui/rucksack/BoxItemRuck.hpp.
 */
#include "ui/rucksack/BoxItemRuck.hpp"

#include "common/heap.h"

#include "game/items/item_helpers.hpp"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemRuck::BoxItemRuck()
{
}

BoxItemRuck::~BoxItemRuck()
{
}

/* The page's twelve cells, bound to the rucksack page `page`. */
BoxItemRuck *BoxItemRuck::array_create(BoxPageRuck *page)
{
    u8 i;
    BoxItemRuck *cells = new ("BoxItemRuck.cpp(41)") BoxItemRuck[ITEM_SLOTS_PER_PAGE];
    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* Only storable items go in the rucksack. */
bool BoxItemRuck::accepts(u8 item_class)
{
    return item_class_is_storable(item_class);
}

/* The cell's stack from the rucksack page. */
ItemStack *BoxItemRuck::stack_read(ItemStack *stack)
{
    return static_cast<BoxPageRuck *>(page_get())->stack_read(stack, index_get());
}

/* Write the cell's stack back to the rucksack page. */
void BoxItemRuck::stack_write()
{
    static_cast<BoxPageRuck *>(page_get())->stack_write(item_stack(), index_get());
}

Cell *BoxItemRuck::circle_create()
{
    u8 x = slot_x();
    return rucksack_circle_create(x, slot_y());
}

void BoxItemRuck::circle_refresh()
{
    circle_get()->rucksack_circle_play(item_class_get(), hold_state_get());
}

u8 BoxItemRuck::slot_x()
{
    return rucksack_slot_x(index_get());
}

u8 BoxItemRuck::slot_y()
{
    return rucksack_slot_y(index_get());
}
