/* box_drag_cell.cpp: the drag cell of the box consoles, the item cell that follows the touch while
 * an item is carried.
 *
 * The class is in ui/rucksack/box_drag_cell.hpp.
 */
#include "ui/rucksack/box_drag_cell.hpp"

#include "common/message_ids.hpp"

#include "ui/rucksack/box_trunk_storage.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/drag_block.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the drag of `cell`'s item, held by the console. */
BoxDragCell::BoxDragCell(ItemCell *cell) : DragBlock(cell)
{
    visible_set(1);
    move_from(cell);
    console_get()->detail_show(this);
    touch_row_create(CONSOLE_TOUCH_KEY_FRONT);
}

BoxDragCell::~BoxDragCell()
{
}

void BoxDragCell::press()
{
    DragBlock::update(this);
}

void BoxDragCell::outside()
{
    DragBlock::update(this);
}

/* The touch ended: the console ends the drag. */
void BoxDragCell::not_touching()
{
    if (!touch_released())
        return;
    console_get()->drag_end();
}

void BoxDragCell::drag_finish()
{
    drop(this);
}

/* The drop was refused: report that the item cannot go here. */
void BoxDragCell::drag_refused()
{
    static_cast<BoxTrunkStorage *>(console_get()->partner_trunk_get())
        ->box_message_show(MSG_FIELD_CANNOT_PUT_HERE);
}

ItemCellDepth BoxDragCell::depth()
{
    return DRAG_CELL_DEPTH;
}

u8 BoxDragCell::slot_x()
{
    return touch_x_get();
}

u8 BoxDragCell::slot_y()
{
    return touch_y_get();
}

void BoxDragCell::deselect()
{
}
