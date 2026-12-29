/* The message manager: the one object that reads message text from the language's message bank
 * (rom/mes/MessageData*.bin, a ResourceBank), keeps the four substitution strings the text's insert
 * codes read, and makes the text objects (Msg) for a message id. Callers reach it through
 * MessageManager::instance(). */
#ifndef IOH_MESSAGEMANAGER_HPP
#define IOH_MESSAGEMANAGER_HPP

#include "common/message_ids.hpp"
#include "common/singleton.h"
#include "common/types.h"

#include "system/text/Msg.hpp"
#include "system/text/sjis.hpp"

/* The callers' buffers for a number's decimal text (itoa, then create_text or slot_set): a 32-bit
 * number's most decimal digits; those and the 0 (money or a price, never negative); a sign, those
 * and the 0; slot_set_int's room to spare for any number, and for its full-width (2-byte) form. */
#define INT_TEXT_DIGITS 10
#define UINT_TEXT_SIZE (INT_TEXT_DIGITS + 1)
#define INT_TEXT_SIZE (INT_TEXT_DIGITS + 2)
#define INT_TEXT_ROOM 24
#define INT_WIDE_TEXT_ROOM (INT_TEXT_ROOM * SJIS_CHAR_BYTES)

struct ResourceBank;

struct Msg;

struct MessageManager : Singleton<MessageManager> {
    MessageManager();
    virtual ~MessageManager();

    void reload_language();
    static void release_texts();
    Msg *create_msg(int bank, int id, int x, int y, MsgMode mode, u8 color, bool sprites);
    Msg *create_text(const char *text, int x, int y, MsgMode mode, u8 color, bool sprites);
    void copy_text(int bank, int id, char *text, int unused);
    char *diary_text_load(MessageBank bank, int id);
    void slot_set(u8 slot, const char *text);
    char *slot_get(int slot);
    void slot_set_int(int slot, int value);
    char *text_load(int bank, int id); /* a heap copy of message `id`; the caller frees it */

    ResourceBank *message_file; /* the language's message bank */
    char slots[4][0x20];        /* substitution strings (slot_set / slot_get) */
    /* The language's pair of banks. Nonzero makes text_load reopen the bank, but it is cleared
     * before it is used as the index, so only the English pair is ever opened. */
    s32 language_index;
    s32 text_variant; /* the open bank's texts: STAT_PLAYER_IS_GIRL, 0 the boy's, 1 the girl's */
};

IOH_CHECK_OFFSET(MessageManager, message_file, 0x04);
IOH_CHECK_OFFSET(MessageManager, slots, 0x08);
IOH_CHECK_OFFSET(MessageManager, language_index, 0x88);
IOH_CHECK_OFFSET(MessageManager, text_variant, 0x8C);
IOH_CHECK_SIZE(MessageManager, 0x90);

#endif
