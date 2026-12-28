/* BoxItemSutekiEquip.hpp: the Wonderful console's equipment cells. */
#ifndef IOH_BOX_ITEM_SUTEKI_EQUIP_HPP
#define IOH_BOX_ITEM_SUTEKI_EQUIP_HPP

#include "common/types.h"

#include "ui/rucksack/suteki_cell.hpp"

struct EquipPage;

/* BoxItemSutekiEquip: the Wonderful console's equipment cells: four on the equipment page
 * (EquipPage); a SutekiCell. */
struct BoxItemSutekiEquip : SutekiCell {
    BoxItemSutekiEquip();
    virtual ~BoxItemSutekiEquip();
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual void deselect();
    virtual void on_select();
    virtual u8 slot_x();
    virtual u8 slot_y();
    static BoxItemSutekiEquip *array_create(EquipPage *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemSutekiEquip, 0x4C);

#endif
