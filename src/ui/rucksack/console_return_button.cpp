/* console_return_button.cpp: the return button a console owns (ConsoleBase::return_button_create):
 * a MenuWidget that shows a touch and, released inside, runs the console's back().
 *
 * The class is in ui/rucksack/console_return_button.hpp.
 */
#include "ui/rucksack/console_return_button.hpp"

#include "common/sound_labels.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsoleBase.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: copy the descriptor, make the sprite and place the touch row. */
ConsoleReturnButton::ConsoleReturnButton(ConsoleBase *owner, const ConsoleReturnButtonDesc *desc)
{
    this->console = owner;
    z = desc->z;
    key = desc->key;
    x = desc->x;
    y = desc->y;
    pressed = 0;
    sprite = console_return_button_sprite_create(z, x + 32, y + 24);
    touch_register();
}

ConsoleReturnButton::~ConsoleReturnButton()
{
    Cell::release(sprite, 0);
}

/* Draw the sprite. */
bool ConsoleReturnButton::update()
{
    WidgetList::instance()->add(sprite);
    return true;
}

/* On a press, a click and the pressed look. */
void ConsoleReturnButton::press()
{
    if (!press_gate()) {
        return;
    }
    pressed = true;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    sprite->sequence_set(1);
}

/* The touch left the button: its normal look again. */
void ConsoleReturnButton::outside()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    sprite->sequence_set(0);
}

/* Released on it: the confirm sound, the normal look again and leave (the console's
 * back()). */
void ConsoleReturnButton::not_touching()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    sprite->sequence_set(0);
    console->back();
}

/* Add the button's touch row to its console's touch manager. */
void ConsoleReturnButton::touch_register()
{
    console->touch_get()->row_add(this, x, y, 32, 24, key);
}
