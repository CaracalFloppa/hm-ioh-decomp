/* friend_roster.hpp: the Wi-Fi friend roster, FriendRoster::instance().
 *
 * It holds the player's DWC account, the DWC friend table, each friend's name, ranch name and
 * flag word, and the player's own name. The save keeps FRIEND_ROSTER_SAVE_SIZE bytes of it, from
 * user_data on (save_block / restore); docs/systems/wifi.md. */
#ifndef IOH_FRIEND_ROSTER_H
#define IOH_FRIEND_ROSTER_H

#include <nitro/types.h>
#include <base/dwc_account.h>

#include "common/singleton.h"
#include "common/types.h"

#define FRIEND_ROSTER_FRIENDS 30
#define FRIEND_ROSTER_NAME_SIZE 13
/* A friend's face (friend_face_set / _get; SubFriendList's face pictures): unknown until the
 * friend's status string says "ma" or "fe" (ChatLobby::friend_poll). */
enum FriendFace {
    FRIEND_FACE_UNKNOWN,
    FRIEND_FACE_MALE,
    FRIEND_FACE_FEMALE,
    FRIEND_FACE_COUNT,
};

/* A friend_flags word: the face (friend_face_*) in bits 0-1, the list number (renumber) in bits
 * 4-11. */
#define FRIEND_ROSTER_FACE_MASK 0x3
#define FRIEND_ROSTER_NUMBER_MASK 0xFF0
#define FRIEND_ROSTER_NUMBER_SHIFT 4
/* The saved block: user_data up to own_name. */
#define FRIEND_ROSTER_SAVE_SIZE 0x540

/* FriendRoster::friend_code_check's errors (a result >= 0 is the slot the friend would take). */
enum FriendRegisterError {
    FRIEND_REGISTER_OWN_CODE = -3, /* the player's own friend code */
    FRIEND_REGISTER_LISTED = -2,   /* listed already, or no slot is free */
    FRIEND_REGISTER_INVALID = -1,  /* not a valid friend code */
};

struct FriendRoster : Singleton<FriendRoster> {
    FriendRoster(); /* clears the record */
    virtual ~FriendRoster();

    void clear();
    /* the saved block from the Wi-Fi page (SaveWifiPage::friend_roster) */
    void restore(const u8 *src);
    /* the saved block's start: save_data.cpp copies FRIEND_ROSTER_SAVE_SIZE bytes */
    DWCUserData *save_block();
    void user_data_create();
    int profile_check(int slot);
    bool own_code_text(char *text);
    bool exchange_token(DWCFriendData *token);
    int friend_add_code(const char *text);
    int friend_insert(const DWCFriendData *token);
    void buddy_flags_clear();
    int friend_code_check(const char *text); /* the slot it would take, or a FriendRegisterError */
    int friend_slot_find(const DWCFriendData *token);
    DWCUserData *user_data_get(); /* the account, for the DWC calls (same field as save_block) */
    int friend_count();
    DWCFriendData *friend_data_at(int index);
    bool friend_code_text(int index, char *text);
    char *friend_name_at(int index);
    char *friend_ranch_name_at(int index);
    void friend_slot_store(int index, const DWCFriendData *token);
    void friend_name_set(int index, const char *name);
    void friend_ranch_name_set(int index, const char *name);
    void friend_clear(int index);
    void own_name_set(const char *name);
    char *own_name_get();
    void friend_face_set(int index, u32 face);
    u32 friend_face_get(int index);
    int friend_number_get(int index);
    void renumber(int index, bool added);

    u8 unk_04[0x1C];                              /* never read by the game */
    DWCUserData user_data;                        /* the player's DWC account */
    DWCFriendData friends[FRIEND_ROSTER_FRIENDS]; /* the DWC friend table */
    char friend_name[FRIEND_ROSTER_FRIENDS][FRIEND_ROSTER_NAME_SIZE];
    char friend_ranch_name[FRIEND_ROSTER_FRIENDS][FRIEND_ROSTER_NAME_SIZE];
    u8 user_data_created;                    /* set right after DWC_CreateUserData */
    u32 friend_flags[FRIEND_ROSTER_FRIENDS]; /* the face and the list number */
    u8 unk_550[0x10];                        /* never read by the game */
    char own_name[FRIEND_ROSTER_NAME_SIZE];
    u8 unk_56D[0xF]; /* never read */
};
IOH_CHECK_OFFSET(FriendRoster, user_data, 0x020);
IOH_CHECK_OFFSET(FriendRoster, friends, 0x060);
IOH_CHECK_OFFSET(FriendRoster, friend_name, 0x1C8);
IOH_CHECK_OFFSET(FriendRoster, friend_ranch_name, 0x34E);
IOH_CHECK_OFFSET(FriendRoster, user_data_created, 0x4D4);
IOH_CHECK_OFFSET(FriendRoster, friend_flags, 0x4D8);
IOH_CHECK_OFFSET(FriendRoster, own_name, 0x560);
IOH_CHECK_SIZE(FriendRoster, 0x57C);

#endif
