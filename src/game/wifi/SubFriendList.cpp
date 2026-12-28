/* SubFriendList.cpp: the upper screen of the Wi-Fi mode's friend list: the player's own friend
 * code, and for the selected friend its name, ranch, face and list number, over a scrolling
 * background from rom/console/SubFriendList_Eng.bin. The class is in
 * game/wifi/SubFriendList.hpp. */
#include "system/filesystem/File.hpp"
#include "game/wifi/SubFriendList.hpp"

#include <nitro/gx/gx.h>
#include <nitro/gx/gxcommon.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"
#include "game/wifi/friend_roster.hpp"
#include "game/wifi/Friendcode.hpp"

#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"
#include "system/text/Msg.hpp"
#include "system/text/sjis.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The glyph slots: the player's own friend code takes the first FRIENDCODE_DIGITS (one for each
 * digit); the shown friend's name and ranch follow (friend_show). */
#define FRIEND_NAME_GLYPHS_FIRST FRIENDCODE_DIGITS
/* friend_show's ranch line: the ranch's name right-aligned in its first FRIEND_RANCH_NAME_FIELD
 * characters, then the language's suffix (" Ranch"). */
#define FRIEND_RANCH_NAME_FIELD 8

// --------------------
// DATA
// --------------------

static const char *const s_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubFriendList_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubFriendList_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubFriendList_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubFriendList_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubFriendList_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The BG layout, the background, the number digits and the own friend code. */
SubFriendList::SubFriendList() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2 | SUB_SCREEN_BG3)
{
    int size;

    game_state = GameState::instance();
    GXS_SetVisiblePlane(GX_PLANEMASK_ALL);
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
    gfx_table = new ("SubFriendList.cpp(115)") XbbTable(gfx);
    GXS_LoadBG1Char(gfx_table->data_by_name("friend_list_up00.kncg"), 0,
                    gfx_table->size_by_name("friend_list_up00.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("friend_list_up00.kncl"), 0x60,
                   gfx_table->size_by_name("friend_list_up00.kncl"));
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG1], BG_SCREEN_VISIBLE_BYTES);
    size = gfx_table->size_by_name("friend_list_up00.knsc");
    MI_CpuCopy32(gfx_table->data_by_name("friend_list_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG2],
                 size);
    GXS_LoadBG3Scr(gfx_table->data_by_name("friend_list_up_bg.knsc"), 0,
                   gfx_table->size_by_name("friend_list_up_bg.knsc"));
    size = gfx_table->size_by_name("friend_list_up_bg.knsc");
    MI_CpuCopy32(gfx_table->data_by_name("friend_list_up_bg.knsc"),
                 bg_screen_buffers[SUB_LAYER_BG3], size);
    digits_load();
    bg3_hofs = 0;
    bg3_vofs = 0;
    G2S_SetBG3Offset(bg3_hofs, bg3_vofs);
    changed = 0;
    message_text = 0;
    unk_4C = 0;
    MI_CpuClear8(unk_C8, sizeof(unk_C8));
    shown_friend = -1;
    code_text_build(-1);
    glyph_cursor = 0;
    draw_text(own_code, 4, 5, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_WINDOW, 1);
}

/* The message text and the other object, the XBB table and the .bin, the BG3 offset, then the
 * bases; deleting returns the object to its pool (ObjectNode's operator delete). */
SubFriendList::~SubFriendList()
{
    if (message_text != 0)
        delete message_text;
    delete unk_4C;
    delete gfx_table;
    delete gfx;
    G2S_SetBG3Offset(0, 0);
}

/* Scroll the background a step down and right. */
bool SubFriendList::update()
{
    bg3_hofs--;
    bg3_vofs--;
    return true;
}

/* The sprite layer with the list number. */
void SubFriendList::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    number_draw();
    sprite_layer_drain();
}

