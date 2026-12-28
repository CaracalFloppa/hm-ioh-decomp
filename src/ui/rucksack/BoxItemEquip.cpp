/* BoxItemEquip.cpp: the storage screen's equipment cells, a StorageCell.
 *
 * The class is in ui/rucksack/BoxItemEquip.hpp.
 */
#include "ui/rucksack/BoxItemEquip.hpp"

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

BoxItemEquip::BoxItemEquip()
{
}

BoxItemEquip::~BoxItemEquip()
{
}

/* The page's four cells, bound to the equipment page `page`. */
BoxItemEquip *BoxItemEquip::array_create(EquipPage *page)
{
    u8 i;
    BoxItemEquip *cells = new ("BoxItemEquip.cpp(41)") BoxItemEquip[TOOLBAR_SLOT_COUNT];
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* The page keeps the selected slot, and the circle shows it. */
void BoxItemEquip::on_select()
{
    if (selected_get()) {
        static_cast<EquipPage *>(page_get())->slot_select(index_get());
    } else {
        static_cast<EquipPage *>(page_get())->slot_select(EQUIP_SLOT_NONE);
    }
    circle_refresh();
}

/* Deselect once the stack is empty (each frame from ItemCell::update, which runs only while the
 * equipment page is shown). */
void BoxItemEquip::deselect()
{
    if (selected_get() == 0) {
        return;
    }
    if (!item_stack()->is_empty()) {
        return;
    }
    selected_set(0);
}

Cell *BoxItemEquip::circle_create()
{
    u8 x = slot_x();
    u8 y = slot_y();
    return equip_circle_create(x, y);
}

void BoxItemEquip::circle_refresh()
{
    circle_get()->equip_circle_play(item_class_get(), hold_state_get(), selected_get());
}

u8 BoxItemEquip::slot_x()
{
    return equip_slot_x(index_get());
}

/* By the place of the page's trunk. */
u8 BoxItemEquip::slot_y()
{
    int index = index_get();
    return equip_slot_y(index, page_get()->trunk_get()->position_get());
}

/* The cell's stack from the equipment page. */
ItemStack *BoxItemEquip::stack_read(ItemStack *stack)
{
    EquipPage *page = static_cast<EquipPage *>(page_get());
    u8 index = index_get();
    return page->stack_read(stack, index);
}

/* Write the cell's stack back to the equipment page. */
void BoxItemEquip::stack_write()
{
    EquipPage *page = static_cast<EquipPage *>(page_get());
    ItemStack *stack = item_stack();
    u8 index = index_get();
    page->stack_write(stack, index);
}
