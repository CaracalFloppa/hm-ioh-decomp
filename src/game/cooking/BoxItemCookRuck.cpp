/* BoxItemCookRuck.cpp: the cells of the cook console's rucksack pages, a CookCell.
 *
 * The class is in game/cooking/BoxItemCookRuck.hpp. */
#include "game/cooking/BoxItemCookRuck.hpp"

#include "common/heap.h"

#include "game/cooking/CookUtil.hpp"
#include "game/items/item_containers.hpp"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemCookRuck::BoxItemCookRuck()
{
}

BoxItemCookRuck::~BoxItemCookRuck()
{
}

/* The page's twelve cells, bound to the rucksack page `page`. */
BoxItemCookRuck *BoxItemCookRuck::array_create(BoxPageRuck *page)
{
    u8 i;
    BoxItemCookRuck *cells = new ("BoxItemCookRuck.cpp(42)") BoxItemCookRuck[ITEM_SLOTS_PER_PAGE];

    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* Where it is: the rucksack, its page and index. */
CookIngredient *BoxItemCookRuck::ingredient_get(CookIngredient *out)
{
    out->container = CONTAINER_RUCKSACK;
    out->page = page_get()->index_get();
    out->slot = index_get();
    return out;
}

u8 BoxItemCookRuck::slot_x()
{
    return rucksack_slot_x(index_get());
}

u8 BoxItemCookRuck::slot_y()
{
    return rucksack_slot_y(index_get());
}

/* The cell's stack from the rucksack page. */
ItemStack *BoxItemCookRuck::stack_read(ItemStack *stack)
{
    return static_cast<BoxPageRuck *>(page_get())->stack_read(stack, index_get());
}

void BoxItemCookRuck::stack_write()
{
}

Cell *BoxItemCookRuck::circle_create()
{
    u8 x = slot_x();
    return rucksack_circle_create(x, slot_y());
}

void BoxItemCookRuck::circle_refresh()
{
    circle_get()->rucksack_circle_play(item_class_get(), hold_state_get());
}
