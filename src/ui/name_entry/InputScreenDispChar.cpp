/* InputScreenDispChar.cpp: one character cell of the name-entry screen's display row: its
 * destructors, widget slots, init, text and selection.
 */
#include "ui/name_entry/InputScreenDispChar.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nitro/mi/memory.h>
#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/Msg.hpp"

#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/InputScreenDisp.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor (the row's new[]): not selected, no text. */
InputScreenDispChar::InputScreenDispChar()
{
    selected = 0;
    text_state = INPUT_CHAR_EMPTY;
    key_mode = 0xff;
    key_index = 0xff;
    unk_13 = 0;
    MI_CpuFill8(text, 0, 3);
}

/* Release the cursor cell and the glyph, then the widget. */
InputScreenDispChar::~InputScreenDispChar()
{
    Cell::release(cursor_cell, 1);
    clear();
}

/* Put the cursor cell on the widget list. */
bool InputScreenDispChar::update()
{
    WidgetList::instance()->add(cursor_cell);
    return true;
}

/* Submit the glyph billboard once it is built (INPUT_CHAR_GLYPH). */
void InputScreenDispChar::render()
{
    if (text_state != INPUT_CHAR_GLYPH)
        return;
    BillboardDrawList::instance()->submit(&glyph);
}

/* The display row's cells: one per column of the row, centered in the 16 columns. */
InputScreenDispChar *InputScreenDispChar::array_create(InputScreenDisp *display)
{
    int off;
    u8 i;
    InputScreenDispChar *chars;

    display->screen_get();
    chars = new ("InputScreenDispChar.cpp(115)") InputScreenDispChar[display->count_get()];
    off = INPUT_DISP_ROW_COLUMNS - display->count_get();
    for (i = 0; i < display->count_get(); i++) {
        chars[i].pos_set(display->char_x((u8)(i + (off >> 1))), display->char_y(1));
        chars[i].init(display, i);
    }
    return chars;
}

/* Bind the character to its display and index, build the cursor cell from the
 * screen's table and register its touch rect. */
void InputScreenDispChar::init(InputScreenDisp *display, int index)
{
    InputScreen *screen;
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles_file;
    NNSG2dBinaryFileHeader *palette_file;
    NNSG2dBinaryFileHeader *cells_file;

    this->display = display;
    this->index = index;
    screen = this->display->screen_get();
    gfx_table = screen->gfx_table_get();
    tiles_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("name_cursor.NCBR"));
    palette_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("name00.NCLR"));
    cells_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("name_cursor.NCER"));
    cursor_cell = cell_create_data_animated(
        tiles_file, palette_file, cells_file, gfx_table->data_by_name("name_cursor.NANR"),
        "name_cursor.NCBR", "name00.NCLR", "name_cursor.NCER", "name_cursor.NANR",
        (short)(screen_x + 8), (short)(screen_y + 24));
    cursor_cell->sequence_set(selected);
    cursor_cell->set_depth(4);
    screen->touch_get()->row_add(this, screen_x, screen_y, 8, 16, 1);
}

/* Take another character's state: without a glyph only the state, else (when the text differs)
 * its text, the key it was typed with and a new glyph. */
void InputScreenDispChar::copy_state(InputScreenDispChar *other)
{
    Font *font = display->screen_get()->font_get();
    short glyph_code;
    unsigned char token_kind;

    /* BUG: a blank copied here keeps INPUT_CHAR_BLANK but clear() has zeroed its text, so
     * name_build ends the name at this cell. When delete or backspace shifts a typed space left,
     * the row still shows the whole name but the saved one stops before the space (empty when
     * the space lands in the first cell). */
    if (other->text_state < INPUT_CHAR_GLYPH) {
        clear();
        text_state = other->text_state;
        return;
    }
    if (strcmp(text, other->text) == 0)
        return;
    clear();
    strcpy(text, other->text);
    text_state = INPUT_CHAR_GLYPH;
    key_mode = other->key_mode;
    key_index = other->key_index;
    unk_13 = other->unk_13;
    font->text_token_decode((unsigned char *)text, &glyph_code, &token_kind);
    font->glyph_sprite_create(&glyph, glyph_code, 1, screen_x, screen_y, FONT_WINDOW, 0);
    glyph.set_depth(3);
}

/* Select the cursor frame (0 normal, 1 selected). */
void InputScreenDispChar::set_selected(int selected)
{
    this->selected = selected;
    NNS_G2dInitCellAnimation(cursor_cell->cell_animation,
                             NNS_G2dGetAnimSequenceByIdx(cursor_cell->anim_bank, this->selected),
                             cursor_cell->cell_bank);
}

/* Set the text: a blank (the full-width space or " ") is INPUT_CHAR_BLANK, anything else
 * INPUT_CHAR_GLYPH with the keyboard key it was typed with (mode, index) and a new glyph. */
void InputScreenDispChar::set_text(char *character, int key_mode, int key_index)
{
    Font *font;
    short glyph_code;
    unsigned char token_kind;

    clear();
    strcpy(text, character);
    if (strcmp("\x81\x40", character) == 0 || strcmp(" ", character) == 0) {
        text_state = INPUT_CHAR_BLANK;
        return;
    }
    text_state = INPUT_CHAR_GLYPH;
    this->key_mode = key_mode;
    this->key_index = key_index;
    font = display->screen_get()->font_get();
    font->text_token_decode((unsigned char *)text, &glyph_code, &token_kind);
    font->glyph_sprite_create(&glyph, glyph_code, 1, screen_x, screen_y, FONT_WINDOW, 0);
    glyph.set_depth(3);
}

/* On a press, play the input sound and select this character in the display
 * row. */
void InputScreenDispChar::press()
{
    if (!press_gate())
        return;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    display->select(index);
}

/* Set the character's screen position (pixels). */
void InputScreenDispChar::pos_set(u8 x, u8 y)
{
    screen_x = x;
    screen_y = y;
}

/* Whether the character cell is empty (INPUT_CHAR_EMPTY). */
bool InputScreenDispChar::is_empty()
{
    return (text_state == INPUT_CHAR_EMPTY);
}

/* Whether the character cell shows a glyph (INPUT_CHAR_GLYPH). */
bool InputScreenDispChar::has_text()
{
    return (text_state == INPUT_CHAR_GLYPH);
}

/* Clear the cell unless it is already empty. */
void InputScreenDispChar::clear_if_filled()
{
    if (text_state == INPUT_CHAR_EMPTY)
        return;
    clear();
}

/* Clear the cell: release its glyph billboard and blank its text. */
void InputScreenDispChar::clear()
{
    if (text_state == INPUT_CHAR_GLYPH) {
        display->screen_get()->font_get()->glyph_release(&glyph);
    }
    text_state = INPUT_CHAR_EMPTY;
    key_mode = 0xff;
    key_index = 0xff;
    unk_13 = 0;
    MI_CpuFill8(text, 0, 3);
}

/* The character's text buffer (a blank cell's too); null only when the cell is empty. */
char *InputScreenDispChar::text_get()
{
    if (text_state == INPUT_CHAR_EMPTY)
        return 0;
    return text;
}
