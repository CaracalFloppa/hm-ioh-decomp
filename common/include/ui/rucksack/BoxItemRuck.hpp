/* BoxItemRuck.hpp: the storage screen's rucksack cells. */
#ifndef IOH_BOXITEMRUCK_HPP
#define IOH_BOXITEMRUCK_HPP

#include "common/types.h"

#include "ui/rucksack/storage_cell.hpp"

struct BoxPageRuck;

/* BoxItemRuck: the storage screen's rucksack cells: twelve per rucksack page (BoxPageRuck); a
 * StorageCell. */
struct BoxItemRuck : StorageCell {
    BoxItemRuck();
    virtual ~BoxItemRuck();
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual bool accepts(u8 item_class);                 /* storable items */
    static BoxItemRuck *array_create(BoxPageRuck *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemRuck, 0x48);

#endif
