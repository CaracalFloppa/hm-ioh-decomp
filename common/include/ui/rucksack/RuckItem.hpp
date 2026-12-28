/* RuckItem.hpp: the rucksack screen's item cells. */
#ifndef IOH_RUCK_ITEM_HPP
#define IOH_RUCK_ITEM_HPP

#include "common/types.h"

#include "ui/rucksack/ruck_cell.hpp"

struct BoxPageRuck;

/* RuckItem: the rucksack screen's item cells: twelve per rucksack page (BoxPageRuck); a
 * RuckCell. */
struct RuckItem : RuckCell {
    RuckItem();
    virtual ~RuckItem();
    virtual void tap(); /* a whole held stack to the equipment page, one of it to an empty cell */
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual void contents_changed();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual bool accepts(u8 item_class);              /* storable items */
    static RuckItem *array_create(BoxPageRuck *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(RuckItem, 0x48);

#endif
