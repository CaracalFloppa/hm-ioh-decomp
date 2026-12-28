/* BoxItemCookEquip.cpp: the cells of the cook console's equipment page, a CookCell.
 *
 * The class is in game/cooking/BoxItemCookEquip.hpp. */
#include "game/cooking/BoxItemCookEquip.hpp"

#include "common/heap.h"

#include "game/cooking/CookUtil.hpp"
#include "game/items/item_containers.hpp"

#include "ui/rucksack/equip_page.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/item_circle.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemCookEquip::BoxItemCookEquip()
{
}

BoxItemCookEquip::~BoxItemCookEquip()
{
}

/* The page's four cells, bound to the equipment page `page`. */
BoxItemCookEquip *BoxItemCookEquip::array_create(EquipPage *page)
{
    u8 i;
    BoxItemCookEquip *cells = new ("BoxItemCookEquip.cpp(42)") BoxItemCookEquip[TOOLBAR_SLOT_COUNT];

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* Where it is: the toolbar, and its index. */
CookIngredient *BoxItemCookEquip::ingredient_get(CookIngredient *out)
{
    out->container = CONTAINER_TOOLBAR;
    out->slot = index_get();
    return out;
}

/* The page's selected slot follows the selection. */
void BoxItemCookEquip::on_select()
{
    if (selected_get()) {
        static_cast<EquipPage *>(page_get())->slot_select(index_get());
    } else {
        static_cast<EquipPage *>(page_get())->slot_select(TOOLBAR_SLOT_NONE);
    }
    circle_refresh();
}

/* Deselect once the stack is empty. */
void BoxItemCookEquip::deselect()
{
    if (selected_get() == 0)
        return;
    if (!item_stack()->is_empty())
        return;
    selected_set(0);
}

Cell *BoxItemCookEquip::circle_create()
{
    u8 x = slot_x();
    return equip_circle_create(x, slot_y());
}

void BoxItemCookEquip::circle_refresh()
{
    circle_get()->equip_circle_play(item_class_get(), hold_state_get(), selected_get());
}

u8 BoxItemCookEquip::slot_x()
{
    return equip_slot_x(index_get());
}

u8 BoxItemCookEquip::slot_y()
{
    return equip_slot_y(index_get(), 0);
}

/* The cell's stack from the equipment page. */
ItemStack *BoxItemCookEquip::stack_read(ItemStack *stack)
{
    return static_cast<EquipPage *>(page_get())->stack_read(stack, index_get());
}

void BoxItemCookEquip::stack_write()
{
}
