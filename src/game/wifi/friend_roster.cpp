/* friend_roster.cpp: the Wi-Fi friend roster. The class is FriendRoster
 * (game/wifi/friend_roster.hpp), a Singleton<FriendRoster>: its constructor and destructors, then
 * the record members, then the template's instances. */
#include "game/wifi/friend_roster.hpp"

#include <nitro/mi/memory.h>
#include <stdio.h>
#include <string.h>

#include "system/save/save_data.hpp"

// --------------------
// DATA
// --------------------

/* The Singleton instance pointer this file uses, FriendRoster's. */
template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

FriendRoster::FriendRoster()
{
    clear();
}

FriendRoster::~FriendRoster()
{
}

/* Clear the saved block and the own name. */
void FriendRoster::clear()
{
    MI_CpuFill8(&user_data, 0, FRIEND_ROSTER_SAVE_SIZE);
    MI_CpuFill8(own_name, 0, FRIEND_ROSTER_NAME_SIZE);
}

/* Load the saved block. */
void FriendRoster::restore(const u8 *src)
{
    MI_CpuCopy8(src, &user_data, FRIEND_ROSTER_SAVE_SIZE);
}

DWCUserData *FriendRoster::save_block()
{
    return &user_data;
}

/* Create the DWC account for the game's DWC game code. */
void FriendRoster::user_data_create()
{
    DWC_CreateUserData(&user_data, 'ABJE');
    user_data_created = 1;
}

/* Load a save slot and report its account: -1 on a load or account error, 1 when the
 * profile still has to be created, 0 when it exists. */
int FriendRoster::profile_check(int slot)
{
    int result;

    if (save_wifi_page_load(slot) == SAVE_LOAD_OK && DWC_CheckUserData(&user_data) != 0)
        result = DWC_CheckHasProfile(&user_data) == 0;
    else
        result = -1;
    return result;
}

/* The player's own friend code as text; 0 while the account has none. */
bool FriendRoster::own_code_text(char *text)
{
    u64 key = DWC_CreateFriendKey(&user_data);
    if (key == 0)
        return false;
    if (text != 0)
        sprintf(text, "%012llu", key);
    return true;
}

/* The account's exchange token; 0 while the account fails its check. */
bool FriendRoster::exchange_token(DWCFriendData *token)
{
    if (DWC_CheckUserData(&user_data) == 0)
        return false;
    DWC_CreateExchangeToken(&user_data, token);
    return true;
}

/* Add a friend from a typed friend code; the slot, or -1. */
int FriendRoster::friend_add_code(const char *text)
{
    DWCFriendData token;
    u64 key = DWC_StringToFriendKey(text);
    DWC_CreateFriendKeyToken(&token, key);
    return friend_insert(&token);
}

/* Store a token in a free slot; the slot index, or -1. */
int FriendRoster::friend_insert(const DWCFriendData *token)
{
    int index;

    index = friend_slot_find(token);
    if (index != -1)
        friend_slot_store(index, token);
    return index;
}

/* Clear the buddy flag of every used slot. */
void FriendRoster::buddy_flags_clear()
{
    int i;

    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
        if (DWC_IsValidFriendData(&friends[i]) != 0)
            DWC_ClearBuddyFlagFriendData(&friends[i]);
    }
}

/* Check a friend code typed by the player: the slot it would take, or a FriendRegisterError.
 * Nothing is stored. */
int FriendRoster::friend_code_check(const char *text)
{
    DWCFriendData token;
    char own[DWC_ACC_FRIENDKEY_STRING_BUFSIZE];
    u64 key;
    int result;

    if (own_code_text(own)) {
        if (memcmp(text, own, DWC_ACC_FRIENDKEY_STRING_LENGTH) == 0)
            return FRIEND_REGISTER_OWN_CODE;
    }
    key = DWC_StringToFriendKey(text);
    if (DWC_CheckFriendKey(&user_data, key) != 0) {
        key = DWC_StringToFriendKey(text);
        DWC_CreateFriendKeyToken(&token, key);
        result = friend_slot_find(&token);
        if (result < 0)
            return FRIEND_REGISTER_LISTED;
        return result;
    }
    return FRIEND_REGISTER_INVALID;
}

/* The first free slot for a token; -1 when the token is listed already or the table is
 * full. */
int FriendRoster::friend_slot_find(const DWCFriendData *token)
{
    int i;
    int result;

    result = -1;
    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
        if (DWC_IsValidFriendData(&friends[i]) != 0) {
            if (DWC_IsEqualFriendData(token, &friends[i]) != 0)
                return -1;
        } else if (result == -1) {
            result = i;
        }
    }
    return result;
}

DWCUserData *FriendRoster::user_data_get()
{
    return &user_data;
}

/* The number of used slots. */
int FriendRoster::friend_count()
{
    int i;
    int used;

    used = 0;
    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
        if (DWC_IsValidFriendData(&friends[i]) != 0)
            used++;
    }
    return used;
}

DWCFriendData *FriendRoster::friend_data_at(int index)
{
    return &friends[index];
}

/* A slot's friend code as text; 0 while the slot holds none. */
bool FriendRoster::friend_code_text(int index, char *text)
{
    u64 key = DWC_GetFriendKey(&friends[index]);
    if (key == 0)
        return false;
    if (text != 0)
        sprintf(text, "%012llu", key);
    return true;
}

