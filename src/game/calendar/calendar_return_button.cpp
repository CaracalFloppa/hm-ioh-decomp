/* calendar_return_button.cpp: the calendar screen's return button: a release inside it closes the
 * calendar.
 *
 * The class is in game/calendar/calendar_return_button.hpp. */
#include "game/calendar/calendar_return_button.hpp"

#include "common/sound_labels.hpp"

#include "game/calendar/Calendar.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"

#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

CalendarReturnButton::CalendarReturnButton(Calendar *owner) : owner(owner)
{
    cell = console_return_button_sprite_create(6, 240, 188);
    pressed = 0;
    rect_set(208, 164, 32, 24);
}

CalendarReturnButton::~CalendarReturnButton()
{
    Cell::release(cell, 0);
}

/* Queue the cell; take touches while neither screen is fading. */
bool CalendarReturnButton::update()
{
    WidgetList::instance()->add(cell);
    if (!brightness_fade_active(1) && !brightness_fade_active(0)) {
        MenuWidget::update();
    }
    return true;
}

/* Pressed inside: show the pressed cell. */
void CalendarReturnButton::press()
{
    if (press_gate()) {
        pressed = true;
    }
    if (!pressed) {
        return;
    }
    cell->sequence_set(1);
}

void CalendarReturnButton::outside()
{
    pressed = false;
    cell->sequence_set(0);
}

/* Released after a press: close the calendar. */
void CalendarReturnButton::not_touching()
{
    cell->sequence_set(0);
    if (pressed && release_gate()) {
        sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
        owner->request_close();
    } else {
        pressed = false;
    }
}
