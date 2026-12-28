/* ConsoleArrow.cpp: the page-arrow widgets of the consoles.
 *
 * The class is in ui/rucksack/ConsoleArrow.hpp.
 */
#include "ui/rucksack/ConsoleArrow.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor, not pressed. */
ConsoleArrow::ConsoleArrow()
{
    pressed_frames = 0;
}

/* Releases the cell and deactivates the touch row. */
ConsoleArrow::~ConsoleArrow()
{
    Cell::release(cell, 0);
    touch_row->deactivate();
}

/* Counts pressed_frames down and picks the cell's animation from it and the direction, then queues
 * the cell on the widget list. */
bool ConsoleArrow::update()
{
    u16 sequence;

    if (pressed_frames != 0) {
        pressed_frames--;
        if (direction == CONSOLE_ARROW_NEXT) {
            sequence = CONSOLE_ARROW_SEQ_NEXT_PRESSED;
        } else {
            sequence = CONSOLE_ARROW_SEQ_PREVIOUS_PRESSED;
        }
    } else {
        if (direction == CONSOLE_ARROW_NEXT) {
            sequence = CONSOLE_ARROW_SEQ_NEXT;
        } else {
            sequence = CONSOLE_ARROW_SEQ_PREVIOUS;
        }
    }
    cell->sequence_set(sequence);
    WidgetList::instance()->add(cell);
    return true;
}

/* The trunk's two arrows; each is placed by init. */
ConsoleArrow *ConsoleArrow::array_create(ConsoleTrunk *trunk, const ConsoleArrowPlace *place,
                                         TouchManager *touch)
{
    int i;
    ConsoleArrow *arrows = new ("ConsoleArrow.cpp(94)") ConsoleArrow[CONSOLE_ARROW_COUNT];

    for (i = 0; i < CONSOLE_ARROW_COUNT; i++)
        arrows[i].init(trunk, i, place, touch);
    return arrows;
}

/* Places one arrow: its cell (the page-skip sprite, at the direction's x and
 * the place's y, plus 8) and its 16x16 touch row. */
void ConsoleArrow::init(ConsoleTrunk *trunk, int direction, const ConsoleArrowPlace *place,
                        TouchManager *touch)
{
    int x;
    u16 sequence;

    this->trunk = trunk;
    this->direction = direction;
    z = place->z;
    key = place->key;
    y = place->y;
    x = arrow_x(this->direction);
    cell = cell_create_files("rom/pics/console/bin/page_skip.NCBR",
                             "rom/pics/console/bin/page_skip.NCLR",
                             "rom/pics/console/bin/page_skip.NCER",
                             "rom/pics/console/bin/page_skip.NANR", (short)(x + 8), (short)(y + 8));
    if (this->direction == CONSOLE_ARROW_NEXT)
        sequence = CONSOLE_ARROW_SEQ_NEXT;
    else
        sequence = CONSOLE_ARROW_SEQ_PREVIOUS;
    cell->sequence_set(sequence);
    cell->set_depth(z);
    this->touch_row = touch->row_add(this, (short)x, y, 16, 16, key);
}

/* On a touch, and again while the touch repeats: play the page sound, look pressed and turn the
 * trunk in this arrow's direction. */
void ConsoleArrow::press()
{
    if (!press_gate() && !repeat_gate()) {
        return;
    }
    sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
    pressed_frames = PAGE_SKIP_PRESSED_FRAMES;
    trunk->turn(direction);
}

/* A held drag rests on the arrow (DragBlock::arrow_update, again and again):
 * look pressed, play the page sound and turn the trunk in this arrow's direction. */
void ConsoleArrow::hold_turn()
{
    pressed_frames = PAGE_SKIP_PRESSED_FRAMES;
    sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
    trunk->turn(direction);
}

/* The arrow's x on the screen: 237 for the next page, 3 for the previous one. */
int ConsoleArrow::arrow_x(int direction)
{
    int x;

    x = 0;
    switch (direction) {
    case CONSOLE_ARROW_NEXT:
        x = 237;
        break;
    case CONSOLE_ARROW_PREVIOUS:
        x = 3;
        break;
    }
    return x;
}
