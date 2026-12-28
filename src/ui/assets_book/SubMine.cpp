/* SubMine.cpp: the minerals page's upper screen: the rocks smashed, the falls, the digs and the
 * lowest floor reached.
 *
 * The class is in ui/assets_book/SubMine.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubMine.hpp"

#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"

#include "game/game_state/game_state.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// DATA
// --------------------

/* The .bin's path, by language (only the first is read). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubMineral_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubMineral_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubMineral_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubMineral_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubMineral_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The sub screen's BG setup, the .bin and its gfx table, and the four mine stats (rocks
 * smashed, falls, digs, the lowest floor). */
SubMine::SubMine() : SubScreenBase(SUB_SCREEN_BG1)
{
    XbbTable *new_table;
    int size;
    u32 count;
    GameState *state;

    game_state = GameState::instance();
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);
    File loader;
    gfx = (u8 *)loader.load_all(s_gfx_paths[LANGUAGE_ENGLISH]);
    new_table = new ("SubMine.cpp(95)") XbbTable(gfx);
    gfx_table = new_table;
    GXS_LoadBG1Char(gfx_table->data_by_name("menu_up06.kncg"), 0,
                    gfx_table->size_by_name("menu_up06.kncg"));
    GXS_LoadBGPltt(gfx_table->data_by_name("menu_up06.kncl"), 0x60,
                   gfx_table->size_by_name("menu_up06.kncl"));
    size = gfx_table->size_by_name("mineral_up.knsc");
    MIi_CpuCopy32(gfx_table->data_by_name("mineral_up.knsc"), bg_screen_buffers[SUB_LAYER_BG1],
                  size);
    GXS_LoadBG3Scr(gfx_table->data_by_name("mineral_up_bg.knsc"), 0,
                   gfx_table->size_by_name("mineral_up_bg.knsc"));
    state = GameState::instance();
    count = state->stat_get(STAT_ROCKS_SMASHED);
    draw_value(count, 26, 6, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    count = state->stat_get(STAT_MINE_FALLEN);
    draw_value(count, 26, 10, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    count = state->stat_get(STAT_MINE_DUG);
    draw_value(count, 26, 14, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
    count = state->stat_get(STAT_MINE_LOWEST_FLOOR);
    draw_value(count, 26, 19, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);
}

/* The gfx table and the .bin, then the base classes; delete returns the object to its pool
 * (ObjectNode's operator delete). */
SubMine::~SubMine()
{
    delete gfx_table;
    delete gfx;
}

/* Scroll BG3 and show BG0, BG1, BG3 and the sprites on the sub screen. */
bool SubMine::update()
{
    SubBgScroll::update();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    return true;
}

/* Nothing to render. */
void SubMine::render()
{
}

/* Set BG3's scroll and upload the BG screen buffers the base marked dirty. */
void SubMine::vblank()
{
    SubBgScroll::vblank();
    if (bg_mask & SUB_SCREEN_BG0)
        GXS_LoadBG0Scr(bg_screen_buffers[SUB_LAYER_BG0], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG1)
        GXS_LoadBG1Scr(bg_screen_buffers[SUB_LAYER_BG1], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG2)
        GXS_LoadBG2Scr(bg_screen_buffers[SUB_LAYER_BG2], 0, BG_SCREEN_VISIBLE_BYTES);
    if (bg_mask & SUB_SCREEN_BG3)
        GXS_LoadBG3Scr(bg_screen_buffers[SUB_LAYER_BG3], 0, BG_SCREEN_VISIBLE_BYTES);
}
