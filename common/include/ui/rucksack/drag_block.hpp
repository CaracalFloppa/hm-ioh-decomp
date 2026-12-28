/* drag_block.hpp: the drag of a held item cell, the base of the two drag cells. */
#ifndef IOH_DRAG_BLOCK_HPP
#define IOH_DRAG_BLOCK_HPP

#include "common/types.h"

struct ConsoleArrow;
struct ItemCell;

/* The drag of a held item cell: DragBlock, an abstract base. The two drag cells BoxDragCell and
 * RuckDragCell (each in its own header) derive from it as their second base. */
struct DragBlock {
    DragBlock(ItemCell *cell);
    virtual ~DragBlock();
    virtual void drag_refused() = 0; /* the drop went back to the source */

    void update(ItemCell *cell);
    void arrow_update(ItemCell *cell);
    void follow_touch(ItemCell *cell);
    bool drop(ItemCell *cell);
    ItemCell *source_get();
    u8 touch_x_get();
    u8 touch_y_get();

    u8 touch_x; /* the touch; the source's place at first */
    u8 touch_y;
    s8 arrow_timer;      /* frames until the page arrow under the touch turns the page */
    ConsoleArrow *arrow; /* the page arrow held under the touch */
    ItemCell *source;    /* the cell the item was picked up from */
};

IOH_CHECK_OFFSET(DragBlock, touch_x, 0x04);
IOH_CHECK_OFFSET(DragBlock, touch_y, 0x05);
IOH_CHECK_OFFSET(DragBlock, arrow_timer, 0x06);
IOH_CHECK_OFFSET(DragBlock, arrow, 0x08);
IOH_CHECK_OFFSET(DragBlock, source, 0x0C);
IOH_CHECK_SIZE(DragBlock, 0x10);

#endif
