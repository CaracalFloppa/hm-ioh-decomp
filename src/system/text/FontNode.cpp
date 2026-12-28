/* FontNode.cpp: a text label, a string or a number drawn as glyph sprites in a font.
 *
 * The class is in system/text/FontNode.hpp.
 */
#include "system/text/FontNode.hpp"

#include <string.h>

#include "common/heap.h"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/text_tables.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* A string label: a heap copy of the text and a glyph per token. */
FontNode::FontNode(Font *font, const char *text, int x, u8 y, u16 z, u8 token_len, u8 color)
{
    int i;
    s16 token;
    unsigned char len;

    init(font, x, y, z, token_len, color);
    is_number = 0;
    length = strlen(text);
    this->text = new ("FontNode.cpp(33)") char[length + 1];
    strcpy(this->text, text);
    this->text[length] = 0;
    glyphs =
        (CellSprite *)new ("FontNode.cpp(38)") u8[length / this->token_len * sizeof(CellSprite)];
    for (i = 0; i < length / this->token_len; i++) {
        font->text_token_decode((unsigned char *)this->text + i * this->token_len, &token, &len);
        font->glyph_sprite_create(&glyphs[i], token, this->token_len,
                                  this->x + i * (this->token_len * 8), this->y, this->color, 0);
        glyphs[i].set_depth(key_get());
    }
}

/* A number label, its digits from the ones leftwards. */
FontNode::FontNode(Font *font, int value, int x, u8 y, u16 z, u8 token_len, u8 color)
{
    int digits_left;
    int i;
    s16 token;
    unsigned char len;

    init(font, x, y, z, token_len, color);
    is_number = 1;
    this->number = value;
    length = 1;
    if (value >= 10) {
        while (value >= 10) {
            length++;
            value /= 10;
        }
    }
    glyphs = (CellSprite *)new ("FontNode.cpp(86)") u8[length * sizeof(CellSprite)];
    digits_left = this->number;
    for (i = 0; i < length; i++) {
        /* Negative values are not handled: length stays 1 and digits_left % 10 indexes before
         * digit_text_tokens. */
        font->text_token_decode((unsigned char *)digit_text_tokens[digits_left % 10], &token, &len);
        font->glyph_sprite_create(&glyphs[i], token, this->token_len,
                                  this->x - i * (this->token_len * 8), this->y, this->color, 0);
        glyphs[i].set_depth(key_get());
        digits_left /= 10;
    }
}

/* The fields both constructors set. */
void FontNode::init(Font *font, int x, int y, u16 z, u8 token_len, u8 color)
{
    this->font = font;
    this->x = x;
    this->y = y;
    key_set(z);
    this->token_len = token_len;
    this->color = color;
    visible = 1;
}

/* Release the glyphs and the string. */
FontNode::~FontNode()
{
    int i;

    i = 0;
    if (is_number == 0) {
        delete[] text;
        for (; i < length / token_len; i++) {
            font->glyph_release(&glyphs[i]);
        }
    } else {
        for (; i < length; i++) {
            font->glyph_release(&glyphs[i]);
        }
    }
    delete[] (u8 *)glyphs;
}

/* Draw the glyphs. */
void FontNode::draw()
{
    int i;
    int j;

    if (visible == 0)
        return;
    if (is_number == 0) {
        for (i = 0; i < length / token_len; i++) {
            BillboardDrawList::instance()->submit(&glyphs[i]);
        }
    } else {
        for (j = 0; j < length; j++) {
            BillboardDrawList::instance()->submit(&glyphs[j]);
        }
    }
}

/* Set the y of the glyphs' centers: a label made at y has them at y + 8. */
void FontNode::y_set(s16 y)
{
    int i;
    int j;

    if (is_number == 0) {
        for (i = 0; i < length / token_len; i++) {
            glyphs[i].rect.y = y;
        }
    } else {
        for (j = 0; j < length; j++) {
            glyphs[j].rect.y = y;
        }
    }
}

/* Move the glyphs' y by delta. */
void FontNode::y_move(s16 delta)
{
    int i;
    int j;

    if (is_number == 0) {
        for (i = 0; i < length / token_len; i++) {
            glyphs[i].rect.y += delta;
        }
    } else {
        for (j = 0; j < length; j++) {
            glyphs[j].rect.y += delta;
        }
    }
}

/* Show or hide the label. */
void FontNode::visible_set(int visible)
{
    this->visible = visible;
}
