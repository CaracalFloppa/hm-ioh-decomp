/* InputScreenKeyMode.hpp: the name entry keyboard's two key-mode buttons. */
#ifndef IOH_INPUTSCREENKEYMODE_HPP
#define IOH_INPUTSCREENKEYMODE_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"
#include "ui/name_entry/input_screen_keyboard.hpp"

struct CellSprite;
struct Cell;

/* The buttons' y (InputScreenKeyMode::button_y): the first one's, and the step to the next. */
#define KEY_MODE_BUTTON_FIRST_Y 76
#define KEY_MODE_BUTTON_SPACING 22
/* The pair of buttons (array_create). */
#define KEY_MODE_BUTTONS 2

/* One of the keyboard's two key-mode buttons: button 0 or 1 switches the keyboard to that key mode
 * (name_icon_e / name_icon_s). The keyboard clears the old mode's `selected` when it switches. */
struct InputScreenKeyMode : MenuWidget {
    InputScreenKeyMode(); /* the pair's new[] */
    virtual ~InputScreenKeyMode();
    virtual void render();
    virtual void press();
    void init(InputScreenKeyboard *keyboard, int index);
    void set_selected(u8 value);
    static InputScreenKeyMode *array_create(InputScreenKeyboard *keyboard,
                                            int selected); /* new[2] */
    static u8 button_y(int index);                         /* button `index`'s y */

    u8 selected; /* 1 = the current mode: press does nothing */
    u8 index;    /* key mode 0/1 */
    InputScreenKeyboard *keyboard;
    CellSprite *sprite; /* the button's icon */
};

IOH_CHECK_OFFSET(InputScreenKeyMode, selected, 0x0E);
IOH_CHECK_OFFSET(InputScreenKeyMode, index, 0x0F);
IOH_CHECK_OFFSET(InputScreenKeyMode, keyboard, 0x10);
IOH_CHECK_OFFSET(InputScreenKeyMode, sprite, 0x14);
IOH_CHECK_SIZE(InputScreenKeyMode, 0x18);

#endif
