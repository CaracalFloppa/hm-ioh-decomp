/* SubDiary.cpp: the save/load diary's upper screen: the summary of a slot (spouse, child, dog
 * and horse rows, counts, money, the island's development score and name) and the check the
 * diary runs on a slot's summary. */
#include "system/filesystem/File.hpp"
#include "ui/diary/SubDiary.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx_bgcnt.h>
#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_helpers.hpp"
#include "game/npcs/npc_model.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/save/save_data.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The highest island development score (GameState::development_score) summary_check accepts in a
 * slot's summary. */
#define DIARY_DEVELOPMENT_SCORE_MAX 101

/* spouse_frame and child_frame when there is no icon to draw. */
#define DIARY_ICON_HIDDEN 0xff

// --------------------
// TYPES
// --------------------

/* The island-name suffix by language (only the first is read). */
struct SubDiarySuffix {
    const char *name[LANGUAGE_COUNT];
};

// --------------------
// DATA
// --------------------

/* The dog row's and the horse row's icon tiles, the island-name marker tile, and the BG2 and BG1
 * screens the summary starts from. */
static BgTilePos sub_diary_dog_pos = {1, 13};
static BgTilePos sub_diary_horse_pos = {16, 13};
static BgTilePos sub_diary_mark_pos = {1, 22};
static const char *sub_diary_bg2_screen = "diary_up01.knsc";
static const char *sub_diary_bg1_screen = "diary_up02.knsc";

/* The .bin, one per language (only the first is read). */
static const char *const sub_diary_language_files[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubDiary_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubDiary_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubDiary_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubDiary_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubDiary_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The sub screen's BG setup, the .bin and its XBB table, the BG characters,
 * palette and background screen. */
SubDiary::SubDiary() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2 | SUB_SCREEN_BG3)
{
    spouse_frame = DIARY_ICON_HIDDEN;
    child_frame = DIARY_ICON_HIDDEN;
    displayed_slot = DIARY_SLOT_NONE;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(1);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);
    File loader;
    XbbTable *handle;
    int size;

    gfx = (u8 *)loader.load_all(sub_diary_language_files[LANGUAGE_ENGLISH]);
    handle = new ("SubDiary.cpp(118)") XbbTable(gfx);
    gfx_table = handle;
    GXS_LoadBG1Char(handle->data_by_name("diary_up.kncg"), 0,
                    gfx_table->size_by_name("diary_up.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("diary_up.kncl"), 0x60,
                   gfx_table->size_by_name("diary_up.kncl"));
    size = gfx_table->size_by_name("diary_up00.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("diary_up00.knsc"), bg_screen_buffers[SUB_LAYER_BG3],
                  size);
    first_digit = gfx_table->index_by_name("diary_num_0.knsc");
}

/* The XBB table and the .bin, then the base classes; delete returns the object to its pool
 * (ObjectNode's operator delete). */
SubDiary::~SubDiary()
{
    delete gfx_table;
    delete gfx;
}

/* Nothing to advance. */
bool SubDiary::update()
{
    return true;
}

/* Reset the sprite layer and draw the spouse's and the child's icons. */
void SubDiary::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    submit_family_icons();
    sprite_layer_drain();
}

