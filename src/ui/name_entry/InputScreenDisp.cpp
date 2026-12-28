/* InputScreenDisp.cpp: the name-entry screen's display row: the caption above it and the row of
 * character cells, with the selection, typing, deleting and the name it spells. */
#include "ui/name_entry/InputScreenDisp.hpp"

#include <string.h>

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/types.h"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/name_entry/InputScreen.hpp"
#include "ui/name_entry/InputScreenDispChar.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The constructor: take the screen's mode, show its caption (INPUT_MODE_TEST has a fixed text
 * and a longer row) and build the row with the first cell selected. */
InputScreenDisp::InputScreenDisp(InputScreen *screen)
{
    this->screen = screen;
    mode = screen->mode_get();
    name = 0;
    selected = 0;
    char_count = 6;
    switch (mode) {
    case INPUT_MODE_NAME: {
        char text[8];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_NICKNAME: {
        char text[12];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_NICKNAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_CHILD_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_CHILD_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_ISLAND_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_ISLAND_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_RANCH_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_RANCH_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_DOG_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_DOG_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_HORSE_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_HORSE_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_CHICK_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_CHICK_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_CHICKEN_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_CHICKEN_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_CALF_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_CALF_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_COW_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_COW_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_LAMB_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_LAMB_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_SHEEP_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_SHEEP_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_FRIEND_NAME: {
        char text[20];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_FRIEND_NAME_CAPTION, text,
                                              sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_FRIEND_RANCH_NAME: {
        char text[28];
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_FRIEND_RANCH_NAME_CAPTION,
                                              text, sizeof(text));
        caption_create(text);
        break;
    }
    case INPUT_MODE_TEST:
        char_count = 14;
        caption_create("test test test");
        break;
    }
    chars = InputScreenDispChar::array_create(this);
    chars->set_selected(1);
}

/* Free the name, delete the cells and release the caption's glyphs. */
InputScreenDisp::~InputScreenDisp()
{
    int i;

    if (name != 0) {
        delete[] name;
        name = 0;
    }
    delete[] chars;
    for (i = 0; i < caption_length; i++)
        screen->font_get()->glyph_release(&caption_glyphs[i]);
    delete[] caption_glyphs;
}

/* Put every cell's cursor on the widget list. */
bool InputScreenDisp::update()
{
    int i;

    for (i = 0; i < char_count; i++)
        chars[i].update();
    return true;
}

/* Draw the caption's glyphs and every cell. */
void InputScreenDisp::render()
{
    int i;
    int j;

    for (i = 0; i < caption_length; i++)
        BillboardDrawList::instance()->submit(&caption_glyphs[i]);
    for (j = 0; j < char_count; j++)
        chars[j].render();
}

/* Type a character into the selected cell and move to the next one. */
bool InputScreenDisp::char_insert(char *character, int key_mode, int key_index)
{
    chars[selected].set_text(character, key_mode, key_index);
    if (selected + 1 != char_count)
        select(selected + 1);
    return true;
}

/* Build the caption's glyphs, one per character of `text`. */
void InputScreenDisp::caption_create(char *text)
{
    Font *font;
    unsigned char i;

    font = screen->font_get();
    caption_length = strlen(text);
    caption_glyphs = new ("InputScreenDisp.cpp(481)") CellSprite[caption_length];
    for (i = 0; i < caption_length; i++) {
        short glyph;
        unsigned char token_kind;

        font->text_token_decode((unsigned char *)text + i, &glyph, &token_kind);
        font->glyph_sprite_create(&caption_glyphs[i], glyph, 1, char_x(i + 3), char_y(0),
                                  FONT_WINDOW, 0);
        caption_glyphs[i].set_depth(2);
    }
}

/* Move the selection to cell `index`. */
void InputScreenDisp::select(u8 index)
{
    if (selected == index)
        return;
    chars[selected].set_selected(0);
    selected = index;
    chars[selected].set_selected(1);
}

/* Delete the selected cell's character: shift the cells after it down one and
 * clear the last. */
bool InputScreenDisp::delete_char()
{
    int i;

    if (!has_cell_from(selected))
        return false;
    for (i = 0; i < char_count - selected - 1; i++)
        (&chars[selected] + i)->copy_state(&chars[selected] + i + 1);
    (&chars[char_count] - 1)->clear_if_filled();
    return true;
}

/* Backspace: select the cell before and delete its character. */
bool InputScreenDisp::backspace()
{
    if (selected == 0)
        return false;
    /* BUG: on a full name Backspace deletes the letter before the last, not the last: ABCDEF
     * becomes ABCDF, then ABCF. char_insert leaves the last cell selected once it is filled, and
     * backspace always takes the cell before the selected one. Delete removes the last letter. */
    select(selected - 1);
    delete_char();
    return true;
}

/* Whether a cell from `index` on is not empty. */
bool InputScreenDisp::has_cell_from(u8 index)
{
    for (; index < char_count; index++) {
        if (!chars[index].is_empty())
            return true;
    }
    return false;
}

/* Whether a cell from `index` on has a character. */
bool InputScreenDisp::has_text_from(u8 index)
{
    for (; index < char_count; index++) {
        if (chars[index].has_text())
            return true;
    }
    return false;
}

/* When the row has a letter, build the name up to its last filled cell (typed spaces count). */
bool InputScreenDisp::confirm()
{
    if (!has_text_from(0))
        return false;
    name_build(name_length());
    return true;
}

/* Build the row's name, one character per cell (a blank for an empty cell). */
void InputScreenDisp::name_build(int count)
{
    int i;

    name = new ("InputScreenDisp.cpp(774)") char[count + 1];
    for (i = 0; i < count; i++) {
        char *character = chars[i].text_get();
        if (character != 0)
            strcpy(name + i, character);
        else
            memcpy(name + i, " ", 2);
    }
    name[count] = 0;
}

/* The length of the display row's text: up to its last non-empty cell (at least 1). */
int InputScreenDisp::name_length()
{
    unsigned int slot;
    for (slot = (u8)(char_count - 1); slot != 0; slot = (u8)(slot - 1)) {
        if (!chars[slot].is_empty())
            return (u8)(slot + 1);
    }
    return 1;
}

/* The built name. */
char *InputScreenDisp::name_get()
{
    return name;
}

/* Free the built name. */
void InputScreenDisp::name_release()
{
    delete[] name;
    name = 0;
}

/* The pixel x of the caption's glyph `index`. */
u8 InputScreenDisp::char_x(unsigned int index)
{
    return index * 8;
}

/* The pixel y of the caption's line `row`. */
u8 InputScreenDisp::char_y(unsigned int row)
{
    return row * INPUT_DISP_LINE_HEIGHT + INPUT_DISP_FIRST_Y;
}

/* The display row's owner screen. */
InputScreen *InputScreenDisp::screen_get()
{
    return screen;
}

/* The number of cells in the display row. */
u8 InputScreenDisp::count_get()
{
    return char_count;
}
