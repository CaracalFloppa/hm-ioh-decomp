/* BoxItemSutekiRuck.hpp: the Wonderful console's rucksack cells. */
#ifndef IOH_BOX_ITEM_SUTEKI_RUCK_HPP
#define IOH_BOX_ITEM_SUTEKI_RUCK_HPP

#include "common/types.h"

#include "ui/rucksack/suteki_cell.hpp"

struct BoxPageRuck;

/* BoxItemSutekiRuck: the Wonderful console's rucksack cells: twelve per rucksack page
 * (BoxPageRuck); a SutekiCell. */
struct BoxItemSutekiRuck : SutekiCell {
    BoxItemSutekiRuck();
    virtual ~BoxItemSutekiRuck();
    virtual void stack_write();
    virtual void circle_refresh();
    virtual Cell *circle_create();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u8 slot_x();
    virtual u8 slot_y();
    static BoxItemSutekiRuck *array_create(BoxPageRuck *page); /* the cells, bound to `page` */
};

IOH_CHECK_SIZE(BoxItemSutekiRuck, 0x4C);

#endif
