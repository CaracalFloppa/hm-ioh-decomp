/* BoxItemCookRuck.hpp: the rucksack pages' cells. */
#ifndef IOH_BOX_ITEM_COOK_RUCK_HPP
#define IOH_BOX_ITEM_COOK_RUCK_HPP

#include "common/types.h"

#include "game/cooking/cook_cell.hpp"

struct BoxPageRuck;

/* BoxItemCookRuck: the rucksack pages' cells: twelve per rucksack page (BoxPageRuck); a
 * CookCell. */
struct BoxItemCookRuck : CookCell {
    BoxItemCookRuck();
    virtual ~BoxItemCookRuck();
    virtual void stack_write(); /* none */
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual CookIngredient *ingredient_get(CookIngredient *out); /* the rucksack, page, index */
    static BoxItemCookRuck *array_create(BoxPageRuck *page);     /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemCookRuck, 0x50);

#endif
