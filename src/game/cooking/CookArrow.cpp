/* CookArrow.cpp: the count arrows of the cooking screen's make-count window: shown pressed when
 * pressed and stepping the window's count.
 *
 * The class is in game/cooking/CookArrow.hpp.
 */
#include "game/cooking/CookArrow.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/cooking/CookWindow.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"

#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

CookArrow::CookArrow()
{
    pressed_frames = 0;
}

CookArrow::~CookArrow()
{
    Cell::release(cell, 0);
}

/* Show the arrow, in its pressed look while pressed_frames lasts (sequences 0/1 up, 2/3 down). */
bool CookArrow::update()
{
    u16 color;

    if (pressed_frames != 0) {
        pressed_frames--;
        if ((index & 1) == 0)
            color = PAGE_SKIP_UP_PRESSED;
        else
            color = PAGE_SKIP_DOWN_PRESSED;
        cell->sequence_set(color);
    } else {
        if ((index & 1) == 0)
            color = PAGE_SKIP_UP;
        else
            color = PAGE_SKIP_DOWN;
        cell->sequence_set(color);
    }
    WidgetList::instance()->add(cell);
    return true;
}

/* A press, or the touch repeating on the arrow, shows it pressed (three frames, SEQ_CURSOR_MOVE)
 * and steps the window's count. */
void CookArrow::press()
{
    if (!press_gate()) {
        if (!repeat_gate()) {
            return;
        }
    }
    pressed_frames = PAGE_SKIP_PRESSED_FRAMES;
    sound_play(SEQ_CURSOR_MOVE, SOUND_VOICE_SE);
    window->count_step(index);
}

/* `count` arrows of `window`. */
CookArrow *CookArrow::array_create(CookWindow *window, unsigned int count)
{
    unsigned char i;
    CookArrow *arrows = new ("CookArrow.cpp(103)") CookArrow[count];

    for (i = 0; i < count; i++) {
        arrows[i].init(window, i);
    }
    return arrows;
}

/* Place arrow `index` and add its 16 x 16 touch row. */
void CookArrow::init(CookWindow *window, u32 index)
{
    s16 x;
    s16 y;
    int arrow;
    u16 color;

    this->window = window;
    this->index = index;
    arrow = index & 0xff;
    switch (arrow) {
    case COOK_ARROW_UP:
        x = 202;
        y = 81;
        break;
    case COOK_ARROW_DOWN:
        x = 202;
        y = 111;
        break;
    case COOK_ARROW_UP_10:
        x = 184;
        y = 81;
        break;
    case COOK_ARROW_DOWN_10:
        x = 184;
        y = 111;
        break;
    }
    if ((arrow & 1) == 0)
        color = PAGE_SKIP_UP;
    else
        color = PAGE_SKIP_DOWN;
    cell = console_page_skip_sprite_create(36, (s16)(x + 8), (s16)(y + 8), color);
    this->window->touch_get()->row_add(this, x, y, 16, 16, 1);
}
