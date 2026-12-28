/* BoxItemCookFridge.hpp: the refrigerator pages' cells. */
#ifndef IOH_BOX_ITEM_COOK_FRIDGE_HPP
#define IOH_BOX_ITEM_COOK_FRIDGE_HPP

#include "common/types.h"

#include "game/cooking/cook_cell.hpp"

struct BoxPage;

#define FRIDGE_SLOTS_PER_ROW 6 /* a storage page's two rows of cells */

/* BoxItemCookFridge: the refrigerator pages' cells: twelve per storage page (BoxPage), two rows
 * of six; a CookCell. */
struct BoxItemCookFridge : CookCell {
    BoxItemCookFridge();
    virtual ~BoxItemCookFridge();
    virtual void stack_write(); /* none */
    virtual void circle_refresh();
    virtual Cell *circle_create(); /* none */
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual CookIngredient *ingredient_get(CookIngredient *out); /* the refrigerator, page, index */
    static BoxItemCookFridge *array_create(BoxPage *page);       /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemCookFridge, 0x50);

#endif
