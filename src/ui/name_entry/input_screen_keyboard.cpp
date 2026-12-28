/* input_screen_keyboard.cpp: the name entry screen's keyboard: the two key modes (letters, digits
 * and signs), their 62 keys (NameKey), the cursor attached to the last key pressed.
 *
 * The class is in ui/name_entry/input_screen_keyboard.hpp.
 */
#include "ui/name_entry/input_screen_keyboard.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/InputScreenDisp.hpp"
#include "ui/name_entry/InputScreenKeyBoardChar.hpp"
#include "ui/name_entry/InputScreenKeyMode.hpp"

// --------------------
// DATA
// --------------------

/* The keys' characters, by key mode: letters, then digits and signs. */
static char *s_keys[KEY_MODES][KEY_MODE_CHARS] = {
    {
        "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
        "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", " ", " ", " ", " ",
        "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
        "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", " ", " ", " ", " ",
    },
    {
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "?", "!", ".", ",", " ",
        " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ",
        " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ",
        " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ", " ",
    }};
/* The voiced kana, in Shift-JIS (no code reads them). */
static const char *s_dakuten_hiragana[] = {
    "\x82\xb4", "\x82\xb6", "\x82\xb8", "\x82\xba", "\x82\xbc", /* ざ じ ず ぜ ぞ */
    "\x82\xaa", "\x82\xac", "\x82\xae", "\x82\xb0", "\x82\xb2", /* が ぎ ぐ げ ご */
    "\x82\xbe", "\x82\xc0", "\x82\xc3", "\x82\xc5", "\x82\xc7", /* だ ぢ づ で ど */
    "\x82\xce", "\x82\xd1", "\x82\xd4", "\x82\xd7", "\x82\xda", /* ば び ぶ べ ぼ */
};
static const char *s_dakuten_katakana[] = {
    "\x83\x55", "\x83\x57", "\x83\x59", "\x83\x5b", "\x83\x5d", /* ザ ジ ズ ゼ ゾ */
    "\x83\x4b", "\x83\x4d", "\x83\x4f", "\x83\x51", "\x83\x53", /* ガ ギ グ ゲ ゴ */
    "\x83\x5f", "\x83\x61", "\x83\x64", "\x83\x66", "\x83\x68", /* ダ ヂ ヅ デ ド */
    "\x83\x6f", "\x83\x72", "\x83\x75", "\x83\x78", "\x83\x7b", /* バ ビ ブ ベ ボ */
    "\x83\x94",                                                 /* ヴ */
};
static const char *s_handakuten_hiragana[] = {
    "\x82\xcf", "\x82\xd2", "\x82\xd5", "\x82\xd8", "\x82\xdb", /* ぱ ぴ ぷ ぺ ぽ */
};
static const char *s_handakuten_katakana[] = {
    "\x83\x70", "\x83\x73", "\x83\x76", "\x83\x79", "\x83\x7c", /* パ ピ プ ペ ポ */
};

// --------------------
// FUNCTIONS
// --------------------

/* The key-mode buttons, the key sheets and keys, the cursor, then Delete and Backspace enabled. */
InputScreenKeyboard::InputScreenKeyboard(InputScreen *screen)
{
    this->screen = screen;
    mode = 0;
    display = screen->display_get();
    cursor_key = 0;
    key_modes = InputScreenKeyMode::array_create(this, mode);
    keys_build();
    cursor_build();
    edit_keys_enable();
}

InputScreenKeyboard::~InputScreenKeyboard()
{
    int i;

    delete[] key_modes;
    delete[] keys;
    for (i = 0; i < KEY_MODES; i++)
        CellSprite::destroy(key_sheets[i]);
    Cell::release(cursor_cell, 1);
    CellSprite::destroy(cursor_sprite);
    for (i = 0; i < ARRAY_COUNT(unused_frames); i++)
        CellSprite::destroy(unused_frames[i]);
}

/* InputScreen::update: the key holding the cursor. */
bool InputScreenKeyboard::update()
{
    if (cursor_key != 0)
        cursor_key->update();
    return true;
}

/* InputScreen::render: the mode button, the mode's key sheet, the key holding the cursor and the
 * two keys every mode has (delete and backspace). */
void InputScreenKeyboard::render()
{
    key_modes[mode].render();
    BillboardDrawList::instance()->submit(key_sheets[mode]);
    if (cursor_key != 0)
        cursor_key->render();
    keys[NAME_KEY_DELETE].render();
    keys[NAME_KEY_BACKSPACE].render();
}

/* Switch to key mode `mode` (a key-mode button's press). */
void InputScreenKeyboard::mode_set(int mode)
{
    key_modes[this->mode].set_selected(0);
    this->mode = mode;
    key_cursor_clear();
    edit_keys_enable();
}

/* In key modes 0 and 1, enable delete and backspace. */
void InputScreenKeyboard::edit_keys_enable()
{
    InputScreenKeyBoardChar *keys = this->keys;

    if (mode != 0 && mode != 1)
        return;
    keys[NAME_KEY_DELETE].enable();
    keys[NAME_KEY_BACKSPACE].enable();
}

