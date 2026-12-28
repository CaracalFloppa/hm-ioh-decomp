/* InputScreenKeyBoardChar.cpp: one key of the name-entry screen's keyboard: its constructor,
 * destructors, widget slots and the press handler.
 */
#include "ui/name_entry/InputScreenKeyBoardChar.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/name_entry/input_screen_keyboard.hpp"
#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/InputScreenDisp.hpp"

// --------------------
// CONSTANTS
// --------------------

#define KEY_SIZE 16          /* a key's square, in pixels */
#define KEY_GAP 1            /* between two keys */
#define KEY_EDIT_GAP 2       /* between two editing keys */
#define KEY_CURSOR_FRAMES 24 /* how long the cursor stays on a pressed key */

// --------------------
// FUNCTIONS
// --------------------

/* The constructor: enabled, no sprite or cell yet. */
InputScreenKeyBoardChar::InputScreenKeyBoardChar()
{
    cursor_cell = 0;
    cursor_sprite = 0;
    enabled = 1;
    cursor_timer = 0;
}

InputScreenKeyBoardChar::~InputScreenKeyBoardChar()
{
}

/* Count the cursor's frames on the key; past KEY_CURSOR_FRAMES the keyboard takes it back, else
 * the cell goes on the widget list. */
bool InputScreenKeyBoardChar::update()
{
    if (cursor_cell != 0) {
        if (++cursor_timer > KEY_CURSOR_FRAMES)
            keyboard->key_cursor_expire(this);
        else
            WidgetList::instance()->add(cursor_cell);
    }
    return true;
}

/* Submit the cursor's sprite while it is on this key. */
void InputScreenKeyBoardChar::render()
{
    if (cursor_sprite == 0)
        return;
    BillboardDrawList::instance()->submit(cursor_sprite);
}

/* Build the keyboard's keys and register a touch row for each key. */
InputScreenKeyBoardChar *InputScreenKeyBoardChar::array_create(InputScreenKeyboard *keyboard)
{
    TouchManager *touch = keyboard->screen_get()->touch_get();
    InputScreenKeyBoardChar *keys =
        new ("InputScreenKeyBoardChar.cpp(100)") InputScreenKeyBoardChar[keyboard->key_count_get()];
    for (u8 i = 0; i < keyboard->key_count_get(); i++) {
        InputScreenKeyBoardChar *key = &keys[i];
        key->keyboard = keyboard;
        key->index = i;
        touch->row_add(&keys[i], key_pos_x(i), key_pos_y(i), KEY_SIZE, KEY_SIZE, 1);
    }
    return keys;
}

/* On a press of an enabled key the keyboard accepts, play the input sound, type
 * the key, and move the cursor sprite and cell onto it. */
void InputScreenKeyBoardChar::press()
{
    int x;
    int y;

    if (!enabled)
        return;
    if (!press_gate())
        return;
    if (!keyboard->key_press(index))
        return;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    keyboard->key_cursor_set(this);
    x = key_pos_x(index) + KEY_SIZE / 2;
    y = key_pos_y(index) + KEY_SIZE / 2;
    cursor_sprite->set_position((short)x, (short)y);
    cursor_cell->set_position(x, y);
    cursor_timer = 1;
}

/* The cursor's sprite and cell leave this key (InputScreenKeyboard::key_cursor_clear). */
void InputScreenKeyBoardChar::cursor_clear()
{
    cursor_sprite = 0;
    cursor_cell = 0;
    cursor_timer = 0;
}

/* The keyboard's cursor sprite and cell move onto this key. */
void InputScreenKeyBoardChar::cursor_set(CellSprite *cursor_sprite, Cell *cursor_cell)
{
    this->cursor_sprite = cursor_sprite;
    this->cursor_cell = cursor_cell;
}

/* Turn a disabled key on (without a sprite). */
void InputScreenKeyBoardChar::enable()
{
    if (enabled)
        return;
    cursor_sprite = 0;
    enabled = true;
}

/* The screen x of key `key`: KEY_BLOCK_COLUMNS columns per block of KEY_BLOCK_CHARS (the first
 * block at 35, the second at 123), the editing keys in KEY_EDIT_COLUMNS wider columns at 211. */
int InputScreenKeyBoardChar::key_pos_x(int key)
{
    int left;
    int columns;
    int gap;

    left = 35;
    columns = KEY_BLOCK_COLUMNS;
    gap = KEY_GAP;
    if (key >= KEY_BLOCK_CHARS && key < KEY_MODE_CHARS) {
        left = 123;
    } else if (key >= NAME_KEY_DELETE) {
        columns = KEY_EDIT_COLUMNS;
        gap = KEY_EDIT_GAP;
        left = 211;
    }
    return (gap + KEY_SIZE) * (key % columns) + left;
}

/* The screen y of key `key`: rows of 17 pixels from 72 in its block. */
int InputScreenKeyBoardChar::key_pos_y(int key)
{
    int first;
    int columns;

    first = 0;
    columns = KEY_BLOCK_COLUMNS;
    if (key >= KEY_BLOCK_CHARS && key < KEY_MODE_CHARS) {
        first = KEY_BLOCK_CHARS;
    } else if (key >= NAME_KEY_DELETE) {
        first = NAME_KEY_DELETE;
        columns = KEY_EDIT_COLUMNS;
    }
    return (key - first) / columns * 17 + 72;
}
