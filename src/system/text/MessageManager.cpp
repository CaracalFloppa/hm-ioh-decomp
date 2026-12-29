/* MessageManager.cpp: the message manager: the language's message bank, the substitution strings,
 * the text lookup by id and the text objects made from it.
 *
 * The class is in system/text/MessageManager.hpp. */
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/os/common/ownerInfo.h>
#include <string.h>
#include <extras.h>

#include "game/game_state/game_state.hpp"
#include "game/items/ItemDataBase.hpp"
#include "game/fishing/FishDataBase.hpp"

#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/game_stat_ids.hpp"

#include "system/text/Msg.hpp"
#include "system/text/MessageManager.hpp"
#include "system/filesystem/resource_bank.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A language's banks: the boy's texts and the girl's (rom/mes/MessageData<language>B / G: the
 * player's gender changes the French, German, Italian and Spanish wording; English has one bank for
 * both). */
#define MESSAGE_BANK_VARIANTS 2

// --------------------
// DATA
// --------------------

/* The message banks, MESSAGE_BANK_VARIANTS to a language: the index is
 * MessageManager::text_variant (in the pair MessageManager::reload_language picks). */
static char *s_message_file_paths[] = {
    "rom/mes/MessageDataUS.bin", "rom/mes/MessageDataUS.bin", "rom/mes/MessageDataFB.bin",
    "rom/mes/MessageDataFG.bin", "rom/mes/MessageDataGB.bin", "rom/mes/MessageDataGG.bin",
    "rom/mes/MessageDataIB.bin", "rom/mes/MessageDataIG.bin", "rom/mes/MessageDataSB.bin",
    "rom/mes/MessageDataSG.bin",
};
/* The text for an id the bank does not hold. */
static char *s_no_message = "No Message@w";
/* An empty substitution string reads as this. */
static char *s_empty_slot = "******";

template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

/* Registers the singleton, opens the default message bank and clears the first
 * substitution string. */
MessageManager::MessageManager()
{
    message_file = 0;
    language_index = 0;
    text_variant = 0;
    message_file = new ("MessageManager.cpp(80)") ResourceBank(s_message_file_paths[0]);
    MI_CpuFill8(slots, 0, sizeof(slots[0]));
}

/* Reopens the message bank for the language and the player's gender. text_load clears
 * language_index before it calls this, so the bank is always the English one. */
void MessageManager::reload_language()
{
    delete message_file;
    message_file = new ("MessageManager.cpp(95)")
        ResourceBank(s_message_file_paths[text_variant + language_index * MESSAGE_BANK_VARIANTS]);
}

/* Releases the text objects and the bank. */
MessageManager::~MessageManager()
{
    release_texts();
    delete message_file;
}

/* Releases every text object. */
void MessageManager::release_texts()
{
    ObjectPool *pool = g_object_manager.pool[POOL_MSG];

    if (pool)
        pool->release_all();
}

/* A text object showing message `id` of bank `bank`. */
Msg *MessageManager::create_msg(int bank, int id, int x, int y, MsgMode mode, u8 color,
                                bool sprites)
{
    char *text = text_load(bank, id);
    Msg *msg = new Msg(text, x, y, mode, color, sprites);

    delete[] text;
    return msg;
}

/* A text object showing `text`. */
Msg *MessageManager::create_text(const char *text, int x, int y, MsgMode mode, u8 color,
                                 bool sprites)
{
    return new Msg(text, x, y, mode, color, sprites);
}

/* Copies message `id` of bank `bank` into `text`. `unused` (the callers' buffer
 * size) is not read. */
void MessageManager::copy_text(int bank, int id, char *text, int unused)
{
    char *src = text_load(bank, id);
    int length = strlen(src);

    MI_CpuCopy8(src, text, length);
    /* BUG: the size is not read, and GameState::rancher_title_format passes a 16-byte name for
     * rancher titles of up to 22 bytes: the title and its 0 run up to seven bytes past it. */
    text[strlen(src)] = 0;
    delete[] src;
}

/* text_load, for the diary. */
char *MessageManager::diary_text_load(MessageBank bank, int id)
{
    return text_load(bank, id);
}

