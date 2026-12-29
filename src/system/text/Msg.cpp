/* Msg.cpp: the message text object (Msg: ObjectNode, system/text/Msg.hpp). */
#include "system/text/Msg.hpp"

#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"

#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The pen at (x, y), the pace from `mode`, a heap copy of the text. */
Msg::Msg(const char *text, int x, int y, MsgMode mode, u8 color, u8 sprites)
{
    int length;

    font = 0;
    cursor = 0;
    token = 0;
    token_len = 0;
    delay = 0;
    timer = 0;
    count = 0;
    depth = 0;
    color_default = color;
    this->color = color;
    insert = 0;
    text_flags = 0;
    MI_CpuFill8(glyphs, 0, sizeof(glyphs));
    font = new ("Msg.cpp(52)") Font;
    length = strlen(text);
    this->text = new ("Msg.cpp(56)") char[length + MSG_TEXT_END_ZEROS];
    MI_CpuCopy8(text, this->text, length);
    MI_CpuFill8(this->text + length, 0, MSG_TEXT_END_ZEROS);
    DC_FlushRange(this->text, length + MSG_TEXT_END_ZEROS);
    cursor = this->text;
    pen_x = (s16)x;
    anchor_x = pen_x;
    pen_y = (s16)y;
    anchor_y = pen_y;
    switch (mode) {
    case MSG_MODE_TYPED:
        delay = 0;
        break;
    case MSG_MODE_TYPED_SLOW:
        delay = 1;
        break;
    case MSG_MODE_TYPED_FAST:
        delay = -2;
        break;
    case MSG_MODE_INSTANT:
        text_flags |= MSG_FAST;
        break;
    case MSG_MODE_FAST:
        text_flags |= MSG_FAST;
        break;
    }
    if (sprites == 0)
        text_flags |= MSG_BUFFERED;
    text_flags |= MSG_ALIVE;
    if (mode == MSG_MODE_INSTANT)
        update();
}

/* The destructor; deleting returns the object to its pool. */
Msg::~Msg()
{
    dispose();
}

/* Free the glyphs (or the font buffer), the text copy and the renderer. */
void Msg::dispose()
{
    unsigned int i;

    if (text_flags == 0)
        return;
    if (!(text_flags & MSG_BUFFERED)) {
        for (i = 0; i < count; i++) {
            font->glyph_release(glyphs[i]);
            delete glyphs[i];
            glyphs[i] = 0;
        }
    } else {
        font->text_layer_clear();
    }
    delete[] text;
    delete font;
    text_flags = 0;
}

/* The tokens of this frame. */
bool Msg::update()
{
    int i;

    if (text_flags & (MSG_FINISHED | MSG_PAUSED))
        return true;
    if (text_flags & MSG_FAST) {
        i = 0;
        while ((text_flags & MSG_FINISHED) == 0 && (text_flags & MSG_FAST) != 0) {
            advance();
            if (++i == MSG_FAST_TOKENS)
                break;
        }
    } else if (delay < 0) {
        i = 0;
        while ((text_flags & MSG_PAUSED) == 0 && i < abs(delay)) {
            advance();
            i++;
        }
    } else if (delay > timer) {
        timer = timer + 1;
    } else {
        advance();
        timer = 0;
    }
    return true;
}

/* Submit the glyph sprites. */
void Msg::render()
{
    int i;
    if (!text_flags)
        return;
    if (text_flags & MSG_HIDDEN)
        return;
    if (text_flags & MSG_BUFFERED)
        return;
    for (i = 0; i < count; i++)
        BillboardDrawList::instance()->submit(glyphs[i]);
}

void Msg::set_visible(int visible)
{
    if (visible)
        text_flags &= ~MSG_HIDDEN;
    else
        text_flags |= MSG_HIDDEN;
}

void Msg::set_waiting(int on)
{
    if (on)
        text_flags |= MSG_WAITING | MSG_PAUSED;
    else
        text_flags &= ~(MSG_WAITING | MSG_PAUSED);
}

void Msg::fast_forward()
{
    text_flags |= MSG_FAST;
}

