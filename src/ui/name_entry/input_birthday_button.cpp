/* input_birthday_button.cpp: the button the birthday entry screen's season and day buttons derive
 * from: a MenuWidget that, when pressed, takes the screen's cursor, moves it onto itself and
 * applies its choice.
 *
 * The class is in ui/name_entry/input_birthday_button.hpp. */
#include "ui/name_entry/input_birthday_button.hpp"

#include "common/sound_labels.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/name_entry/InputBirthday.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor; enabled, holding no cursor. */
InputBirthdayButton::InputBirthdayButton()
{
    cursor = 0;
    enabled = 1;
}

InputBirthdayButton::~InputBirthdayButton()
{
}

/* Drop the cursor (the screen gave it to another button). */
void InputBirthdayButton::clear_cursor()
{
    cursor = 0;
}

/* The widget's update, and draw the cursor while the button has it. */
bool InputBirthdayButton::update()
{
    MenuWidget::update();
    if (cursor != 0) {
        WidgetList::instance()->add(cursor);
    }
    return true;
}

/* On a press of an enabled button not holding the cursor, click, take the cursor, move it onto
 * the button in its shape (cursor_sequence) and apply the choice. */
void InputBirthdayButton::press()
{
    if (enabled == 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    if (cursor != 0) {
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    cursor = screen->cursor_take(this);
    cursor->set_position(cursor_x(), cursor_y());
    cursor->sequence_set(cursor_sequence());
    apply();
}

/* The screen. */
InputBirthday *InputBirthdayButton::screen_get()
{
    return screen;
}

/* Set the screen. */
void InputBirthdayButton::screen_set(InputBirthday *screen)
{
    this->screen = screen;
}

/* Enable or disable the button. */
void InputBirthdayButton::set_enabled(int value)
{
    enabled = value;
}