/* Upload the panel's own BG layers and flush the sprites. */
void SubDiary::vblank()
{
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

/* Load the icons of the summary's spouse (one picture file for the men, one for the women, none
 * for NPC_NONE), the children's and their palette. */
void SubDiary::build_family_icons(const SaveSlotSummary *summary)
{
    int offset = 0;
    int size;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, 0);
    switch (summary->spouse) {
    case NPC_MARK:
    case NPC_VAUGHN:
    case NPC_ELLIOT:
    case NPC_DENNY:
    case NPC_SHEA:
    case NPC_PIERRE:
        offset += sprite_obj_vram_upload((char *)gfx_table->data_by_name("diary_chara_man.knch"),
                                         SPRITE_ENGINE_SUB,
                                         sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
        spouse_icon.attach((char *)gfx_table->data_by_name("diary_chara_man.knce"));
        spouse_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        break;
    case NPC_CHELSEA:
    case NPC_JULIA:
    case NPC_NATALIE:
    case NPC_LANNA:
    case NPC_SABRINA:
    case NPC_WITCH_PRINCESS:
        offset += sprite_obj_vram_upload((char *)gfx_table->data_by_name("diary_chara_woman.knch"),
                                         SPRITE_ENGINE_SUB,
                                         sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
        spouse_icon.attach((char *)gfx_table->data_by_name("diary_chara_woman.knce"));
        spouse_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
        break;
    case NPC_NONE:
        break;
    }
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    size =
        sprite_obj_vram_upload((char *)gfx_table->data_by_name("diary_chara_children.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    child_icon.attach((char *)gfx_table->data_by_name("diary_chara_children.knce"));
    child_icon.vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset + size);
    GXS_LoadOBJPltt(gfx_table->data_by_name("diary_chara_icon.kncl"), 0,
                    gfx_table->size_by_name("diary_chara_icon.kncl"));
}

/* Submit the spouse's and the child's icons, unless hidden. */
void SubDiary::submit_family_icons()
{
    if (spouse_frame != DIARY_ICON_HIDDEN) {
        spouse_icon.init(spouse_frame);
        sprite_layer_submit(1, 0, FX32_CONST(4), FX32_CONST(40), &spouse_icon);
    }
    if (child_frame != DIARY_ICON_HIDDEN) {
        child_icon.init(child_frame);
        sprite_layer_submit(1, 0, FX32_CONST(124), FX32_CONST(40), &child_icon);
    }
}

/* The spouse row: the icon's frame (the twelve characters pair up into six frames), its hearts and
 * its name. */
void SubDiary::draw_spouse_row(const SaveSlotSummary *summary)
{
    u8 spouse = summary->spouse;

    spouse_frame = spouse;
    if (spouse == NPC_NONE)
        return;
    switch (spouse) {
    case NPC_MARK:
    case NPC_CHELSEA:
        spouse_frame = 0;
        break;
    case NPC_VAUGHN:
    case NPC_JULIA:
        spouse_frame = 1;
        break;
    case NPC_ELLIOT:
    case NPC_NATALIE:
        spouse_frame = 2;
        break;
    case NPC_DENNY:
    case NPC_LANNA:
        spouse_frame = 3;
        break;
    case NPC_SHEA:
    case NPC_SABRINA:
        spouse_frame = 4;
        break;
    case NPC_PIERRE:
    case NPC_WITCH_PRINCESS:
        spouse_frame = 5;
        break;
    }
    heart_row_draw(heart_count(summary->spouse_friendship, 0xffff) & 0xff, 4, 8, 0);
    draw_text(npc_name_format(summary->spouse), 4, 6, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The child row (none when the child has no name): the icon's frame, hearts and name. */
void SubDiary::draw_child_row(const SaveSlotSummary *summary)
{
    if (summary->child_name[0] == 0) {
        child_frame = DIARY_ICON_HIDDEN;
        return;
    }
    child_frame = summary->child_is_girl;
    heart_row_draw(heart_count(summary->child_friendship, 0xffff) & 0xff, 19, 8, 1);
    draw_text(summary->child_name, 19, 6, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The dog row (none when the dog has no name): its icon, hearts and name. */
void SubDiary::draw_dog_row(const SaveSlotSummary *summary)
{
    if (summary->dog_name[0] == 0)
        return;
    screen_entries_copy(gfx_table->data_by_name("diary_dog.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG1] + sub_diary_dog_pos.screen_entry(), 3, 4);
    if (summary->dog_friendship != 0)
        heart_row_draw(heart_count(summary->dog_friendship, 1000) & 0xff, 4, 16, 0);
    draw_text(summary->dog_name, 4, 14, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* The horse row (none when the horse has no name): its icon, hearts and name. */
void SubDiary::draw_horse_row(const SaveSlotSummary *summary)
{
    if (summary->horse_name[0] == 0)
        return;
    screen_entries_copy(gfx_table->data_by_name("diary_horse.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG1] + sub_diary_horse_pos.screen_entry(), 3,
                        4);
    if (summary->horse_friendship != 0)
        heart_row_draw(heart_count(summary->horse_friendship, 1000) & 0xff, 19, 16, 0);
    draw_text(summary->horse_name, 19, 14, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
}

/* Draw `summary` as slot `slot` (nothing when that slot is already shown): the two base screens,
 * the counts and the money, the four rows, the three category counts in the base's number font, the
 * island's name and development score, its marker and the family icons. */
void SubDiary::draw(int slot, const SaveSlotSummary *summary)
{
    SubFontManager &font = *this;
    char name[32];
    u16 *bg1_screen;
    SubDiarySuffix suffix;
    int size;
    const u16 *screen;
    int offset;
    GXScrFmtText *marker;
    static const SubDiarySuffix island = {{
        /* LANGUAGE_ENGLISH */ " Island",
        /* LANGUAGE_FRENCH */ "Ile ",
        /* LANGUAGE_GERMAN */ "-Insel",
        /* LANGUAGE_ITALIAN */ "Isola ",
        /* LANGUAGE_SPANISH */ "Isla ",
    }};

    if (displayed_slot == slot)
        return;
    displayed_slot = slot;
    glyph_cursor = 0;
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    size = gfx_table->size_by_name(sub_diary_bg1_screen);
    screen = static_cast<const u16 *>(gfx_table->data_by_name(sub_diary_bg1_screen));
    bg1_screen = bg_screen_buffers[SUB_LAYER_BG1];
    MIi_CpuCopy32(screen, bg1_screen, size);
    size = gfx_table->size_by_name(sub_diary_bg2_screen);
    screen = static_cast<const u16 *>(gfx_table->data_by_name(sub_diary_bg2_screen));
    MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG2], size);

    font.draw_value(summary->inhabitants_come, 13, 2, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    font.draw_value(summary->money, 28, 2, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);

    draw_spouse_row(summary);
    draw_child_row(summary);
    draw_dog_row(summary);
    draw_horse_row(summary);

    draw_number(summary->cow_count, 7, 17, 1, 3, gfx_table, first_digit, 1);
    draw_number(summary->sheep_count, 17, 17, 1, 3, gfx_table, first_digit, 1);
    draw_number(summary->chicken_count, 27, 17, 1, 3, gfx_table, first_digit, 1);

    suffix = island;
    strncpy(name, summary->island_name, 0x10);
    strncat(name, suffix.name[LANGUAGE_ENGLISH], 10);
    draw_text(name, 4, 22, SUB_FONT_MENU_ORANGE, SUB_FONT_ROW_WINDOW, 1);
    font.draw_value(summary->development_score, 28, 22, 0, SUB_FONT_MENU_ORANGE,
                    SUB_FONT_ROW_WINDOW);

    offset = sub_diary_mark_pos.screen_entry();
    if (displayed_slot == 0)
        marker = static_cast<GXScrFmtText *>(gfx_table->data_by_name("diary_1.knsc"));
    else
        marker = static_cast<GXScrFmtText *>(gfx_table->data_by_name("diary_2.knsc"));
    screen_entries_copy(marker, bg1_screen + offset, 2, 2);
    build_family_icons(summary);
}

/* Draw the live game's summary (DIARY_SLOT_LIVE). */
void SubDiary::draw_live_save()
{
    SaveSlotSummary summary;

    /* Never true: draw() below replaces DIARY_SLOT_LIVE with the save slot, so every call
     * rebuilds the summary. */
    if (displayed_slot == DIARY_SLOT_LIVE)
        return;
    displayed_slot = DIARY_SLOT_LIVE;
    summary.build();
    draw(GameState::instance()->save_slot_get(), &summary);
}

/* Show no slot (DIARY_SLOT_NONE): hide the family icons and clear the text and both base
 * screens. */
void SubDiary::clear()
{
    if (displayed_slot == DIARY_SLOT_NONE)
        return;
    displayed_slot = DIARY_SLOT_NONE;
    spouse_frame = DIARY_ICON_HIDDEN;
    child_frame = DIARY_ICON_HIDDEN;
    glyph_cursor = 0;
    MI_CpuClearFast(bg_screen_buffers[SUB_LAYER_BG0], BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    MI_CpuFill8(bg_screen_buffers[SUB_LAYER_BG1], 0, gfx_table->size_by_name(sub_diary_bg1_screen));
    MI_CpuFill8(bg_screen_buffers[SUB_LAYER_BG2], 0, gfx_table->size_by_name(sub_diary_bg2_screen));
}

/* Whether a slot's summary is drawable: the money at most 1,000,000,000, a known character
 * with a name of at most 12 characters (or none), the four names at most 12 and the island
 * development score at most DIARY_DEVELOPMENT_SCORE_MAX. */
bool SubDiary::summary_check(const SaveSlotSummary *summary)
{
    if (summary->money > GAME_COUNTER_MAX)
        return false;
    switch (summary->spouse) {
    case NPC_MARK:
    case NPC_CHELSEA:
    case NPC_VAUGHN:
    case NPC_ELLIOT:
    case NPC_DENNY:
    case NPC_SHEA:
    case NPC_PIERRE:
    case NPC_JULIA:
    case NPC_NATALIE:
    case NPC_LANNA:
    case NPC_SABRINA:
    case NPC_WITCH_PRINCESS:
        if (strlen(npc_name_format(summary->spouse)) > SAVE_NAME_SIZE - 1)
            return false;
        break;
    case NPC_NONE:
        break;
    default:
        return false;
    }
    if (strlen(summary->child_name) > SAVE_NAME_SIZE - 1)
        return false;
    if (strlen(summary->dog_name) > SAVE_NAME_SIZE - 1)
        return false;
    if (strlen(summary->horse_name) > SAVE_NAME_SIZE - 1)
        return false;
    if (strlen(summary->island_name) > SAVE_NAME_SIZE - 1)
        return false;
    return summary->development_score <= DIARY_DEVELOPMENT_SCORE_MAX;
}

/* A row of `count` heart tiles at BG tile (x, y), the green or the red ones. */
#pragma push
#pragma optimize_for_size on
void SubDiary::heart_row_draw(int count, int x, int y, bool green)
{
    int i = 0;
    if (count <= 0)
        return;

    do {
        u16 *screen = bg_screen_buffers[SUB_LAYER_BG1];
        screen_entries_copy(
            gfx_table->data_by_name(green == true ? "diary_heart_g.knsc" : "diary_heart_r.knsc"),
            &screen[x + (y << 5)], 1, 1);
        ++x;
    } while (++i < count);
}
#pragma pop
