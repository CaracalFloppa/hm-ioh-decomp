/* input_screen_keyboard.hpp: the name entry screen's keyboard. The key tables and resource names
 * are input_screen_keyboard.cpp's own statics. */
#ifndef IOH_INPUT_SCREEN_KEYBOARD_HPP
#define IOH_INPUT_SCREEN_KEYBOARD_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

struct InputScreenDisp;
struct InputScreenKeyBoardChar; /* ui/name_entry/InputScreenKeyBoardChar.hpp */
struct InputScreenKeyMode;      /* ui/name_entry/InputScreenKeyMode.hpp */
struct InputScreen;

/* the name frame's sprites (the key frames and the cursor's), see-through (of CELL_ALPHA_OPAQUE) */
#define NAME_FRAME_ALPHA 12

/* The keyboard's key modes (the letters, then the digits and signs: a key sheet, a key-mode button
 * and a row of s_keys each) and the characters a mode's keys carry. */
#define KEY_MODES 2
#define KEY_MODE_CHARS 60
/* The character keys stand in two blocks of KEY_BLOCK_CHARS (KEY_BLOCK_COLUMNS columns); the two
 * editing keys follow them in a column pair of their own (InputScreenKeyBoardChar::key_pos_x /
 * _y). */
#define KEY_BLOCK_CHARS 30
#define KEY_BLOCK_COLUMNS 5
#define KEY_EDIT_COLUMNS 2

/* The keyboard's keys (InputScreenKeyBoardChar::index): 0 .. KEY_MODE_CHARS - 1 type the mode's
 * character, then the editing keys (InputScreenKeyboard::key_press). */
enum NameKey {
    NAME_KEY_DELETE = KEY_MODE_CHARS,
    NAME_KEY_BACKSPACE,
    NAME_KEY_COUNT,
};

/* The name entry screen's keyboard (input_screen_keyboard.cpp), built by the InputScreen
 * constructor. It owns the 62 key cells, the two key-mode buttons and two key sheets, and shares
 * one cursor cell and sprite attached to whichever key was pressed. */
struct InputScreenKeyboard {
    InputScreenKeyboard(InputScreen *screen); /* InputScreen's constructor */
    virtual ~InputScreenKeyboard();
    bool update();           /* InputScreen::update */
    void render();           /* InputScreen::render */
    void mode_set(int mode); /* a key-mode button's press */
    void edit_keys_enable();
    bool key_press(u32 index); /* a key's press; 0 when refused */
    void key_cursor_set(InputScreenKeyBoardChar *key);
    void key_cursor_expire(InputScreenKeyBoardChar *key);
    void key_cursor_clear();
    void cursor_build();
    void keys_build();
    u32 key_count_get();
    InputScreen *screen_get();

    u8 mode;                             /* current key-mode index */
    InputScreenKeyBoardChar *cursor_key; /* the key holding the cursor */
    struct InputScreenDisp *display;     /* InputScreen::display_get */
    InputScreenKeyMode *key_modes;       /* the two key-mode buttons (new[2]) */
    InputScreenKeyBoardChar *keys;       /* NAME_KEY_COUNT of them */
    InputScreen *screen;                 /* the owner; screen_get */
    CellSprite *key_sheets[KEY_MODES];   /* one picture of the keys per key mode */
    Cell *cursor_cell;                   /* shared cursor cell, Cell::release */
    CellSprite *cursor_sprite;           /* attached to a key */
    CellSprite *unused_frames
        [2]; /* two name_frame02 sprites (cursor_build); never submitted, so never drawn */
};

IOH_CHECK_OFFSET(InputScreenKeyboard, mode, 0x04);
IOH_CHECK_OFFSET(InputScreenKeyboard, cursor_key, 0x08);
IOH_CHECK_OFFSET(InputScreenKeyboard, display, 0x0C);
IOH_CHECK_OFFSET(InputScreenKeyboard, key_modes, 0x10);
IOH_CHECK_OFFSET(InputScreenKeyboard, keys, 0x14);
IOH_CHECK_OFFSET(InputScreenKeyboard, screen, 0x18);
IOH_CHECK_OFFSET(InputScreenKeyboard, key_sheets, 0x1C);
IOH_CHECK_OFFSET(InputScreenKeyboard, cursor_cell, 0x24);
IOH_CHECK_OFFSET(InputScreenKeyboard, cursor_sprite, 0x28);
IOH_CHECK_OFFSET(InputScreenKeyboard, unused_frames, 0x2C);
IOH_CHECK_SIZE(InputScreenKeyboard, 0x34);

#endif
