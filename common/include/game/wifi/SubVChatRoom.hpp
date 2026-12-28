/* SubVChatRoom.hpp: the upper screen of the Wi-Fi mode.
 *
 * The WifiGame scene creates it and drives it: the background (bg_set), the antenna
 * (antenna_set), the voice chat's members (voice_chat_set: their names and a Harvest Sprite
 * each) and a message line (message_set / message_clear). */
#ifndef IOH_SUBVCHATROOM_HPP
#define IOH_SUBVCHATROOM_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;
struct Msg;

/* The upper screen's BG3 backgrounds (SubVChatRoom::bg_set): the Wi-Fi mode's own, the voice chat's
 * (unused), and one per RankingDisp column (RankingColumn), from SUB_VCHAT_BG_RANKING on. */
enum SubVChatRoomBg {
    SUB_VCHAT_BG_COMMON,     /* com_up_bg */
    SUB_VCHAT_BG_VOICE_CHAT, /* voice_chat_up_bg */
    SUB_VCHAT_BG_RANKING,    /* ranking_up_bg00 .. 03 */
    SUB_VCHAT_BG_COUNT = SUB_VCHAT_BG_RANKING + 4,
};

/* The members are polled every VCHAT_POLL_FRAMES frames (SubVChatRoom::update), the next member's
 * name shown each time. */
#define VCHAT_POLL_FRAMES 16

/* A member's name as the room shows it: its first six characters, one glyph each, member n's from
 * glyph VCHAT_NAME_GLYPHS_FIRST + n * VCHAT_NAME_CHARS (SubVChatRoom::name_show). */
#define VCHAT_NAME_CHARS 6
#define VCHAT_NAME_GLYPHS_FIRST 0x48
/* The antenna sheet's columns: its animation is column + row * VCHAT_ANTENNA_COLUMNS. */
#define VCHAT_ANTENNA_COLUMNS 4

#define SUB_VCHAT_MESSAGE_MAX 161 /* the longest message line */

/* SubVChatRoom::sprites: the antenna, then each member's Harvest Sprite. */
enum SubVChatRoomSprite {
    SUB_VCHAT_SPRITE_ANTENNA,
    SUB_VCHAT_SPRITE_MEMBERS,
    SUB_VCHAT_SPRITE_COUNT = SUB_VCHAT_SPRITE_MEMBERS + 4,
};

struct SubVChatRoom : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubVChatRoom();
    virtual ~SubVChatRoom();
    virtual bool update();
    virtual void render();
    virtual void vblank();

    void sprites_load();
    void sprites_draw();
    void bg_set(unsigned int index); /* SubVChatRoomBg */
    void antenna_set(bool shown, int row, int column);
    void voice_chat_set(bool on);
    void message_visible_set(bool on);
    void message_set(const char *text); /* WifiGame */
    void message_clear();               /* WifiGame */
    void names_refresh();
    bool name_show(int member);

    struct GameState *game_state; /* GameState::instance() */
    u16 bg3_hofs;                 /* both count down a step a frame */
    u16 bg3_vofs;
    u8 loaded_background; /* the BG3 screen loaded */
    u8 background;        /* SubVChatRoomBg: the BG3 screen wanted (vblank loads it) */
    bool message_dirty;   /* update rebuilds the message text */
    u8 *gfx;              /* rom/console/SubVChatRoom_Eng.bin, loaded whole */
    XbbTable *gfx_table;  /* the .bin's XBB table */
    Msg *message_text;    /* the message line's text */
    ObjStream sprites[SUB_VCHAT_SPRITE_COUNT];
    u8 antenna_shown;
    s32 antenna_column; /* the antenna animation is column + row * VCHAT_ANTENNA_COLUMNS */
    s32 antenna_row;
    u16 members;       /* bit n: member n is in the chat */
    char names[4][25]; /* the members' names */
    s32 frames;
    bool own_name_shown;
    char message[SUB_VCHAT_MESSAGE_MAX + 2];
    u32 visible_planes; /* the sub screen's visible planes (vblank) */
    u8 voice_chat_on;
    u8 message_on;
};

IOH_CHECK_OFFSET(SubVChatRoom, game_state, 0x34);
IOH_CHECK_OFFSET(SubVChatRoom, bg3_hofs, 0x38);
IOH_CHECK_OFFSET(SubVChatRoom, message_dirty, 0x3E);
IOH_CHECK_OFFSET(SubVChatRoom, gfx, 0x40);
IOH_CHECK_OFFSET(SubVChatRoom, message_text, 0x48);
IOH_CHECK_OFFSET(SubVChatRoom, sprites, 0x4C);
IOH_CHECK_OFFSET(SubVChatRoom, antenna_shown, 0x164);
IOH_CHECK_OFFSET(SubVChatRoom, members, 0x170);
IOH_CHECK_OFFSET(SubVChatRoom, names, 0x172);
IOH_CHECK_OFFSET(SubVChatRoom, frames, 0x1D8);
IOH_CHECK_OFFSET(SubVChatRoom, message, 0x1DD);
IOH_CHECK_OFFSET(SubVChatRoom, visible_planes, 0x280);
IOH_CHECK_OFFSET(SubVChatRoom, message_on, 0x285);
IOH_CHECK_SIZE(SubVChatRoom, 0x288);

#endif /* IOH_SUBVCHATROOM_HPP */