/* The BG3 offset, the BG buffers and the OAM. */
void SubFriendList::vblank()
{
    G2S_SetBG3Offset(bg3_hofs, bg3_vofs);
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

/* The number digits' sprites and palette. */
void SubFriendList::digits_load()
{
    int i;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, 0);
    sprite_obj_vram_upload((char *)gfx_table->data_by_name("friend_list_count.knch"),
                           SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    for (i = 0; i < ARRAY_COUNT(digits); i++) {
        digits[i].attach((char *)gfx_table->data_by_name("friend_list_count.knce"));
        digits[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        digits[i].priority = 0;
    }
    GXS_LoadOBJPltt(gfx_table->data_by_name("friend_list_count.kncl"), 0,
                    gfx_table->size_by_name("friend_list_count.kncl"));
}

/* The shown friend's list number, two digits. */
void SubFriendList::number_draw()
{
    int shown_number;
    int i;

    if (shown_friend < 0)
        return;
    shown_number = number;
    digits[0].init(shown_number / 10);
    digits[1].init(shown_number % 10);
    for (i = 0; i < ARRAY_COUNT(digits); i++)
        sprite_layer_submit(1, 0, (27 + i * 8) << FX32_SHIFT, FX32_CONST(114), &digits[i]);
}

/* Show roster entry `index` (-1 none): its name, its ranch, its face and its number. */
void SubFriendList::friend_show(int index)
{
    const char *faces[FRIEND_FACE_COUNT] = {
        /* FRIEND_FACE_UNKNOWN */ "friend_list_up_face00.knsc",
        /* FRIEND_FACE_MALE */ "friend_list_up_face01.knsc",
        /* FRIEND_FACE_FEMALE */ "friend_list_up_face02.knsc",
    };
    char name[13];
    char ranch[17];
    const char *blanks[] = {"            ", "                "};
    static const char *s_ranch_suffix[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ " Ranch",
        /* LANGUAGE_FRENCH */ " Ferme",
        /* LANGUAGE_GERMAN */ " Ranch",
        /* LANGUAGE_ITALIAN */ "Ranch ",
        /* LANGUAGE_SPANISH */ "Granja ",
    };

    if (shown_friend == index)
        return;
    glyph_cursor = FRIEND_NAME_GLYPHS_FIRST;
    MI_CpuCopy8(blanks[0], name, 13);
    MI_CpuCopy8(blanks[1], ranch, 17);
    if (index >= 0) {
        char *name_src = FriendRoster::instance()->friend_name_at(index);
        char *ranch_name;
        u8 len;
        u8 suffix_len;

        len = strlen(name_src);
        MI_CpuCopy8(name_src, name, len);
        ranch_name = FriendRoster::instance()->friend_ranch_name_at(index);
        len = strlen(ranch_name);
        suffix_len = strlen(s_ranch_suffix[LANGUAGE_ENGLISH]);
        MI_CpuCopy8(ranch_name, ranch + (FRIEND_RANCH_NAME_FIELD - len), len);
        MI_CpuCopy8(s_ranch_suffix[LANGUAGE_ENGLISH], ranch + FRIEND_RANCH_NAME_FIELD, suffix_len);
        ranch[FRIEND_RANCH_NAME_FIELD + suffix_len] = 0;
    }
    draw_text(name, 13, 15, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_WINDOW, 1);
    draw_text(ranch, 12, 18, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_WINDOW, 1);
    {
        int face = 0;

        if (index >= 0)
            face = FriendRoster::instance()->friend_face_get(index);
        screen_entries_copy(gfx_table->data_by_name(faces[face]),
                            bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(7, 13), 4, 5);
    }
    shown_friend = index;
    /* With no friend shown `index` is -1, and this reads the word before friend_flags. It does no
     * harm: nothing is written, and the number is not drawn then. */
    number = FriendRoster::instance()->friend_number_get(index);
    changed = 1;
}

/* Friend code `index` (-1 the player's own) as two-byte digits, '?'s when it has none. */
void SubFriendList::code_text_build(int index)
{
    char code_digits[16];
    s8 *text;
    int found;
    int i;

    if (index < 0) {
        found = FriendRoster::instance()->own_code_text(code_digits);
        text = (s8 *)own_code;
    } else {
        found = FriendRoster::instance()->friend_code_text(index, code_digits);
        text = (s8 *)friend_code;
    }
    MI_CpuFill8(text, 0, sizeof(own_code));
    i = 0;
    if (found != 0) {
        for (; i < FRIENDCODE_DIGITS; i++) {
            code_digits[i] = code_digits[i] - '0';
            text[i * SJIS_CHAR_BYTES] = (s8)SJIS_LEAD(SJIS_DIGIT_ZERO);
            text[i * SJIS_CHAR_BYTES + 1] = code_digits[i] + SJIS_TRAIL(SJIS_DIGIT_ZERO);
        }
    } else {
        for (; i < FRIENDCODE_DIGITS; i++) {
            text[i * SJIS_CHAR_BYTES] = (s8)SJIS_LEAD(SJIS_QUESTION_MARK);
            text[i * SJIS_CHAR_BYTES + 1] = SJIS_TRAIL(SJIS_QUESTION_MARK);
        }
    }
}
