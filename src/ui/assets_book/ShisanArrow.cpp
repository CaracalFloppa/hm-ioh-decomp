/* ShisanArrow.cpp: the assets book's list scroll arrows, the pair of touch widgets above and below
 * a list that scroll it one row a press.
 *
 * The class is in ui/assets_book/ShisanArrow.hpp.
 */
#include "ui/assets_book/ShisanArrow.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/input/touch_manager_row.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/assets_book/shisan_list_base.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanArrow::ShisanArrow()
{
    active = 0;
    pressed_frames = 0;
}

ShisanArrow::~ShisanArrow()
{
    Cell::release(cell, 0);
    touch_row->deactivate();
}

/* On a touch, and again while the touch repeats: look pressed, click and scroll the owner one row
 * in this arrow's direction. */
void ShisanArrow::press()
{
    u16 sequence;

    if (active == 0)
        return;
    if (!press_gate() && !repeat_gate())
        return;
    pressed_frames = PAGE_SKIP_PRESSED_FRAMES;
    if (direction != SHISAN_ARROW_UP)
        sequence = PAGE_SKIP_DOWN;
    else
        sequence = PAGE_SKIP_UP;
    cell->sequence_set(sequence);
    sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
    owner->scroll(direction);
}

/* Color the arrow (pressed while pressed_frames runs) and queue it for drawing. */
bool ShisanArrow::update()
{
    u16 sequence;

    if (active == 0)
        return true;
    if (pressed_frames != 0) {
        pressed_frames--;
        if (direction != SHISAN_ARROW_UP)
            sequence = PAGE_SKIP_DOWN_PRESSED;
        else
            sequence = PAGE_SKIP_UP_PRESSED;
        cell->sequence_set(sequence);
    } else {
        if (direction != SHISAN_ARROW_UP)
            sequence = PAGE_SKIP_DOWN;
        else
            sequence = PAGE_SKIP_UP;
        cell->sequence_set(sequence);
    }
    WidgetList::instance()->add(cell);
    return true;
}

/* The two arrows of `owner`. */
ShisanArrow *ShisanArrow::array_create(ShisanListBase *owner, int z, u16 touch_key, u8 x, u8 y,
                                       u8 step)
{
    unsigned char i;
    ShisanArrow *pair = new ("ShisanArrow.cpp(111)") ShisanArrow[SHISAN_ARROW_COUNT];

    for (i = 0; i < SHISAN_ARROW_COUNT; i++)
        pair[i].init(owner, i, z, touch_key, x, y, step);
    return pair;
}

/* The arrow's sprite and touch row: up at (x, y), down `step` lower. */
void ShisanArrow::init(ShisanListBase *owner, int direction, int z, u16 touch_key, u8 x, u8 y,
                       u8 step)
{
    u8 top;
    u16 sequence;

    this->owner = owner;
    this->direction = direction;
    if (this->direction == SHISAN_ARROW_UP)
        top = y;
    else
        top = y + step;
    if (this->direction != SHISAN_ARROW_UP)
        sequence = PAGE_SKIP_DOWN;
    else
        sequence = PAGE_SKIP_UP;
    cell = console_page_skip_sprite_create(z, x + 8, top + 8, sequence);
    touch_row = this->owner->touch_get()->row_add(this, x, top, 16, 16, touch_key);
}

/* Let the arrow take touches or not; a fresh activation ends the pressed look. */
void ShisanArrow::active_set(int active)
{
    if (this->active == 0 && active != 0)
        pressed_frames = 0;
    this->active = active;
}