char *FriendRoster::friend_name_at(int index)
{
    return friend_name[index];
}

char *FriendRoster::friend_ranch_name_at(int index)
{
    return friend_ranch_name[index];
}

/* Store a token in a slot and number it last. */
void FriendRoster::friend_slot_store(int index, const DWCFriendData *token)
{
    memcpy(&friends[index], token, sizeof(DWCFriendData));
    renumber(index, TRUE);
}

void FriendRoster::friend_name_set(int index, const char *name)
{
    char *stored;
    int i;

    stored = friend_name[index];
    for (i = 0; i < FRIEND_ROSTER_NAME_SIZE; i++)
        stored[i] = *name++;
}

void FriendRoster::friend_ranch_name_set(int index, const char *name)
{
    char *stored;
    int i;

    stored = friend_ranch_name[index];
    for (i = 0; i < FRIEND_ROSTER_NAME_SIZE; i++)
        stored[i] = *name++;
}

/* Remove a friend: names, flags and token, renumbering the rest. */
void FriendRoster::friend_clear(int index)
{
    int i;
    char *name;
    char *ranch_name;
    int j;

    name = friend_name[index];
    for (i = 0; i < FRIEND_ROSTER_NAME_SIZE; i++)
        name[i] = 0;
    ranch_name = friend_ranch_name[index];
    for (j = 0; j < FRIEND_ROSTER_NAME_SIZE; j++)
        ranch_name[j] = 0;
    friend_flags[index] = 0;
    renumber(index, FALSE);
    MI_CpuFill8(&friends[index], 0, sizeof(DWCFriendData));
}

void FriendRoster::own_name_set(const char *name)
{
    MI_CpuFill8(own_name, 0, FRIEND_ROSTER_NAME_SIZE);
    MI_CpuCopy8(name, own_name, strlen(name));
}

char *FriendRoster::own_name_get()
{
    return own_name;
}

void FriendRoster::friend_face_set(int index, u32 face)
{
    u32 *flags;
    u32 old;

    flags = friend_flags;
    old = flags[index];
    flags[index] = (old & ~FRIEND_ROSTER_FACE_MASK) | (face & FRIEND_ROSTER_FACE_MASK);
}

u32 FriendRoster::friend_face_get(int index)
{
    return friend_flags[index] & FRIEND_ROSTER_FACE_MASK;
}

/* A friend's list number (1..). */
int FriendRoster::friend_number_get(int index)
{
    return (u8)((friend_flags[index] & FRIEND_ROSTER_NUMBER_MASK) >> FRIEND_ROSTER_NUMBER_SHIFT);
}

/* Renumber the friend list 1, 2, ... in the old order after slot `index` was added (`added` TRUE)
 * or removed. A removed slot loses its number first. Other friends without a number go after the
 * highest one, and an added slot after them. */
void FriendRoster::renumber(int index, bool added)
{
    u32 min;
    u32 next;
    int k;
    DWCFriendData *fresh;
    int next_number;
    int best;
    u32 max;
    u32 bits;
    int i;
    int j;
    DWCFriendData *scan;
    u32 number;
    DWCFriendData *friend_data;

    max = 0;
    if (!added && index >= 0 && index < FRIEND_ROSTER_FRIENDS)
        friend_flags[index] &= ~FRIEND_ROSTER_NUMBER_MASK;
    friend_data = friends;
    for (i = 0; i < FRIEND_ROSTER_FRIENDS; i++) {
        if (DWC_IsValidFriendData(friend_data) != 0) {
            number = (friend_flags[i] & FRIEND_ROSTER_NUMBER_MASK) >> FRIEND_ROSTER_NUMBER_SHIFT;
            if (max < number)
                max = number;
        }
        friend_data++;
    }
    next = max + 1;
    fresh = friends;
    bits = next << FRIEND_ROSTER_NUMBER_SHIFT;
    for (k = 0; k < FRIEND_ROSTER_FRIENDS; k++) {
        if (k != index && DWC_IsValidFriendData(fresh) != 0) {
            number = (friend_flags[k] & FRIEND_ROSTER_NUMBER_MASK) >> FRIEND_ROSTER_NUMBER_SHIFT;
            if (number == 0) {
                friend_flags[k] |= bits;
                bits += 1 << FRIEND_ROSTER_NUMBER_SHIFT;
                next++;
            }
        }
        fresh++;
    }
    if (added)
        friend_flags[index] |= next << FRIEND_ROSTER_NUMBER_SHIFT;
    for (next_number = 0; next_number < FRIEND_ROSTER_FRIENDS;) {
        u32 want = next_number + 1;
        min = 99;
        scan = friends;
        for (j = 0; j < FRIEND_ROSTER_FRIENDS; j++) {
            if (DWC_IsValidFriendData(scan) != 0) {
                number =
                    (friend_flags[j] & FRIEND_ROSTER_NUMBER_MASK) >> FRIEND_ROSTER_NUMBER_SHIFT;
                if (want <= number && number < min) {
                    min = number;
                    best = j;
                }
            }
            scan++;
        }
        if (min == 99)
            return;
        next_number++;
        friend_flags[best] = (friend_flags[best] & ~FRIEND_ROSTER_NUMBER_MASK) |
                             (want << FRIEND_ROSTER_NUMBER_SHIFT);
    }
}
