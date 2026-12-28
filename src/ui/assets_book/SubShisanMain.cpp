/* SubShisanMain.cpp: the asset list's upper screen: the island's name and development score, the
 * player's name, birthday and rancher title, the festival wins, the spouse and child blocks.
 *
 * The class is in ui/assets_book/SubShisanMain.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubShisanMain.hpp"

#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <string.h>
#include <nitro/mi/dma.h>
#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/npc_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_helpers.hpp"
#include "game/npcs/npc_model.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/save/save_data.hpp"
#include "system/sprite/screen_entries_copy.hpp"
#include "system/sprite/sprite_engine.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* The seasons' three-letter names, by language (only the first is read). */
static const char *season_short_names[LANGUAGE_COUNT][SEASON_COUNT] = {
    /* LANGUAGE_ENGLISH */ {"SPR", "SUM", "FAL", "WIN"},
    /* LANGUAGE_FRENCH */ {"Pri", "Et\xA3", "Aut", "Hiv"},
    /* LANGUAGE_GERMAN */ {"Fr\xA2", "Som", "Her", "Win"},
    /* LANGUAGE_ITALIAN */ {"Pri", "Est", "Aut", "Inv"},
    /* LANGUAGE_SPANISH */ {"Pri", "Ver", "Oto", "Inv"},
};

// --------------------
// FUNCTIONS
// --------------------

/* The birthday season's name in the first language. */
static inline const char *season_name(int season)
{
    static const char *names[LANGUAGE_COUNT][SEASON_COUNT] = {
        /* LANGUAGE_ENGLISH */ {"Spring", "Summer", "Fall", "Winter"},
        /* LANGUAGE_FRENCH */ {"Printemps", "Et\xA3", "Automne", "Hiver"},
        /* LANGUAGE_GERMAN */ {"Fr\xA2hling", "Sommer", "Herbst", "Winter"},
        /* LANGUAGE_ITALIAN */ {"Primavera", "Estate", "Autunno", "Inverno"},
        /* LANGUAGE_SPANISH */ {"Primavera", "Verano", "Oto\xC1o", "Invierno"},
    };

    return names[LANGUAGE_ENGLISH][season];
}
/* The .bin's path, by language (only the first is read). */
static const char *const asset_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubShisan_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubShisan_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubShisan_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubShisan_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubShisan_Spa.bin",
};
/* What follows the island's name in the title, by language (only the first is read). */
static const char *title_suffix[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ " Island Development",
    /* LANGUAGE_FRENCH */ "Croissance \xAEle ",
    /* LANGUAGE_GERMAN */ "-Insel Ausbau",
    /* LANGUAGE_ITALIAN */ "Sviluppo isola ",
    /* LANGUAGE_SPANISH */ "Desarrollo isla ",
};

/* The sum of five stats, capped at 255: compared unsigned, and the operands are evaluated again for
 * the result. */
#define STAT_SUM(a, b, c, d, e)                                                                    \
    (game_state->stat_get(a) + game_state->stat_get(b) + game_state->stat_get(c) +                 \
     game_state->stat_get(d) + game_state->stat_get(e))
#define STAT_SUM_CLAMP(a, b, c, d, e)                                                              \
    ((u32)STAT_SUM(a, b, c, d, e) > 0xff ? 0xff : STAT_SUM(a, b, c, d, e))

