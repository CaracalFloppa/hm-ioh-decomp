/* shisan_return_button.cpp: the return button of the assets book's pages: shown pressed while
 * touched, and a release on it sends the page back.
 *
 * The class is in ui/assets_book/shisan_return_button.hpp.
 */
#include "ui/assets_book/shisan_return_button.hpp"

#include "common/sound_labels.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The consoles' return button picture at depth `z`, and its touch row. */
ShisanReturnButton::ShisanReturnButton(ShisanBasePart *page, int z) : page(page)
{
    pressed = 0;
    cell = console_return_button_sprite_create(z, 256, 192);
    this->page->touch_get()->row_add(this, 224, 168, 32, 24, SHISAN_TOUCH_KEY_BUTTON);
}

ShisanReturnButton::~ShisanReturnButton()
{
    Cell::release(cell, 0);
}

/* Queue the cell. */
bool ShisanReturnButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* Pressed inside: the pressed look and a click. */
void ShisanReturnButton::press()
{
    if (!press_gate())
        return;
    pressed = true;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    cell->sequence_set(1);
}

/* The touch left the button: its normal look again. */
void ShisanReturnButton::outside()
{
    if (!pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
}

/* Released on it: the confirm sound, the page goes back, the normal look again. */
void ShisanReturnButton::not_touching()
{
    if (!pressed)
        return;
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    page->back();
    cell->sequence_set(0);
    pressed = false;
}
