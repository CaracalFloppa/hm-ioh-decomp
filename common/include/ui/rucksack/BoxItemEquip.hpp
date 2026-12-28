/* BoxItemEquip.hpp: the storage screen's equipment cells. */
#ifndef IOH_BOXITEMEQUIP_HPP
#define IOH_BOXITEMEQUIP_HPP

#include "common/types.h"

#include "ui/rucksack/storage_cell.hpp"

struct EquipPage;

/* BoxItemEquip: the storage screen's equipment cells: four on the equipment page (EquipPage); a
 * StorageCell. */
struct BoxItemEquip : StorageCell {
    BoxItemEquip();
    virtual ~BoxItemEquip();
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual void deselect();
    virtual void on_select(); /* the page keeps the selected slot */
    virtual u8 slot_x();
    virtual u8 slot_y();                                /* by the trunk's place */
    static BoxItemEquip *array_create(EquipPage *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemEquip, 0x48);

#endif
