/* InputScreenKeyBoardChar.hpp: one key of the name entry screen's keyboard. */
#ifndef IOH_INPUTSCREENKEYBOARDCHAR_HPP
#define IOH_INPUTSCREENKEYBOARDCHAR_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"
#include "ui/name_entry/input_screen_keyboard.hpp"

struct CellSprite;
struct Cell;

/* One key of the 62-key name-entry keyboard (two blocks of 5 columns x 6 rows, and the two
 * editing keys): a MenuWidget. The keyboard builds them with new[]
 * (InputScreenKeyBoardChar::array_create). */
struct InputScreenKeyBoardChar : MenuWidget {
    InputScreenKeyBoardChar(); /* the keyboard's new[] */
    virtual ~InputScreenKeyBoardChar();
    virtual bool update();                                         /* the time the cursor stays */
    virtual void render();                                         /* submit the cursor's sprite */
    virtual void press();                                          /* type the key */
    void cursor_clear();                                           /* the cursor leaves the key */
    void cursor_set(CellSprite *cursor_sprite, Cell *cursor_cell); /* the cursor moves onto it */
    void enable();
    static InputScreenKeyBoardChar *
    array_create(InputScreenKeyboard *keyboard); /* new[] of the keys */
    static int key_pos_x(int key);               /* key `key`'s screen x */
    static int key_pos_y(int key);               /* and y */

    u8 index;        /* key index 0..61 */
    u8 cursor_timer; /* frames since the press */
    bool enabled;
    InputScreenKeyboard *keyboard; /* the owning keyboard */
    CellSprite *cursor_sprite;     /* the keyboard's, while the cursor is on this key */
    Cell *cursor_cell;             /* the same */
};

IOH_CHECK_OFFSET(InputScreenKeyBoardChar, index, 0x0E);
IOH_CHECK_OFFSET(InputScreenKeyBoardChar, cursor_timer, 0x0F);
IOH_CHECK_OFFSET(InputScreenKeyBoardChar, enabled, 0x10);
IOH_CHECK_OFFSET(InputScreenKeyBoardChar, keyboard, 0x14);
IOH_CHECK_OFFSET(InputScreenKeyBoardChar, cursor_sprite, 0x18);
IOH_CHECK_OFFSET(InputScreenKeyBoardChar, cursor_cell, 0x1C);
IOH_CHECK_SIZE(InputScreenKeyBoardChar, 0x20);

#endif