/* Sets substitution string `slot`. */
void MessageManager::slot_set(u8 slot, const char *text)
{
    int length = strlen(text);
    char *dst = slots[slot];

    /* No length check: a string over 31 bytes runs into the next slot (past slot 3, into
     * language_index). */
    MI_CpuCopy8(text, dst, length);
    MI_CpuFill8(dst + length, 0, 1);
    DC_FlushRange(dst, length + 1);
}

/* Substitution string `slot`, or "******" when it is empty. */
char *MessageManager::slot_get(int slot)
{
    if (strcmp(slots[slot], ""))
        return slots[slot];
    return s_empty_slot;
}

/* Sets substitution string `slot` to a number in decimal. It also zeroes a buffer for the
 * full-width form (as MsgTalk::slot_set_int_font does) and never fills it. */
void MessageManager::slot_set_int(int slot, int value)
{
    char wide[INT_WIDE_TEXT_ROOM] = {0};
    char text[INT_TEXT_ROOM] = {0};

    itoa(value, text, 10);
    slot_set(slot, text);
}

/* A message bank subfile: the count, the count + 1 string offsets (the last is the end of the
 * last string), the count message ids, then the strings. */
struct MessageSegmentHeader {
    u16 count;
    u16 offsets[];
};

IOH_CHECK_OFFSET(MessageSegmentHeader, offsets, 2);

/* A heap copy of message `id` of bank subfile `bank`, or "No Message@w". Stores the console's
 * language (owner info) in GameState::language while it is USE_SYSTEM_LANGUAGE (nothing reads it
 * back), and reopens the bank (and the item and fish databases) when the player's gender
 * (STAT_PLAYER_IS_GIRL: the boy's or the girl's texts) changed or language_index is set. */
char *MessageManager::text_load(int bank, int id)
{
    u16 count;
    OSOwnerInfo owner;

    if (GameState::instance()->language == USE_SYSTEM_LANGUAGE) {
        OS_GetOwnerInfo(&owner);
        if (owner.language == OS_LANGUAGE_JAPANESE)
            GameState::instance()->language = 0;
        else
            GameState::instance()->language = owner.language - 1;
    }

    int selectedVariant = GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL);
    if (language_index != 0 || text_variant != selectedVariant) {
        language_index = 0;
        text_variant = selectedVariant;
        reload_language();
        (ItemDataBase::instance())->reload();
        FishDataBase::instance()->reload();
    }

    int size = message_file->size(bank);
    count = 0;
    char *buffer = new ("MessageManager.cpp(324)") char[size];
    message_file->read(bank, size, buffer);

    const MessageSegmentHeader *segment = reinterpret_cast<const MessageSegmentHeader *>(buffer);
    MI_CpuCopy8(&segment->count, &count, sizeof(count));

    u16 *offsets = new ("MessageManager.cpp(328)") u16[count + 1];
    u16 *ids = new ("MessageManager.cpp(329)") u16[count];
    MI_CpuCopy8(segment->offsets, offsets, (count + 1) * sizeof(u16));
    MI_CpuCopy8(&segment->offsets[count + 1], ids, count * sizeof(u16));

    int index;
    /* BUG: the search reads one past ids (index <= count): an id the subfile lacks still matches
     * when the two bytes after the array happen to equal it, and the text then starts at the end
     * of the strings (an empty text, or whatever follows them) instead of s_no_message. */
    for (index = 0; index <= count; ++index) {
        if (ids[index] == id)
            break;
    }

    const char *text;
    if (index >= 0 && index <= count) {
        text = &buffer[sizeof(segment->count) + (count + 1) * sizeof(u16) + count * sizeof(u16) +
                       offsets[index]];
    } else {
        text = s_no_message;
    }

    char *out = new ("MessageManager.cpp(351)") char[strlen(text) + 1];
    MI_CpuCopy8(text, out, strlen(text));
    MI_CpuFill8(out + strlen(text), 0, 1);
    DC_FlushRange(out, strlen(text) + 1);

    delete[] buffer;
    delete[] offsets;
    delete[] ids;
    return out;
}
