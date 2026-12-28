/* diary_return_button.cpp: DiaryReturnButton, the save/load screen's return button.
 */
#include "ui/diary/diary_return_button.hpp"

#include "common/sound_labels.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/diary/Diary.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The consoles' return-button cell and its touch row. */
DiaryReturnButton::DiaryReturnButton(DiaryScreen *owner)
{
    this->owner = owner;
    tapped = 0;
    pressed = 0;
    cell = console_return_button_sprite_create(5, 256, 192);
    touch_row = this->owner->touch_get()->row_add(this, 224, 168, 32, 24, 1);
}

DiaryReturnButton::~DiaryReturnButton()
{
    Cell::release(cell, 0);
    touch_row->deactivate();
}

/* Pressed: the pressed look. */
void DiaryReturnButton::press()
{
    if (!press_gate())
        return;
    pressed = true;
    cell->sequence_set(1);
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
}

/* Moved outside while pressed: back to idle. */
void DiaryReturnButton::outside()
{
    if (!pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
}

/* Released inside: tapped. */
void DiaryReturnButton::not_touching()
{
    if (!pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    tapped = 1;
}

/* Queue the cell. */
bool DiaryReturnButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

bool DiaryReturnButton::tapped_get()
{
    return tapped;
}
