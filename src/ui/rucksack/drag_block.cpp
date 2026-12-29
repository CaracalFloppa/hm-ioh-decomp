/* drag_block.cpp: the drag of a held item cell, the base of the drag cells' blocks.
 *
 * The class is in ui/rucksack/drag_block.hpp.
 */
#include "ui/rucksack/drag_block.hpp"

#include "common/sound_labels.hpp"

#include "game/items/item_containers.hpp"

#include "system/input/input.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleArrow.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// CONSTANTS
// --------------------

/* How long a drag rests on a page arrow before the page turns. */
#define DRAG_TURN_FRAMES 15

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the drag of `cell`, picked up whole. */
DragBlock::DragBlock(ItemCell *cell)
{
    source = cell;
    arrow_timer = DRAG_TURN_FRAMES;
    arrow = 0;
    touch_x = source->slot_x();
    touch_y = source->slot_y();
    source->console_get()->hold_all(source, 1, 1);
    sound_play(SEQ_RAISE, SOUND_VOICE_SE);
}

DragBlock::~DragBlock()
{
}

/* Each frame of the drag: follow the touch, turn the page under a held arrow, and
 * show the circle on the cell under the touch (else on the source). */
void DragBlock::update(ItemCell *cell)
{
    ConsoleBase *console;
    MenuWidget *target;

    follow_touch(cell);
    arrow_update(cell);
    console = cell->console_get();
    target = console->touch_get()->find_row(CONSOLE_TOUCH_KEY_CELL);
    if (target != 0) {
        console->hold_all(static_cast<ItemCell *>(target), 0, 0);
    } else {
        console->hold_all(source, 0, 0);
    }
}

/* Held on a page arrow for DRAG_TURN_FRAMES, turn the page (and again after each). */
void DragBlock::arrow_update(ItemCell *cell)
{
    MenuWidget *row = cell->touch_get()->find_row(CONSOLE_TOUCH_KEY_ARROW);

    if (row == 0) {
        arrow_timer = DRAG_TURN_FRAMES;
        arrow = 0;
        return;
    }
    if (arrow != 0 && arrow != row) {
        arrow_timer = DRAG_TURN_FRAMES;
        arrow = 0;
        return;
    }
    if (arrow_timer == DRAG_TURN_FRAMES) {
        arrow_timer--;
        arrow = static_cast<ConsoleArrow *>(row);
        return;
    }
    arrow_timer--;
    if (arrow_timer != 0) {
        return;
    }
    arrow_timer = DRAG_TURN_FRAMES;
    arrow->hold_turn();
}

/* The dragged cell, its icon and its digits at the touch. */
void DragBlock::follow_touch(ItemCell *cell)
{
    int size;

    touch_x = g_touch_x;
    touch_y = g_touch_y;
    size = item_cell_size;
    cell->set_x(touch_x - (size >> 1));
    cell->set_y(touch_y - (size >> 1));
    if (cell->item_class_get() == ITEM_CLASS_NONE) {
        return;
    }
    cell->icon_get()->set_position(touch_x, touch_y);
    cell->count_digits_layout();
}

/* `cell` released: onto an empty cell that accepts the item (moved), onto a full one when each
 * accepts the other's item (swapped), else back to the source, with drag_refused() when a cell
 * refused it; 1 when the item went elsewhere. */
bool DragBlock::drop(ItemCell *cell)
{
    ConsoleBase *console = cell->console_get();
    ItemCell *target =
        static_cast<ItemCell *>(console->touch_get()->find_row(CONSOLE_TOUCH_KEY_CELL));
    ItemClass held_class;
    ItemClass target_class;

    if (target == 0) {
        console->drop_held(0, 1);
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        source->move_from(cell);
        return false;
    }
    held_class = cell->item_class_get();
    target_class = target->item_class_get();
    if (target_class == ITEM_CLASS_NONE) {
        if (target == source) {
            console->drop_held(0, 0);
            source->move_from(cell);
            console->hold_all(source, 1, 0);
            return false;
        }
        if (target->accepts(held_class)) {
            console->drop_held(0, 1);
            target->move_from(cell);
            return true;
        }
    } else {
        if (target->accepts(held_class) && source->accepts(target_class)) {
            console->drop_held(0, 1);
            target->swap_with(cell);
            source->swap_with(cell);
            return true;
        }
    }
    console->drop_held(0, 1);
    source->move_from(cell);
    console->hold_all(source, 1, 1);
    drag_refused();
    return false;
}

ItemCell *DragBlock::source_get()
{
    return source;
}

u8 DragBlock::touch_x_get()
{
    return touch_x;
}

u8 DragBlock::touch_y_get()
{
    return touch_y;
}
