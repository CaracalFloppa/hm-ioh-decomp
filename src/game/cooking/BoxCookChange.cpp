/* BoxCookChange.cpp: the two change buttons of the cook console (switch the trunk between the
 * rucksack and the storage pages).
 *
 * The class is in game/cooking/BoxCookChange.hpp. */
#include "game/cooking/BoxCookChange.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/cooking/BoxCook.hpp"

#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The x of button `index`. */
u8 BoxCookChange::button_x(int index)
{
    return index * COOK_CHANGE_BUTTON_SPACING + COOK_CHANGE_BUTTON_FIRST_X;
}

BoxCookChange::BoxCookChange()
{
    disabled = 0;
}

BoxCookChange::~BoxCookChange()
{
}

/* On a press, play SEQ_PAGE_CHANGE and show the button's pages. */
void BoxCookChange::press()
{
    if (disabled != 0)
        return;
    if (!press_gate())
        return;
    sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
    console->source_select(index);
}

/* The two buttons. */
BoxCookChange *BoxCookChange::array_create(BoxCook *console)
{
    int i;
    BoxCookChange *pair = new ("BoxCookChange.cpp(78)") BoxCookChange[COOK_SOURCE_COUNT];

    for (i = 0; i < COOK_SOURCE_COUNT; i++) {
        pair[i].init(console, i);
    }
    return pair;
}

/* Bind the button to `console` as button `index` and add its touch row (20 x 20 at
 * button_x(index), 0). */
void BoxCookChange::init(BoxCook *console, int index)
{
    this->console = console;
    this->index = index;
    this->console->touch_get()->row_add(this, button_x(this->index), 0, 20, 20,
                                        CONSOLE_TOUCH_KEY_FRONT);
}

void BoxCookChange::disabled_set(int disabled)
{
    this->disabled = disabled;
}