/* Every glyph's depth (CellSprite::set_depth), remembered for new glyphs. */
void Msg::set_depth(int z)
{
    int i;

    for (i = 0; i < count; i++)
        glyphs[i]->set_depth(z);
    depth = z;
}

/* Move the text so its anchor is (x, y). */
void Msg::set_position(int x, int y)
{
    int dx = x - anchor_x;
    int dy = y - anchor_y;
    int i;

    for (i = 0; i < count; i++) {
        glyphs[i]->rect.x += (s16)dx;
        glyphs[i]->rect.y += (s16)dy;
    }
    pen_x += (s16)dx;
    pen_y += (s16)dy;
    anchor_x = (s16)x;
    anchor_y = (s16)y;
}

void Msg::move_relative(int dx, int dy)
{
    set_position(anchor_x + dx, anchor_y + dy);
}

void Msg::set_sound(int on)
{
    if (on)
        text_flags |= MSG_SOUND;
    else
        text_flags &= ~MSG_SOUND;
}

bool Msg::is_waiting()
{
    return (text_flags & MSG_WAITING) ? true : false;
}

bool Msg::is_finished()
{
    return (text_flags & MSG_FINISHED);
}

/* X distance from the first glyph to the last. */
int Msg::text_width()
{
    u16 glyph_count = count;
    CellSprite *first = glyphs[0];
    CellSprite *last = glyphs[glyph_count - 1];
    return last->rect.x - first->rect.x;
}

u16 Msg::glyph_count_get()
{
    return count;
}

int Msg::anchor_y_get()
{
    return anchor_y;
}

/* Take a new text object's memory from the text objects' pool. */
void *Msg::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_MSG]);
}

/* Read one token and act on it. */
void Msg::advance()
{
    int token_bytes = next_token();
    if (token_bytes != -1) {
        if (token_len == TEXT_TOKEN_CONTROL)
            control_code();
        else
            glyph_add();
    } else {
        text_flags |= MSG_FINISHED;
    }
}

/* Decode the next token from the inserted string or the text. */
int Msg::next_token()
{
    int token_bytes = 0;
    if (text_flags & MSG_INSERTING)
        token_bytes = insert_token_next();
    if (!(text_flags & MSG_INSERTING))
        token_bytes = font->text_token_decode((unsigned char *)cursor, &token, &token_len);
    if (token_bytes != -1 && !(text_flags & MSG_INSERTING)) {
        if (token_len == TEXT_TOKEN_CONTROL)
            cursor += TEXT_CONTROL_BYTES;
        else
            cursor += token_len;
    }
    return token_bytes;
}

/* The '@' control codes. The substitutions insert a message slot or a name from the game state. */
void Msg::control_code()
{
    unsigned int i;

    switch (token) {
    case MSG_CONTROL_NEWLINE:
        pen_x = anchor_x;
        pen_y = pen_y + 16;
        break;
    case MSG_CONTROL_WAIT:
        text_flags |= MSG_WAITING | MSG_PAUSED;
        text_flags &= ~MSG_FAST;
        break;
    case MSG_CONTROL_PAGE:
        if (!(text_flags & MSG_BUFFERED)) {
            for (i = 0; i < count; i++) {
                font->glyph_release(glyphs[i]);
                delete glyphs[i];
                glyphs[i] = 0;
            }
        } else {
            font->text_layer_clear();
        }
        delete font;
        font = new ("Msg.cpp(453)") Font;
        count = 0;
        pen_x = anchor_x;
        pen_y = anchor_y;
        break;
    case MSG_CONTROL_NOT_FAST:
        text_flags &= ~MSG_FAST;
        break;
    case MSG_CONTROL_SLOT_0:
        insert_text(MessageManager::instance()->slot_get(0));
        break;
    case MSG_CONTROL_SLOT_1:
        insert_text(MessageManager::instance()->slot_get(1));
        break;
    case MSG_CONTROL_SLOT_2:
        insert_text(MessageManager::instance()->slot_get(2));
        break;
    case MSG_CONTROL_SLOT_3:
        insert_text(MessageManager::instance()->slot_get(3));
        break;
    case MSG_CONTROL_PLAYER_NAME:
        insert_text(GameState::instance()->player_name);
        break;
    case MSG_CONTROL_CHILD_NAME:
        insert_text(GameState::instance()->child_name);
        break;
    case MSG_CONTROL_RANCH_NAME:
        insert_text(GameState::instance()->ranch_name);
        break;
    case MSG_CONTROL_NICKNAME:
        insert_text(GameState::instance()->nickname);
        break;
    case MSG_CONTROL_ISLAND_NAME:
        insert_text(GameState::instance()->island_name);
        break;
    case MSG_CONTROL_RANCHER_TITLE:
        insert_text(GameState::instance()->rancher_title);
        break;
    case MSG_CONTROL_COLOR_DEFAULT:
        color = color_default;
        break;
    case MSG_CONTROL_COLOR_2:
        color = FONT_WINDOW_BLUE;
        break;
    case MSG_CONTROL_COLOR_1:
        color = FONT_WINDOW_RED;
        break;
    case MSG_CONTROL_H:
        break;
    case MSG_CONTROL_D:
        break;
    }
}

