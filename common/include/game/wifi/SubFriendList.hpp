/* SubFriendList.hpp: the upper screen of the Wi-Fi mode's friend list.
 *
 * FriendList creates and deletes it; FriendList::update calls friend_show when the selection
 * changes. The screen shows the player's own friend code, and for the selected friend its name,
 * ranch, face and two-digit list number, over a diagonally scrolling background. */
#ifndef IOH_SUBFRIENDLIST_HPP
#define IOH_SUBFRIENDLIST_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;
struct Msg;

struct SubFriendList : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubFriendList();
    virtual ~SubFriendList();
    virtual bool update(); /* scrolls BG3 */
    virtual void render(); /* the list number */
    virtual void vblank(); /* BG3 offset, the BG uploads */

    void digits_load();
    void number_draw();
    void friend_show(int index); /* FriendList::update */
    void code_text_build(int index);

    struct GameState *game_state; /* GameState::instance() */
    u16 bg3_hofs;                 /* both count down a step a frame */
    u16 bg3_vofs;
    u8 changed;          /* friend_show drew a friend */
    u8 *gfx;             /* rom/console/SubFriendList_Eng.bin, loaded whole */
    XbbTable *gfx_table; /* the .bin's XBB table */
    /* SubVChatRoom's message line (the sibling screen: the same slot, deleted the same way, `if`
     * first); the friend list never creates one. */
    Msg *message_text;
    ObjectNode *unk_4C;  /* deleted by the destructor, never set */
    u8 unk_50[4];        /* no code touches these bytes */
    ObjStream digits[2]; /* the list number's tens and units */
    s32 shown_friend;    /* roster index of the friend shown, -1 none */
    u8 unk_C8[0x41];     /* cleared by the constructor */
    char own_code[25];   /* the player's friend code (two-byte digits) */
    char friend_code[25];
    s32 number; /* the shown friend's list number */
};

IOH_CHECK_OFFSET(SubFriendList, game_state, 0x34);
IOH_CHECK_OFFSET(SubFriendList, bg3_hofs, 0x38);
IOH_CHECK_OFFSET(SubFriendList, changed, 0x3C);
IOH_CHECK_OFFSET(SubFriendList, gfx, 0x40);
IOH_CHECK_OFFSET(SubFriendList, digits, 0x54);
IOH_CHECK_OFFSET(SubFriendList, shown_friend, 0xC4);
IOH_CHECK_OFFSET(SubFriendList, own_code, 0x109);
IOH_CHECK_OFFSET(SubFriendList, friend_code, 0x122);
IOH_CHECK_OFFSET(SubFriendList, number, 0x13C);
IOH_CHECK_SIZE(SubFriendList, 0x140);

#endif /* IOH_SUBFRIENDLIST_HPP */
