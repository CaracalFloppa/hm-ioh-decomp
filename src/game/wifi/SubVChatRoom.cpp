/* SubVChatRoom.cpp: the Wi-Fi mode's upper screen, the voice chat's included: a background WifiGame
 * picks, the antenna, the members in the chat with their names and a Harvest Sprite each, and a
 * message line, from rom/console/SubVChatRoom_Eng.bin. The class is in
 * game/wifi/SubVChatRoom.hpp. */
#include "system/filesystem/File.hpp"
#include "game/wifi/SubVChatRoom.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gxcommon.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <dwc.h>
#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"
#include "game/wifi/friend_roster.hpp"
#include "game/wifi/Wifisystem.hpp"

#include "system/sprite/sprite_engine.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* Each member's Harvest Sprite's x (pixels). */
static const short s_member_x[] = {64, 168, 40, 192};

/* The BG3 screens bg_set picks. */
static const char *s_backgrounds[SUB_VCHAT_BG_COUNT] = {
    /* SUB_VCHAT_BG_COMMON */ "com_up_bg.knsc",
    /* SUB_VCHAT_BG_VOICE_CHAT */ "voice_chat_up_bg.knsc",
    /* SUB_VCHAT_BG_RANKING */ "ranking_up_bg00.knsc",
    /* SUB_VCHAT_BG_RANKING + 1 */ "ranking_up_bg01.knsc",
    /* SUB_VCHAT_BG_RANKING + 2 */ "ranking_up_bg02.knsc",
    /* SUB_VCHAT_BG_RANKING + 3 */ "ranking_up_bg03.knsc",
};
IOH_CHECK_COUNT(s_backgrounds, SUB_VCHAT_BG_COUNT);

/* Each member's name position (tiles). */
static const u8 s_name_pos[][2] = {{3, 5}, {17, 5}, {3, 9}, {17, 9}};

static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubVChatRoom_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubVChatRoom_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubVChatRoom_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubVChatRoom_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubVChatRoom_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The blend, the BG layout, the background, the sprites. */
SubVChatRoom::SubVChatRoom() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2)
{
    int size;

    game_state = GameState::instance();
    G2S_SetBlendAlpha(0, 0, 31, 31);
    visible_planes = GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x0c000);
    G2S_SetBG2Priority(2);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                          GX_BG_CHARBASE_0x0c000);
    G2S_SetBG3Priority(3);
    File loader;
    gfx = (u8 *)loader.load_all(s_paths[LANGUAGE_ENGLISH]);
    gfx_table = new ("SubVChatRoom.cpp(172)") XbbTable(gfx);
    GXS_LoadBG1Char(gfx_table->data_by_name("voice_chat_up00.kncg"), 0,
                    gfx_table->size_by_name("voice_chat_up00.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("voice_chat_up00.kncl"), 0x60,
                   gfx_table->size_by_name("voice_chat_up00.kncl"));
    size = gfx_table->size_by_name("voice_chat_up00.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("voice_chat_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    size = gfx_table->size_by_name("voice_chat_up01.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("voice_chat_up01.knsc"), bg_screen_buffers[SUB_LAYER_BG2],
                  size);
    GXS_LoadBG3Scr(gfx_table->data_by_name(s_backgrounds[SUB_VCHAT_BG_COMMON]), 0,
                   gfx_table->size_by_name(s_backgrounds[SUB_VCHAT_BG_COMMON]));
    memset(&background, 0, sizeof(background));
    loaded_background = background;
    sprites_load();
    antenna_set(0, 0, 0);
    bg3_hofs = 0;
    bg3_vofs = 0;
    G2S_SetBG3Offset(bg3_hofs, bg3_vofs);
    message_dirty = 0;
    message_text = 0;
    voice_chat_on = 0;
    message_on = 0;
    members = 0;
    frames = 0;
    own_name_shown = 0;
}

/* The message text, the XBB table and the .bin, the BG3 offset, then the base classes; deleting
 * returns the object to its pool (ObjectNode's operator delete). */
SubVChatRoom::~SubVChatRoom()
{
    if (message_text != 0)
        delete message_text;
    delete gfx_table;
    delete gfx;
    G2S_SetBG3Offset(0, 0);
}

/* Scroll the background; rebuild the message text; every 16 frames of a voice
 * chat, poll the members and refresh one name. */
bool SubVChatRoom::update()
{
    bg3_hofs--;
    bg3_vofs--;
    if (message_dirty) {
        if (message_text != 0) {
            delete message_text;
            message_text = 0;
        } else {
            if (message_on != 0) {
                glyph_cursor = 0;
                message_text = MessageManager::instance()->create_text(
                    message, 8, 104, MSG_MODE_TYPED_FAST, FONT_WINDOW, 0);
            }
            message_dirty = false;
        }
    }
    if (voice_chat_on != 0 && !message_dirty) {
        frames++;
        if ((frames & (VCHAT_POLL_FRAMES - 1)) == 0) {
            members = DWC_GetAIDBitmap() & ((1 << WIFI_PLAYERS) - 1);
            name_show((frames >> 4) & (WIFI_PLAYERS - 1));
        }
    }
    return true;
}

/* The sprite layer with the antenna and the members' Harvest Sprites. */
void SubVChatRoom::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    sprites_draw();
    sprite_layer_drain();
}

