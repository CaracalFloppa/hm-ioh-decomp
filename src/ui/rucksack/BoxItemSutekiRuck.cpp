/* BoxItemSutekiRuck.cpp: the Wonderful console's rucksack cells, a SutekiCell.
 *
 * The class is in ui/rucksack/BoxItemSutekiRuck.hpp. */
#include "ui/rucksack/BoxItemSutekiRuck.hpp"

#include "common/heap.h"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemSutekiRuck::BoxItemSutekiRuck()
{
}

BoxItemSutekiRuck::~BoxItemSutekiRuck()
{
}

/* The page's twelve cells, bound to the rucksack page `page`. */
BoxItemSutekiRuck *BoxItemSutekiRuck::array_create(BoxPageRuck *page)
{
    u8 i;
    BoxItemSutekiRuck *cells =
        new ("BoxItemSutekiRuck.cpp(41)") BoxItemSutekiRuck[ITEM_SLOTS_PER_PAGE];
    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++)
        cells[i].bind_page(page, i);
    return cells;
}

u8 BoxItemSutekiRuck::slot_x()
{
    return rucksack_slot_x(index_get());
}

u8 BoxItemSutekiRuck::slot_y()
{
    return rucksack_slot_y(index_get());
}

/* The cell's stack from the rucksack page. */
ItemStack *BoxItemSutekiRuck::stack_read(ItemStack *stack)
{
    return static_cast<BoxPageRuck *>(page_get())->stack_read(stack, index_get());
}

/* Write the cell's stack back to the rucksack page. */
void BoxItemSutekiRuck::stack_write()
{
    static_cast<BoxPageRuck *>(page_get())->stack_write(item_stack(), index_get());
}

Cell *BoxItemSutekiRuck::circle_create()
{
    u8 x = slot_x();
    return rucksack_circle_create(x, slot_y());
}

void BoxItemSutekiRuck::circle_refresh()
{
    circle_get()->rucksack_circle_play(item_class_get(), hold_state_get());
}
