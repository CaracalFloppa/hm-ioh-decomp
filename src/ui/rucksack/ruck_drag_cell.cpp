/* ruck_drag_cell.cpp: the drag cell of the rucksack console, the item cell that follows the touch
 * while an item is carried; dropped on a side button the item is eaten or thrown away.
 *
 * The class is in ui/rucksack/ruck_drag_cell.hpp. */
#include "ui/rucksack/ruck_drag_cell.hpp"

#include "common/message_ids.hpp"

#include "system/input/TouchManager.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/drag_block.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/ruck.hpp"
#include "ui/rucksack/RuckButton.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the drag of `cell`'s item, held by the console. */
RuckDragCell::RuckDragCell(ItemCell *cell) : DragBlock(cell)
{
    visible_set(1);
    move_from(cell);
    console_get()->detail_show(this);
    touch_row_create(CONSOLE_TOUCH_KEY_FRONT);
}

RuckDragCell::~RuckDragCell()
{
}

/* Follow the touch; over a side button, show it pressed and take the hold circle off the cell. */
void RuckDragCell::press()
{
    DragBlock::update(this);
    RuckButton *button =
        static_cast<RuckButton *>(touch_get()->find_row(CONSOLE_TOUCH_KEY_SIDE_BUTTON));
    if (button == 0)
        return;
    button->drag_over();
    console_get()->drop_held(0, 1);
}

void RuckDragCell::outside()
{
    DragBlock::update(this);
}

/* The touch ended: the console ends the drag. */
void RuckDragCell::not_touching()
{
    if (!touch_released())
        return;
    console_get()->drag_end();
}

/* Onto a side button the item is eaten or thrown away (back to its cell when the button refuses
 * it); elsewhere it is dropped. */
void RuckDragCell::drag_finish()
{
    ConsoleBase *ruck = console_get();
    RuckButton *button =
        static_cast<RuckButton *>(touch_get()->find_row(CONSOLE_TOUCH_KEY_SIDE_BUTTON));

    if (button != 0) {
        button->drag_over();
        bool used = button->drop(this);
        if (!used)
            source_get()->move_from(this);
        ruck->drop_held(1, 1);
        if (used)
            static_cast<Ruck *>(ruck)->contents_changed();
        return;
    }
    if (drop(this))
        static_cast<Ruck *>(ruck)->contents_changed();
}

/* The drop was refused: say that the item cannot go here. */
void RuckDragCell::drag_refused()
{
    console_get()->message_show(MSG_FIELD_CANNOT_PUT_HERE);
}

ItemCellDepth RuckDragCell::depth()
{
    return DRAG_CELL_DEPTH;
}

u8 RuckDragCell::slot_x()
{
    return touch_x_get();
}

u8 RuckDragCell::slot_y()
{
    return touch_y_get();
}

void RuckDragCell::deselect()
{
}
