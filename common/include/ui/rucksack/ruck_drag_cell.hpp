/* ruck_drag_cell.hpp: the drag cell of the rucksack console. */
#ifndef IOH_RUCK_DRAG_CELL_HPP
#define IOH_RUCK_DRAG_CELL_HPP

#include "common/types.h"

#include "ui/rucksack/drag_block.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/ruck_cell.hpp"

/* The drag cell of the rucksack console: RuckDragCell, a RuckCell and a DragBlock. It adds a
 * virtual drag_refused(). Ruck::make_drag builds it; dropped on a side button (RuckButton) the item
 * is eaten or thrown away. */
struct RuckDragCell : RuckCell, DragBlock {
    RuckDragCell(ItemCell *cell);
    virtual ~RuckDragCell();
    virtual void press();        /* follow the touch; show a side button pressed */
    virtual void outside();      /* follow the touch */
    virtual void not_touching(); /* released: end the drag */
    virtual void drag_finish();  /* onto a side button, or drop the item here */
    virtual ItemCellDepth depth();
    virtual void deselect(); /* none */
    virtual u8 slot_x();     /* the touch */
    virtual u8 slot_y();
    virtual void drag_refused(); /* say that the item cannot go here */
};
IOH_CHECK_SIZE(RuckDragCell, 0x58);

#endif