/* Key `index` pressed (a NameKey): the character keys type the mode's character into the display
 * row, NAME_KEY_DELETE deletes and NAME_KEY_BACKSPACE backspaces; 0 when the display refuses. */
bool InputScreenKeyboard::key_press(u32 index)
{
    if (index < KEY_MODE_CHARS) {
        display->char_insert(s_keys[mode][index], mode, index);
        return true;
    }
    switch (index) {
    case NAME_KEY_DELETE:
        if (display->delete_char())
            return true;
        break;
    case NAME_KEY_BACKSPACE:
        if (display->backspace())
            return true;
        break;
    }
    return false;
}

/* Attach the shared cursor cell/sprite to the key just pressed, then restart the
 * cursor cell's animation at frame 0. */
void InputScreenKeyboard::key_cursor_set(InputScreenKeyBoardChar *key)
{
    key_cursor_clear();
    cursor_key = key;
    key->cursor_set(cursor_sprite, cursor_cell);
    NNS_G2dInitCellAnimation(cursor_cell->cell_animation,
                             NNS_G2dGetAnimSequenceByIdx(cursor_cell->anim_bank, 0),
                             cursor_cell->cell_bank);
}

/* Forget the key holding the cursor and take the cursor off `key` (a key whose cursor timer ran
 * out). */
void InputScreenKeyboard::key_cursor_expire(InputScreenKeyBoardChar *key)
{
    cursor_key = 0;
    key->cursor_clear();
}

/* Take the cursor off the key that holds it, if any. */
void InputScreenKeyboard::key_cursor_clear()
{
    if (cursor_key == 0)
        return;
    cursor_key->cursor_clear();
    cursor_key = 0;
}

/* The cursor's and the frames' files: one palette for all of them. */
struct NameFrameFiles {
    const char *palette;
    const char *cursor_tiles; /* the cursor sprite */
    CellTileFiles cursor_cell;
    const char *frame_tiles; /* the two frame sprites */
};
static NameFrameFiles s_name_frame_files = {
    "name_frame.NCLR",
    "name_frame00.NCBR",
    {"name_frame04.NCBR", "name_frame04.NCER", "name_frame04.NANR"},
    "name_frame02.NCBR",
};

/* The cursor sprite, the cursor cell and the two frame sprites from the screen's
 * XBB table. */
void InputScreenKeyboard::cursor_build()
{
    XbbTable *gfx_table = screen->gfx_table_get();
    NNSG2dBinaryFileHeader *tiles, *palette, *cells, *anims;
    int i;

    {
        const char *palette_file = s_name_frame_files.palette;

        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_name_frame_files.cursor_tiles));
        palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_file));
        cursor_sprite = sprite_create_screen_named(
            tiles, palette, 0, 0, s_name_frame_files.cursor_tiles, palette_file, 0, 0);
    }
    cursor_sprite->rect.alpha = NAME_FRAME_ALPHA;
    cursor_sprite->set_depth(3);

    {
        const char *anims_file = s_name_frame_files.cursor_cell.anims;

        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_name_frame_files.cursor_cell.tiles));
        palette = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_name_frame_files.palette));
        cells = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_name_frame_files.cursor_cell.cells));
        anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims_file));
        cursor_cell = cell_create_data_animated(
            tiles, palette, cells, anims, s_name_frame_files.cursor_cell.tiles,
            s_name_frame_files.palette, s_name_frame_files.cursor_cell.cells, anims_file, 0, 0);
    }
    cursor_cell->set_depth(4);

    for (i = 0; i < ARRAY_COUNT(unused_frames); i++) {
        const char *palette_file = s_name_frame_files.palette;

        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_name_frame_files.frame_tiles));
        palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_file));
        unused_frames[i] = sprite_create_screen_named(
            tiles, palette, 0, 0, s_name_frame_files.frame_tiles, palette_file, 0, 0);
        unused_frames[i]->rect.alpha = NAME_FRAME_ALPHA;
        unused_frames[i]->set_depth(3);
    }
}

/* One 176 x 104 key sheet per key mode, then the keys. */
void InputScreenKeyboard::keys_build()
{
    /* The key sheets' tiles, by key mode, and their palette. */
    static const char *s_key_sheet_tiles[KEY_MODES] = {"name_english.NCBR", "name_sign.NCBR"};
    static const char *s_key_sheet_palette = "name00.NCLR";
    XbbTable *gfx_table = screen->gfx_table_get();
    int i;

    for (i = 0; i < KEY_MODES; i++) {
        const char *pal = s_key_sheet_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_key_sheet_tiles[i]));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(pal));

        key_sheets[i] = sprite_create_screen_named_sized(tiles, palette, 120, 124, 176, 104,
                                                         s_key_sheet_tiles[i], pal, 0, 0);
        key_sheets[i]->set_depth(2);
    }
    keys = InputScreenKeyBoardChar::array_create(this);
}

/* The keyboard's key count. */
u32 InputScreenKeyboard::key_count_get()
{
    return NAME_KEY_COUNT;
}

InputScreen *InputScreenKeyboard::screen_get()
{
    return screen;
}
