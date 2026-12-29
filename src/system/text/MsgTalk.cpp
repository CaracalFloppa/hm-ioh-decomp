/* MsgTalk.cpp: the talk box, class MsgTalk: the message, its window, the two speakers and the
 * list of choices, and what the script's text commands call (show a message, set choices, fill a
 * substitution slot, place a speaker). */
#include "system/text/MsgTalk.hpp"

#include <string.h>
#include <extras.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/input/input.hpp"
#include "system/sound/sound.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"
#include "system/text/MsgSelect.hpp"

// --------------------
// CONSTANTS
// --------------------

#define CHOICE_TEXT_SIZE 48 /* append_choice's copy of a choice's text */

// --------------------
// TYPES
// --------------------

/* Where the choice list opens: set_choices (up to six) and show_message_choices (up to four). */
struct ChoiceLayout {
    s16 x;
    s16 y;
    s32 count;
};

// --------------------
// DATA
// --------------------

static ChoiceLayout s_choice_layouts[] = {
    {0x80, 0x60, 6},
    {0x80, 0x80, 4},
};

// --------------------
// FUNCTIONS
// --------------------

MsgTalk::MsgTalk() : msg(0), window(0), choices(0), depth(0), talk_flags(0)
{
    window = new ("MsgTalk.cpp(67)") TextWindow(128, 32);
    choices = new ("MsgTalk.cpp(68)") MsgSelect;
    characters[0] = new ("MsgTalk.cpp(70)") MsgCharacter(0, depth);
    characters[1] = new ("MsgTalk.cpp(71)") MsgCharacter(1, depth);
    set_depth(10);
    talk_flags = MSG_TALK_BUILT;
}

MsgTalk::~MsgTalk()
{
    int i;

    finish();
    for (i = 0; i < ARRAY_COUNT(characters); i++) {
        if (characters[i] != 0)
            characters[i]->stop();
        if (characters[i] != 0)
            delete characters[i];
    }
    window->release();
    delete window;
    choices->clear_items();
    delete choices;
    talk_flags = 0;
}

void MsgTalk::create()
{
    window = new ("MsgTalk.cpp(112)") TextWindow(128, 32);
    choices = new ("MsgTalk.cpp(113)") MsgSelect;
    characters[0] = new ("MsgTalk.cpp(115)") MsgCharacter(0, depth);
    characters[1] = new ("MsgTalk.cpp(116)") MsgCharacter(1, depth);
    set_depth(10);
    talk_flags = MSG_TALK_BUILT;
}

void MsgTalk::destroy()
{
    int i;

    finish();
    for (i = 0; i < ARRAY_COUNT(characters); i++) {
        if (characters[i] != 0)
            characters[i]->stop();
        if (characters[i] != 0)
            delete characters[i];
    }
    window->release();
    delete window;
    choices->clear_items();
    delete choices;
    talk_flags = 0;
}

void MsgTalk::stop()
{
    window->tail_side_set(-1);
    for (int i = 0; i < ARRAY_COUNT(characters); i++)
        characters[i]->stop();
}

void MsgTalk::finish()
{
    if (talk_flags == 0)
        return;
    if (msg != 0) {
        msg->release = 1;
        msg = 0;
    }
    choices->clear_items();
    talk_flags = MSG_TALK_BUILT;
}

void MsgTalk::update()
{
    if ((talk_flags & MSG_TALK_ACTIVE) == 0)
        return;

    if ((talk_flags & (MSG_TALK_CHOICES | MSG_TALK_MESSAGE_CHOICES)) != 0) {
        if (choices->is_finished())
            talk_flags |= MSG_TALK_FINISHED;
    } else {
        if (msg->is_finished())
            talk_flags |= MSG_TALK_FINISHED;
    }

    if ((talk_flags & MSG_TALK_CHOICES) == 0 && !msg->is_finished()) {
        /* A touch, or A/B/X/Y or the D-pad, hurries the text. */
        if ((g_touch_flags & TOUCH_PRESSED) != 0 ||
            (g_keys_pressed & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y |
                               PAD_PLUS_KEY_MASK)) != 0) {
            if (msg->is_waiting()) {
                sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
                msg->set_waiting(0);
            } else {
                msg->fast_forward();
            }
        }
        window->skip_arrow_visible_set(msg->is_waiting());
    }

    if ((talk_flags & (MSG_TALK_CHOICES | MSG_TALK_MESSAGE_CHOICES)) == 0) {
        for (int i = 0; i < ARRAY_COUNT(characters); i++)
            characters[i]->draw();
    }

    window->draw();

    if ((talk_flags & MSG_TALK_CHOICES) == 0) {
        if ((talk_flags & MSG_TALK_MESSAGE_CHOICES) == 0)
            return;
        if (!msg->is_finished())
            return;
    }
    choices->run();
}

bool MsgTalk::is_finished()
{
    return (talk_flags & MSG_TALK_FINISHED);
}

bool MsgTalk::is_active()
{
    return (talk_flags & MSG_TALK_ACTIVE);
}

void MsgTalk::set_depth(int z)
{
    depth = z;
    window->set_depth(z);
    choices->set_depth(z + 2);
    for (int i = 0; i < ARRAY_COUNT(characters); i++)
        characters[i]->set_depth(z);
}

void MsgTalk::show_message_typed(int bank, int id)
{
    show_message(bank, id, MSG_MODE_TYPED);
}

void MsgTalk::show_message_typed_slow(int bank, int id)
{
    show_message(bank, id, MSG_MODE_TYPED_SLOW);
}