/* The page's background, the island's name, the family and child blocks and the stats. */
SubShisanMain::SubShisanMain() : SubScreenBase(SUB_SCREEN_BG1)
{
    int size;
    char *title;
    u8 x;

    game_state = GameState::instance();
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    File loader;
    gfx = (u8 *)loader.load_all(asset_paths[LANGUAGE_ENGLISH]);
    {
        XbbTable *new_table = new ("SubShisanMain.cpp(124)") XbbTable(gfx);
        gfx_table = new_table;
    }
    GXS_LoadBG1Char(gfx_table->data_by_name("menu_up02.kncg"), 0,
                    gfx_table->size_by_name("menu_up02.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("menu_up02.kncl"), 0x60,
                   gfx_table->size_by_name("menu_up02.kncl"));
    size = gfx_table->size_by_name("shisan_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("shisan_up.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    white_digits = gfx_table->index_by_name("shisan_num_w_0.knsc");
    black_digits = gfx_table->index_by_name("shisan_num_b_0.knsc");
    draw_spouse_block();
    draw_child_block();
    load_portraits();
    const char *const suffix = title_suffix[LANGUAGE_ENGLISH];
    /* the island's name (12 characters at most), the suffix and the 0 */
    title = new ("SubShisanMain.cpp(169)") char[strlen(suffix) + SAVE_NAME_SIZE];
    strcpy(title, GameState::instance()->island_name);
    strcat(title, suffix);
    draw_text(title, 2, 0, SUB_FONT_MENU_ORANGE, SUB_FONT_ROW_WINDOW, 1);
    delete[] title;
    draw_value(game_state->development_score(), 28, 0, 0, SUB_FONT_MENU_ORANGE,
               SUB_FONT_ROW_WINDOW);
    draw_text(GameState::instance()->player_name, 5, 4, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    x = strlen(season_name(game_state->stat_get(STAT_PLAYER_BIRTHDAY_SEASON))) + 2;
    draw_text(season_name(game_state->stat_get(STAT_PLAYER_BIRTHDAY_SEASON)), 18, 4,
              SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    draw_value(game_state->stat_get(STAT_PLAYER_BIRTHDAY_DAY) + 1, x + 18, 4, 0,
               SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    GameState::instance()->rancher_title_refresh();
    draw_text(game_state->rancher_title, 7, 7, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
    draw_number((u16)game_state->stat_get(STAT_COOKING_FESTIVAL_WINS), 9, 12, 1, 2, gfx_table,
                white_digits, 1);
    draw_number((u16)game_state->stat_get(STAT_CROP_FESTIVAL_WINS), 19, 12, 1, 2, gfx_table,
                white_digits, 1);
    draw_number((u16)game_state->stat_get(STAT_MINING_FESTIVAL_WINS), 9, 14, 1, 2, gfx_table,
                white_digits, 1);
    draw_number((u16)game_state->stat_get(STAT_FISHING_CONTEST_WINS), 19, 14, 1, 2, gfx_table,
                white_digits, 1);
    draw_number((u16)STAT_SUM_CLAMP(STAT_COW_FESTIVAL_FIRST, STAT_SHEEP_FESTIVAL_FIRST,
                                    STAT_CHICKEN_FESTIVAL_FIRST, STAT_DOG_FESTIVAL_FIRST,
                                    STAT_HORSE_FESTIVAL_FIRST),
                29, 10, 1, 2, gfx_table, white_digits, 1);
    draw_number((u16)STAT_SUM_CLAMP(STAT_COW_FESTIVAL_SECOND, STAT_SHEEP_FESTIVAL_SECOND,
                                    STAT_CHICKEN_FESTIVAL_SECOND, STAT_DOG_FESTIVAL_SECOND,
                                    STAT_HORSE_FESTIVAL_SECOND),
                29, 12, 1, 2, gfx_table, white_digits, 1);
    draw_number((u16)STAT_SUM_CLAMP(STAT_COW_FESTIVAL_THIRD, STAT_SHEEP_FESTIVAL_THIRD,
                                    STAT_CHICKEN_FESTIVAL_THIRD, STAT_DOG_FESTIVAL_THIRD,
                                    STAT_HORSE_FESTIVAL_THIRD),
                29, 14, 1, 2, gfx_table, white_digits, 1);
}

/* The gfx table, the .bin and the cleared BG buffers, then the base classes; delete returns the
 * object to its pool (ObjectNode's operator delete). */
SubShisanMain::~SubShisanMain()
{
    delete gfx_table;
    delete gfx;
    MI_DmaFill32(3, bg_screen_buffers, 0, sizeof(bg_screen_buffers));
    GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}

/* Nothing to update. */
bool SubShisanMain::update()
{
    return true;
}

/* Reset the sprite layer and draw the portraits. */
void SubShisanMain::render()
{
    sprite_oam_shadow_clear(GX_DEFAULT_DMAID);
    sprite_screen_configure(sub_oam_shadow, ARRAY_COUNT(sub_oam_shadow), SPRITE_ENGINE_SUB);
    sprite_view_scroll_set(0, 0);
    draw_portraits();
    sprite_layer_drain();
}

/* Upload the BG screen buffers the base marked dirty and flush the sprites. */
void SubShisanMain::vblank()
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

/* Load the portrait sprites: the player's (shisan_up_boy_girl), then the spouse's and the child's
 * (mapchara_icon02) after it, and the two palettes. */
void SubShisanMain::load_portraits()
{
    int offset = 0;
    int size;
    int i;
    ObjStream *row;

    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    offset +=
        sprite_obj_vram_upload((char *)gfx_table->data_by_name("shisan_up_boy_girl.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    portraits[SHISAN_PORTRAIT_PLAYER].attach(
        (char *)gfx_table->data_by_name("shisan_up_boy_girl.knce"));
    portraits[SHISAN_PORTRAIT_PLAYER].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset);
    size =
        sprite_obj_vram_upload((char *)gfx_table->data_by_name("mapchara_icon02.knch"),
                               SPRITE_ENGINE_SUB, sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB), 0);
    i = SHISAN_PORTRAIT_SPOUSE;
    row = &portraits[SHISAN_PORTRAIT_SPOUSE];
    for (; i < ARRAY_COUNT(portraits); row++, i++) {
        row->attach((char *)gfx_table->data_by_name("mapchara_icon02.knce"));
        portraits[i].vram_offset = sprite_obj_vram_offset_get(SPRITE_ENGINE_SUB);
    }
    sprite_obj_vram_offset_set(SPRITE_ENGINE_SUB, offset + size);
    GXS_LoadOBJPltt(gfx_table->data_by_name("shisan_up_boy_girl.kncl"), 0x160,
                    gfx_table->size_by_name("shisan_up_boy_girl.kncl"));
    GXS_LoadOBJPltt(gfx_table->data_by_name("mapchara_icon.kncl"), 0,
                    gfx_table->size_by_name("mapchara_icon.kncl"));
}

/* Draw the portraits: the player, and the spouse and the child when they exist. */
void SubShisanMain::draw_portraits()
{
    portraits[SHISAN_PORTRAIT_PLAYER].init(game_state->stat_get(STAT_PLAYER_IS_GIRL));
    sprite_layer_submit(1, 0, FX32_CONST(25), FX32_CONST(40), &portraits[SHISAN_PORTRAIT_PLAYER]);
    if (game_state->stat_get(STAT_MARRIED) != 0) {
        portraits[SHISAN_PORTRAIT_SPOUSE].init(game_state->stat_get(STAT_SPOUSE) - 1);
        sprite_layer_submit(1, 0, FX32_CONST(16), FX32_CONST(144),
                            &portraits[SHISAN_PORTRAIT_SPOUSE]);
    }
    if (game_state->stat_get(STAT_CHILD_BORN) == 0)
        return;
    portraits[SHISAN_PORTRAIT_CHILD].init(game_state->stat_get(STAT_CHILD_IS_GIRL) +
                                          (NPC_CHILD_A - 1));
    sprite_layer_submit(1, 0, FX32_CONST(144), FX32_CONST(144), &portraits[SHISAN_PORTRAIT_CHILD]);
}

/* The spouse block: the frame, the spouse's hearts, the wedding year, the
 * spouse's name and the wedding day. */
void SubShisanMain::draw_spouse_block()
{
    if (game_state->stat_get(STAT_MARRIED) == 0)
        return;
    screen_entries_copy(gfx_table->data_by_name("shisan_mar.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(0, 16), 16, 8);
    draw_hearts(
        (u8)heart_count(game_state->inhabitant_friendship_get(game_state->stat_get(STAT_SPOUSE)),
                        0xffff),
        3, 19);
    draw_number((u16)(game_state->stat_get(STAT_WEDDING_YEAR) + 1), 3, 20, 1, 1, gfx_table,
                black_digits, 1);
    draw_text(npc_name_format(game_state->stat_get(STAT_SPOUSE)), 3, 17, SUB_FONT_MENU_WHITE,
              SUB_FONT_ROW_TEXT_ALT, 1);
    draw_text(season_short_names[LANGUAGE_ENGLISH][game_state->stat_get(STAT_WEDDING_SEASON)], 9,
              21, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1);
    draw_value(game_state->stat_get(STAT_WEDDING_DAY) + 1, 14, 21, 0, SUB_FONT_MENU_WHITE,
               SUB_FONT_ROW_TEXT_ALT);
}

/* The child block, the twin of draw_spouse_block: the frame, the child's hearts,
 * birth year, name and birthday. */
void SubShisanMain::draw_child_block()
{
    if (game_state->stat_get(STAT_CHILD_BORN) == 0)
        return;
    screen_entries_copy(gfx_table->data_by_name("shisan_bir.knsc"),
                        bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(16, 16), 16, 8);
    draw_hearts((u8)heart_count(
                    game_state->inhabitant_friendship_get(
                        game_state->stat_get(STAT_CHILD_IS_GIRL) == 0 ? NPC_CHILD_A : NPC_CHILD_B),
                    0xffff),
                19, 19);
    draw_number((u16)(game_state->stat_get(STAT_CHILD_BIRTH_YEAR) + 1), 19, 20, 1, 1, gfx_table,
                black_digits, 1);
    draw_text(GameState::instance()->child_name, 19, 17, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT,
              1);
    draw_text(
        season_short_names[LANGUAGE_ENGLISH][game_state->stat_get(STAT_CHILD_BIRTHDAY_SEASON)], 25,
        21, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1);
    draw_value(game_state->stat_get(STAT_CHILD_BIRTHDAY_DAY) + 1, 30, 21, 0, SUB_FONT_MENU_WHITE,
               SUB_FONT_ROW_TEXT_ALT);
}

/* The heart row: `count` shisan_heart.knsc cells in a row from tile (x, y) of the
 * BG1 buffer (the partner's and the child's hearts). */
#pragma push
#pragma opt_strength_reduction off

void SubShisanMain::draw_hearts(int count, int x, int y)
{
    int i = 0;
    const char *file_name;
    u16 *screen;

    if (count <= 0)
        return;
    screen = bg_screen_buffers[SUB_LAYER_BG1];
    file_name = "shisan_heart.knsc";
    do {
        screen_entries_copy(gfx_table->data_by_name(file_name), &screen[bg_screen_entry(x, y)], 1,
                            1);
        x++;
    } while (++i < count);
}
#pragma pop
