/* BoxItemCookFridge.cpp: the cells of the cook console's refrigerator pages, a CookCell.
 *
 * The class is in game/cooking/BoxItemCookFridge.hpp. */
#include "game/cooking/BoxItemCookFridge.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/heap.h"

#include "game/cooking/CookUtil.hpp"
#include "game/items/item_containers.hpp"

#include "system/sprite/cell.hpp"

#include "ui/rucksack/BoxPage.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemCookFridge::BoxItemCookFridge()
{
}

BoxItemCookFridge::~BoxItemCookFridge()
{
}

/* The page's twelve cells, bound to the storage page `page`. */
BoxItemCookFridge *BoxItemCookFridge::array_create(BoxPage *page)
{
    u8 i;
    BoxItemCookFridge *cells =
        new ("BoxItemCookFridge.cpp(60)") BoxItemCookFridge[ITEM_SLOTS_PER_PAGE];

    for (i = 0; i < ITEM_SLOTS_PER_PAGE; i++) {
        cells[i].bind_page(page, i);
    }
    return cells;
}

/* Where it is: the refrigerator, its page and index. */
CookIngredient *BoxItemCookFridge::ingredient_get(CookIngredient *out)
{
    out->container = CONTAINER_REFRIGERATOR;
    out->page = page_get()->index_get();
    out->slot = index_get();
    return out;
}

/* Does nothing: the cells have no circle (circle_create), so it returns at the test. */
void BoxItemCookFridge::circle_refresh()
{
    Cell *circle = circle_get();
    if (circle == 0)
        return;
    NNS_G2dInitCellAnimation(circle->cell_animation,
                             NNS_G2dGetAnimSequenceByIdx(circle->anim_bank, 2), circle->cell_bank);
}

/* No circle. */
Cell *BoxItemCookFridge::circle_create()
{
    return 0;
}

/* The cell's stack from the storage page. */
ItemStack *BoxItemCookFridge::stack_read(ItemStack *stack)
{
    static_cast<BoxPage *>(page_get())->stack_read(stack, index_get());
    return stack;
}

void BoxItemCookFridge::stack_write()
{
}

/* Two rows of six. */
u8 BoxItemCookFridge::slot_x()
{
    int index = index_get();
    return ((index % FRIDGE_SLOTS_PER_ROW) * 40 + 28) & 0xff;
}

u8 BoxItemCookFridge::slot_y()
{
    if (index_get() < FRIDGE_SLOTS_PER_ROW)
        return 36;
    return 76;
}