/* Draw the current token as a new glyph sprite (or into the font buffer) and advance the
 * pen by the token's width. */
void Msg::glyph_add()
{
    CellSprite glyph;

    if (text_flags & MSG_SOUND) {
        sound_play(SEQ_MESSEGE_OPEN, SOUND_VOICE_MESSAGE);
    }
    if ((text_flags & MSG_BUFFERED) == 0) {
        font->glyph_sprite_create(&glyph, token, token_len, pen_x & 0xff, pen_y & 0xff, color,
                                  depth);
        /* No room check: a page of more than ARRAY_COUNT(glyphs) glyphs without an @p writes
         * past glyphs, into text and cursor. */
        glyphs[count] = new ("Msg.cpp(559)") CellSprite;
        *glyphs[count] = glyph;
        count += 1;
    } else {
        font->glyph_blit(token, token_len, pen_x >> 3 & 0xff, pen_y >> 3 & 0xff, color, count, 1);
        count += 1;
    }
    if (token_len == TEXT_TOKEN_TWO_BYTE)
        pen_x += 16;
    else if (token_len == TEXT_TOKEN_ONE_BYTE)
        pen_x += 8;
}

/* Insert a substitution string ahead of the rest of the current one. A trailing '\n' is dropped
 * through a heap copy; while an insertion is still being read its remainder is appended after the
 * new text. */
void Msg::insert_text(const char *text)
{
    char remaining[sizeof(insert_buf)] = {0};
    char *copy;
    int len;

    len = strlen(text);
    copy = new char[len];
    if (text[len - 1] == '\n') {
        MI_CpuFill8(copy, 0, len);
        MI_CpuCopy8(text, copy, len - 1);
        if ((text_flags & MSG_INSERTING) == 0) {
            MI_CpuFill8(insert_buf, 0, sizeof(insert_buf));
            sprintf(insert_buf, "%s", copy);
        } else {
            sprintf(remaining, "%s", insert);
            MI_CpuFill8(insert_buf, 0, sizeof(insert_buf));
            sprintf(insert_buf, "%s%s", copy, remaining);
        }
    } else {
        if ((text_flags & MSG_INSERTING) == 0) {
            MI_CpuFill8(insert_buf, 0, sizeof(insert_buf));
            sprintf(insert_buf, "%s", text);
        } else {
            sprintf(remaining, "%s", insert);
            MI_CpuFill8(insert_buf, 0, sizeof(insert_buf));
            sprintf(insert_buf, "%s%s", text, remaining);
        }
    }
    /* The plain delete does no harm: a char array has no destructors to run, and both go to the
     * same heap. */
    if (copy)
        delete copy;
    insert = insert_buf;
    text_flags |= MSG_INSERTING;
    advance();
}

/* Decode one token from the inserted string; at its end, go back to the text. Returns the
 * token's byte count, -1 at the end. */
int Msg::insert_token_next()
{
    int token_bytes = font->text_token_decode((unsigned char *)insert, &token, &token_len);

    if (token_bytes != -1) {
        insert += token_bytes;
        return token_bytes;
    }
    text_flags &= ~MSG_INSERTING;
    return token_bytes;
}