void MsgTalk::show_message_typed_fast(int bank, int id)
{
    show_message(bank, id, MSG_MODE_TYPED_FAST);
}

void MsgTalk::show_message_instant(int bank, int id)
{
    show_message(bank, id, MSG_MODE_INSTANT);
}

void MsgTalk::show_window()
{
    window->frame_visible(1);
}

void MsgTalk::set_choices(int bank, int choice_1, int choice_2, int choice_3, int choice_4,
                          int choice_5, int choice_6)
{
    choices->reset();
    if (choice_1 != -1)
        append_choice(bank, choice_1);
    if (choice_2 != -1)
        append_choice(bank, choice_2);
    if (choice_3 != -1)
        append_choice(bank, choice_3);
    if (choice_4 != -1)
        append_choice(bank, choice_4);
    if (choice_5 != -1)
        append_choice(bank, choice_5);
    if (choice_6 != -1)
        append_choice(bank, choice_6);
    choices->layout(s_choice_layouts[0].x, s_choice_layouts[0].y, s_choice_layouts[0].count);
    talk_flags |= (MSG_TALK_ACTIVE | MSG_TALK_CHOICES);
    window->frame_visible(0);
    window->tail_visible(0);
}

void MsgTalk::show_string(const char *text)
{
    delete msg;
    msg = MessageManager::instance()->create_text(text, 8, 8, MSG_MODE_INSTANT, FONT_WINDOW, 1);
    msg->set_depth((u8)(depth + 2));
    window->frame_visible(1);
    talk_flags |= MSG_TALK_CHOICES;
}

void MsgTalk::show_message_choices(int msg_bank, int msg_id, MsgMode mode, int bank, int choice_1,
                                   int choice_2, int choice_3, int choice_4)
{
    show_message(msg_bank, msg_id, mode);
    choices->reset();
    if (choice_1 != -1)
        append_choice(bank, choice_1);
    if (choice_2 != -1)
        append_choice(bank, choice_2);
    if (choice_3 != -1)
        append_choice(bank, choice_3);
    if (choice_4 != -1)
        append_choice(bank, choice_4);
    choices->layout(s_choice_layouts[1].x, s_choice_layouts[1].y, s_choice_layouts[1].count);
    window->tail_visible(0);
    talk_flags |= (MSG_TALK_ACTIVE | MSG_TALK_MESSAGE_CHOICES);
}

int MsgTalk::choice_cursor_get()
{
    return choices->cursor_get();
}

void MsgTalk::slot_set_from_id(int slot, int bank, int id)
{
    char text[48];

    /* copy_text ignores the size: a message over 47 bytes overruns text, and one over 31 bytes
     * overruns the slot. */
    MessageManager::instance()->copy_text(bank, id, text, sizeof(text));
    MessageManager::instance()->slot_set(slot, text);
}

void MsgTalk::slot_set_from_string(int slot, const char *text)
{
    MessageManager::instance()->slot_set(slot, text);
}

/* Builds the full-width (Shift-JIS) form of the number too, but the slot gets the ASCII one. */
void MsgTalk::slot_set_int_font(int slot, int value)
{
    char wide[INT_WIDE_TEXT_ROOM] = {0};
    char text[INT_TEXT_ROOM] = {0};

    itoa(value, text, 10);
    char *w = wide;
    for (u32 i = 0; i < strlen(text); i++) {
        if (text[i] == '-') {
            __memcpy(w, SJIS_MINUS_TEXT, sizeof SJIS_MINUS_TEXT);
        } else {
            w[0] = SJIS_LEAD(SJIS_DIGIT_ZERO);
            w[1] = text[i] + SJIS_TRAIL(SJIS_DIGIT_ZERO) - '0';
        }
        w += 2;
    }
    MessageManager::instance()->slot_set(slot, text);
}

void MsgTalk::slot_set_int(int slot, int value)
{
    char text[INT_TEXT_ROOM];

    itoa(value, text, 10);
    MessageManager::instance()->slot_set(slot, text);
}

/* The speaker on `side`: the face of inhabitant `face_id` (0xFF none) with `expression` and the
 * name of inhabitant `name_id`. */
void MsgTalk::character_place(int side, NpcId face_id, NpcId name_id, int expression)
{
    characters[side]->place(face_id, name_id, expression);
}

void MsgTalk::character_face_show(int side, NpcId face_id, int expression)
{
    characters[side]->face_show(face_id, expression);
}

void MsgTalk::character_expression_set(int side, int expression)
{
    characters[side]->expression_set(expression);
}

void MsgTalk::character_name_set(int side, NpcId name_id)
{
    characters[side]->name_set(name_id);
}

void MsgTalk::tail_side_set(int side, bool on)
{
    window->tail_side_set(!on ? -1 : side);
}

/* Every show_message_* and show_message_choices: the message in the window, with a sound for
 * each glyph. */
void MsgTalk::show_message(int bank, int id, MsgMode mode)
{
    delete msg;
    msg = MessageManager::instance()->create_msg(bank, id, 8, 8, mode, 0, 1);
    msg->set_depth((u8)(depth + 2));
    msg->set_sound(1);
    window->frame_visible(1);
    window->tail_visible(1);
    talk_flags = MSG_TALK_ACTIVE;
}

void MsgTalk::append_choice(int bank, int id)
{
    char text[CHOICE_TEXT_SIZE] = {0};

    MessageManager::instance()->copy_text(bank, id, text, sizeof(text));
    choices->append(text, strlen(text));
}
