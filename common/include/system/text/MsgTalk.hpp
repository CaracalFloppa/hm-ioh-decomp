/* MsgTalk: the talk box: the message, its window, the two speakers and the list of choices. The
 * script's text commands fill it and update runs it each frame. */
#ifndef IOH_MSGTALK_HPP
#define IOH_MSGTALK_HPP

#include "common/types.h"

#include "system/text/Msg.hpp"
#include "system/text/MsgCharacter.hpp"
#include "system/text/text_window.hpp"

struct Msg;
struct MsgSelect;

/* MsgTalk::talk_flags' bits. */
enum MsgTalkFlag {
    /* the window, speakers and choices exist, nothing is up (create, finish) */
    MSG_TALK_BUILT = 0x01,
    MSG_TALK_ACTIVE = 0x02,   /* a message or the choices are up (is_active) */
    MSG_TALK_FINISHED = 0x04, /* the message ended, or the choices were chosen (is_finished) */
    /* the choices alone (set_choices) or a plain string (show_string): no speakers, no
     * hurrying; finished when the choices are */
    MSG_TALK_CHOICES = 0x08,
    /* a message with choices after it (show_message_choices): the choices open once the message
     * ends. No speakers and no tail */
    MSG_TALK_MESSAGE_CHOICES = 0x10,
};

/* MsgTalk::choice_cursor_get after a yes / no choice (MSG_CHOICE_YES, MSG_CHOICE_NO in that
 * order). */
enum ChoicePicked {
    CHOICE_PICKED_YES,
    CHOICE_PICKED_NO,
};

struct MsgTalk {
    MsgTalk();
    virtual ~MsgTalk();

    /* The parts again, as the constructor and the destructor do: a script's full map reload
     * (SCRIPT_CMD_MAP_FULL_RELOAD) destroys them before it changes the map and creates them on
     * the new one. */
    void create();
    void destroy();
    void stop();
    void finish();
    void update();
    bool is_finished();
    bool is_active();
    void set_depth(int z);
    /* `bank` is a MessageBank, `id` a message of that bank. */
    void show_message_typed(int bank, int id);
    void show_message_typed_slow(int bank, int id);
    void show_message_typed_fast(int bank, int id);
    void show_message_instant(int bank, int id);
    void show_window();
    void set_choices(int bank, int choice_1, int choice_2, int choice_3, int choice_4, int choice_5,
                     int choice_6);
    void show_string(const char *text);
    void show_message_choices(int msg_bank, int msg_id, MsgMode mode, int bank, int choice_1,
                              int choice_2, int choice_3, int choice_4);
    /* the picked choice, from 0 in show_message_choices' order (ChoicePicked) */
    int choice_cursor_get();
    void slot_set_from_id(int slot, int bank, int id);
    void slot_set_from_string(int slot, const char *text);

    void slot_set_int_font(int slot, int value); /* the slot gets ASCII digits, as slot_set_int */

    void slot_set_int(int slot, int value);
    void character_place(int side, NpcId face_id, NpcId name_id, int expression);
    void character_face_show(int side, NpcId face_id, int expression);
    void character_expression_set(int side, int expression);
    void character_name_set(int side, NpcId name_id);
    void tail_side_set(int side, bool on); /* the tail on `side`, or none when `on` is false */
    void show_message(int bank, int id, MsgMode mode);
    void append_choice(int bank, int id);

    Msg *msg;
    TextWindow *window;
    MsgSelect *choices;
    MsgCharacter *characters[2]; /* the left speaker, the right one */
    u8 depth;      /* the depth: the window's parts, the faces; +2 the text and choices */
    u8 talk_flags; /* MsgTalkFlag bits */
};

IOH_CHECK_OFFSET(MsgTalk, msg, 0x04);
IOH_CHECK_OFFSET(MsgTalk, window, 0x08);
IOH_CHECK_OFFSET(MsgTalk, choices, 0x0C);
IOH_CHECK_OFFSET(MsgTalk, characters, 0x10);
IOH_CHECK_OFFSET(MsgTalk, depth, 0x18);
IOH_CHECK_OFFSET(MsgTalk, talk_flags, 0x19);
IOH_CHECK_SIZE(MsgTalk, 0x1C);

#endif
