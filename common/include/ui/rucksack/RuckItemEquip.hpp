/* RuckItemEquip.hpp: the rucksack screen's equipment cells. */
#ifndef IOH_RUCKITEMEQUIP_HPP
#define IOH_RUCKITEMEQUIP_HPP

#include "common/types.h"

#include "ui/rucksack/ruck_cell.hpp"

struct EquipPage;

/* RuckItemEquip: the rucksack screen's equipment cells: four on the equipment page (EquipPage); a
 * RuckCell. A tap moves one of a held stack into the rucksack, the A button moves all that is
 * held. */
struct RuckItemEquip : RuckCell {
    RuckItemEquip();
    virtual ~RuckItemEquip();
    virtual void tap(); /* one item to the rucksack, or drop */
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual void contents_changed();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual void deselect();
    virtual void on_select(); /* the page keeps the selected slot */
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual void held_move_across();                     /* move the item into the rucksack */
    static RuckItemEquip *array_create(EquipPage *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(RuckItemEquip, 0x48);

#endif
