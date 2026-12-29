/* box_drag_cell.hpp: the drag cell of the box consoles. */
#ifndef IOH_BOX_DRAG_CELL_HPP
#define IOH_BOX_DRAG_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/drag_block.hpp"
#include "ui/rucksack/item_cell.hpp"

/* The drag cell of the box consoles: BoxDragCell, an ItemCell and a DragBlock. It adds a virtual
 * drag_refused(). BoxBase::make_drag builds it over the cell picked up; the console deletes it when
 * the drag ends. */
struct BoxDragCell : ItemCell, DragBlock {
    BoxDragCell(ItemCell *cell);
    virtual ~BoxDragCell();
    virtual void press();        /* follow the touch */
    virtual void outside();      /* the same */
    virtual void not_touching(); /* released: end the drag */
    virtual void drag_finish();  /* drop the item here */
    virtual ItemCellDepth depth();
    virtual void deselect(); /* none */
    virtual u8 slot_x();     /* the touch */
    virtual u8 slot_y();
    virtual void drag_refused(); /* say that the item cannot go here */
};
IOH_CHECK_SIZE(BoxDragCell, 0x58);

#endif
