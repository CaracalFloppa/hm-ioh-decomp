/* BoxItemSutekiEquip.cpp: the Wonderful console's equipment cells, a SutekiCell.
 *
 * The class is in ui/rucksack/BoxItemSutekiEquip.hpp. */
#include "ui/rucksack/BoxItemSutekiEquip.hpp"

#include "common/heap.h"

#include "game/items/item_containers.hpp"

#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemSutekiEquip::BoxItemSutekiEquip()
{
}

BoxItemSutekiEquip::~BoxItemSutekiEquip()
{
}

/* The page's four cells, bound to the equipment page `page`. */
BoxItemSutekiEquip *BoxItemSutekiEquip::array_create(EquipPage *page)
{
    u8 i;
    BoxItemSutekiEquip *cells =
        new ("BoxItemSutekiEquip.cpp(41)") BoxItemSutekiEquip[TOOLBAR_SLOT_COUNT];

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++)
        cells[i].bind_page(page, i);
    return cells;
}

/* The page keeps the selected slot, and the circle shows it. */
void BoxItemSutekiEquip::on_select()
{
    if (selected_get()) {
        static_cast<EquipPage *>(page_get())->slot_select(index_get());
    } else {
        static_cast<EquipPage *>(page_get())->slot_select(EQUIP_SLOT_NONE);
    }
    circle_refresh();
}

/* Deselect once the stack is empty. */
void BoxItemSutekiEquip::deselect()
{
    if (selected_get() == 0)
        return;
    if (!item_stack()->is_empty())
        return;
    selected_set(0);
}

Cell *BoxItemSutekiEquip::circle_create()
{
    u8 x = slot_x();
    return equip_circle_create(x, slot_y());
}

void BoxItemSutekiEquip::circle_refresh()
{
    circle_get()->equip_circle_play(item_class_get(), hold_state_get(), selected_get());
}

u8 BoxItemSutekiEquip::slot_x()
{
    return equip_slot_x(index_get());
}

/* By the place of the page's trunk. */
u8 BoxItemSutekiEquip::slot_y()
{
    int index = index_get();
    return equip_slot_y(index, page_get()->trunk_get()->position_get());
}

/* The cell's stack from the equipment page. */
ItemStack *BoxItemSutekiEquip::stack_read(ItemStack *stack)
{
    return static_cast<EquipPage *>(page_get())->stack_read(stack, index_get());
}

/* Write the cell's stack back to the equipment page. */
void BoxItemSutekiEquip::stack_write()
{
    static_cast<EquipPage *>(page_get())->stack_write(item_stack(), index_get());
}
