/* InputScreenKeyMode.cpp: the name-entry keyboard's two key-mode buttons. Each button is an
 * InputScreenKeyMode (ui/name_entry/InputScreenKeyMode.hpp), a MenuWidget that switches the
 * keyboard to its key mode when pressed.
 */
#include "ui/name_entry/InputScreenKeyMode.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/name_entry/input_screen_keyboard.hpp"
#include "ui/name_entry/InputScreen.hpp"

// --------------------
// FUNCTIONS
// --------------------

InputScreenKeyMode::InputScreenKeyMode()
{
    selected = 0;
}

InputScreenKeyMode::~InputScreenKeyMode()
{
    CellSprite::destroy(sprite);
}

/* Draw the icon. */
void InputScreenKeyMode::render()
{
    BillboardDrawList::instance()->submit(sprite);
}

/* On a press of the unselected button, switch the keyboard to this key mode
 * (SEQ_PAGE_CHANGE) and select the button. */
void InputScreenKeyMode::press()
{
    if (selected != 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    sound_play(SEQ_PAGE_CHANGE, SOUND_VOICE_SE);
    keyboard->mode_set(index);
    selected = 1;
}

/* The two buttons, `selected` the current mode. */
InputScreenKeyMode *InputScreenKeyMode::array_create(InputScreenKeyboard *keyboard, int selected)
{
    unsigned char i;
    keyboard->screen_get();
    InputScreenKeyMode *modes =
        new ("InputScreenKeyMode.cpp(104)") InputScreenKeyMode[KEY_MODE_BUTTONS];
    for (i = 0; i < KEY_MODE_BUTTONS; i++) {
        modes[i].init(keyboard, i);
    }
    modes[selected].set_selected(1);
    return modes;
}

/* Bind the button to the keyboard, build its icon and register its touch row. */
void InputScreenKeyMode::init(InputScreenKeyboard *keyboard, int index)
{
    static const char *s_tiles[KEY_MODE_BUTTONS] = {"name_icon_e.NCBR", "name_icon_s.NCBR"};
    static const char *s_palette = "name00.NCLR";

    InputScreen *screen;
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;

    this->keyboard = keyboard;
    this->index = index;
    screen = this->keyboard->screen_get();
    gfx_table = screen->gfx_table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_tiles[index]));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_palette));
    sprite = sprite_create_screen_named(tiles, palette, 18, (short)(button_y(this->index) + 9),
                                        s_tiles[index], s_palette, 0, 0);
    sprite->set_depth(2);
    screen->touch_get()->row_add(this, 9, button_y(this->index), 18, 18, 1);
}

void InputScreenKeyMode::set_selected(u8 value)
{
    selected = value;
}

/* The y of button `index`. */
u8 InputScreenKeyMode::button_y(int index)
{
    return index * KEY_MODE_BUTTON_SPACING + KEY_MODE_BUTTON_FIRST_Y;
}
