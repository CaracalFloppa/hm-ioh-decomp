/* BoxItem.hpp: the storage box's cells. */
#ifndef IOH_BOXITEM_HPP
#define IOH_BOXITEM_HPP

#include "common/types.h"

#include "ui/rucksack/storage_cell.hpp"

struct BoxPage;

/* BoxItem: the storage box's cells: twelve per box page (BoxPage), two rows of six; a StorageCell.
 * The box page decides what a cell accepts. */
struct BoxItem : StorageCell {
    BoxItem();
    virtual ~BoxItem();
    virtual void tap(); /* one item to the rucksack, or drop */
    virtual void stack_write();
    virtual void circle_refresh(); /* the circle's animation for the console kind */
    virtual Cell *circle_create(); /* tbox_circle */
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual ItemCellDepth depth();
    virtual u8 slot_x();
    virtual u8 slot_y();
    virtual bool accepts(u8 item_class);         /* the page's trunk */
    virtual void held_move_across();             /* move to the rucksack */
    static BoxItem *array_create(BoxPage *page); /* the cells, bound to `page` */
    static unsigned short circle_anim_index(int kind, int all_held);
};

IOH_CHECK_SIZE(BoxItem, 0x48);

#endif
