/* cook_cell.hpp: the cook console's page cell. */
#ifndef IOH_COOK_CELL_HPP
#define IOH_COOK_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

struct BoxItemCook;
struct CellSprite;
struct CookIngredient;

/* CookCell: a cell of the cook console's pages (rucksack BoxItemCookRuck, equipment
 * BoxItemCookEquip, refrigerator BoxItemCookFridge), an ItemCell. A tap puts it in a slot of the
 * recipe pane (BoxItemCook) with a check sprite over it, or takes it out. */
struct CookCell : ItemCell {
    CookCell();
    virtual ~CookCell();
    virtual void render();       /* the check sprite, then ItemCell's */
    virtual void press();        /* tapped: into a slot or out of it */
    virtual void outside();      /* none */
    virtual void not_touching(); /* none */
    virtual u8 slot_x() = 0;
    virtual u8 slot_y() = 0;
    virtual CookIngredient *ingredient_get(CookIngredient *out) = 0; /* where it is */
    void detach();                                                   /* out of its slot */
    void attach(BoxItemCook *slot);                                  /* into `slot`, checked */

    BoxItemCook *slot;        /* the recipe pane's slot it is in */
    CellSprite *check_sprite; /* the check sprite while in a slot */
};

IOH_CHECK_OFFSET(CookCell, slot, 0x48);
IOH_CHECK_OFFSET(CookCell, check_sprite, 0x4C);
IOH_CHECK_SIZE(CookCell, 0x50);

#endif
