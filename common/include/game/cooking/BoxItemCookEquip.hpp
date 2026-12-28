/* BoxItemCookEquip.hpp: the equipment page's four cells (EquipPage). */
#ifndef IOH_BOX_ITEM_COOK_EQUIP_HPP
#define IOH_BOX_ITEM_COOK_EQUIP_HPP

#include "common/types.h"

#include "game/cooking/cook_cell.hpp"

struct EquipPage;

/* BoxItemCookEquip: the equipment page's four cells (EquipPage); a CookCell. */
struct BoxItemCookEquip : CookCell {
    BoxItemCookEquip();
    virtual ~BoxItemCookEquip();
    virtual void stack_write(); /* none */
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual void deselect();
    virtual void on_select(); /* the page's selected slot follows */
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual CookIngredient *ingredient_get(CookIngredient *out); /* the toolbar, index */
    static BoxItemCookEquip *array_create(EquipPage *page);      /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemCookEquip, 0x50);

#endif