/* A new background, the BG3 offset, the visible planes, the BG buffers
 * and the OAM. */
void SubVChatRoom::vblank()
{
    if (loaded_background != background) {
        const char *name = s_backgrounds[background];

        GXS_LoadBG3Scr(gfx_table->data_by_name(name), 0, gfx_table->size_by_name(name));
        loaded_background = background;
    }
    G2S_SetBG3Offset(bg3_hofs, bg3_vofs);
    GXS_SetVisiblePlane(visible_planes);
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
    sprite_oam_shadow_flush(SPRITE_ENGINE_SUB);
}

/* The antenna's and the members' sprites and palettes. */
void SubVChatRoom::sprites_load()
{
    int offset;
    int size;
    int i;

    offset = 0;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    size =
        sprite_obj_vram_upload((char *)gfx_table->data_by_name("communication_antenna_up.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    sprites[SUB_VCHAT_SPRITE_ANTENNA].attach(
        (char *)gfx_table->data_by_name("communication_antenna_up.knce"));
    sprites[SUB_VCHAT_SPRITE_ANTENNA].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    sprites[SUB_VCHAT_SPRITE_ANTENNA].priority = 1;
    sprites[SUB_VCHAT_SPRITE_ANTENNA].init(0);
    GXS_LoadOBJPltt(gfx_table->data_by_name("communication_icon.kncl"), 0,
                    gfx_table->size_by_name("communication_icon.kncl"));
    offset += size;
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    sprite_obj_vram_upload((char *)gfx_table->data_by_name("voice_chat_koro.knch"),
                           SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (i = 0; i < WIFI_PLAYERS; i++) {
        sprites[SUB_VCHAT_SPRITE_MEMBERS + i].attach(
            (char *)gfx_table->data_by_name("voice_chat_koro.knce"));
        sprites[SUB_VCHAT_SPRITE_MEMBERS + i].vram_offset =
            sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        sprites[SUB_VCHAT_SPRITE_MEMBERS + i].priority = 1;
        sprites[SUB_VCHAT_SPRITE_MEMBERS + i].palette = 1;
        sprites[SUB_VCHAT_SPRITE_MEMBERS + i].init(i);
    }
    GXS_LoadOBJPltt(gfx_table->data_by_name("voice_chat_koro.kncl"), 0x20,
                    gfx_table->size_by_name("voice_chat_koro.kncl"));
}

/* The antenna and, in a voice chat, each member's Harvest Sprite. */
void SubVChatRoom::sprites_draw()
{
    int i;

    if (antenna_shown != 0) {
        sprites[SUB_VCHAT_SPRITE_ANTENNA].init(antenna_column +
                                               antenna_row * VCHAT_ANTENNA_COLUMNS);
        sprite_layer_submit(1, 0, FX32_CONST(240), 0, &sprites[SUB_VCHAT_SPRITE_ANTENNA]);
    }
    if (voice_chat_on != 0) {
        for (i = 0; i < ARRAY_COUNT(s_member_x); i++) {
            if (members & (1 << i))
                sprite_layer_submit(1, 0, s_member_x[i] << FX32_SHIFT, 0,
                                    &sprites[SUB_VCHAT_SPRITE_MEMBERS + i]);
        }
    }
}

/* Pick the background. */
void SubVChatRoom::bg_set(unsigned int index)
{
    if (index < SUB_VCHAT_BG_COUNT)
        background = index;
}

/* Show or hide the antenna and set its animation. */
void SubVChatRoom::antenna_set(bool shown, int row, int column)
{
    antenna_shown = shown;
    antenna_row = row;
    antenna_column = column;
}

/* Start a voice chat (BG1 on, every name refreshed) or end it. */
void SubVChatRoom::voice_chat_set(bool on)
{
    if (on) {
        visible_planes |= GX_PLANEMASK_BG1;
        members = 0;
        own_name_shown = false;
        names_refresh();
        members = 0;
    } else {
        own_name_shown = false;
        members = 0;
        visible_planes &= ~GX_PLANEMASK_BG1;
    }
    voice_chat_on = on;
}

/* Show or hide the message line (BG2). */
void SubVChatRoom::message_visible_set(bool on)
{
    if (on)
        visible_planes |= GX_PLANEMASK_BG2;
    else
        visible_planes &= ~GX_PLANEMASK_BG2;
    message_on = on;
}

/* A new message line, at most SUB_VCHAT_MESSAGE_MAX bytes of it. */
void SubVChatRoom::message_set(const char *text)
{
    unsigned int len = strlen(text);

    if (len > SUB_VCHAT_MESSAGE_MAX)
        len = SUB_VCHAT_MESSAGE_MAX;
    MI_CpuCopy8(text, message, len);
    message[len] = 0;
    DC_FlushRange(message, len + 1);
    message_dirty = true;
    message_visible_set(1);
}

/* Clear the message line. */
void SubVChatRoom::message_clear()
{
    if (message_on == 0)
        return;
    MI_CpuFill8(message, 0, SUB_VCHAT_MESSAGE_MAX);
    DC_FlushRange(message, SUB_VCHAT_MESSAGE_MAX);
    message_visible_set(0);
    message_dirty = true;
}

/* Every member's name. */
void SubVChatRoom::names_refresh()
{
    int i;

    for (i = 0; i < WIFI_PLAYERS; i++)
        name_show((u16)i);
}

/* Member `member`'s name (the player's own from the roster, once); true when drawn. */
bool SubVChatRoom::name_show(int member)
{
    bool shown;
    int len;

    glyph_cursor = member * VCHAT_NAME_CHARS + VCHAT_NAME_GLYPHS_FIRST;
    shown = false;
    if (member == wifi_my_aid()) {
        if (!own_name_shown) {
            MI_CpuCopy8("      ", names[member], VCHAT_NAME_CHARS);
            names[member][VCHAT_NAME_CHARS] = 0;
            len = strlen(FriendRoster::instance()->own_name_get());
            MI_CpuCopy8(FriendRoster::instance()->own_name_get(), names[member], len);
            shown = true;
            own_name_shown = true;
            members |= 1 << member;
        }
    } else {
        MI_CpuCopy8("      ", names[member], VCHAT_NAME_CHARS);
        names[member][VCHAT_NAME_CHARS] = 0;
        shown = wifi_player_name_take_changed(member, names[member]);
    }
    if (shown) {
        /* The original passes the name's first letter as the address. It makes no difference, as
         * the CPU itself draws the text. */
        DC_FlushRange((void *)names[member][0], VCHAT_NAME_CHARS + 1);
        draw_text(names[member], s_name_pos[member][0], s_name_pos[member][1], SUB_FONT_MENU_WHITE,
                  SUB_FONT_ROW_TEXT, 0);
    }
    return shown;
}
