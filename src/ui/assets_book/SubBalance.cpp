/* SubBalance.cpp: the balance sheet's upper screen: the ranch's name and the income and expenses of
 * the last four seasons.
 *
 * The class is in ui/assets_book/SubBalance.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/SubBalance.hpp"

#include <nitro/gx/struct_2d.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/mi/memory.h>
#include <string.h>

#include "common/heap.h"
#include "common/language.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/sprite/screen_entries_copy.hpp"

#include "ui/sub_screen_base.hpp"

// --------------------
// TYPES
// --------------------

/* The season tile names, spring to winter. */
struct SeasonTileNames {
    const char *names[4];
};

// --------------------
// DATA
// --------------------

/* Per language (US, French, German, Italian, Spanish): the panel's .bin and what the ranch name is
 * joined with in the title; this build reads the US entries. */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/SubBalance_US.bin",
    /* LANGUAGE_FRENCH */ "rom/console/SubBalance_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/SubBalance_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/SubBalance_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/SubBalance_Spa.bin",
};
static const char *const ranch_name_affixes[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ " Ranch",
    /* LANGUAGE_FRENCH */ "Ferme ",
    /* LANGUAGE_GERMAN */ " Ranch",
    /* LANGUAGE_ITALIAN */ "Ranch ",
    /* LANGUAGE_SPANISH */ "Granja ",
};

// --------------------
// FUNCTIONS
// --------------------

/* Set up the sub screen's BGs, load the panel's .bin, draw the ranch name with its
 * ranch_name_affixes word and one row per season of the last year (newest first): the year, the
 * season's income and its expenses. */
SubBalance::SubBalance() : SubScreenBase(SUB_SCREEN_BG1 | SUB_SCREEN_BG2)
{
    game_state = GameState::instance();

    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG2Priority(0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000);
    G2S_SetBG3Priority(2);

    File archive;
    gfx = static_cast<u8 *>(archive.load_all(s_gfx_paths[LANGUAGE_ENGLISH]));
    gfx_table = new ("SubBalance.cpp(113)") XbbTable(gfx);

    const GXCharFmt16 *characters;
    const GXRgb *palette;
    const GXScrFmtText *screen;
    GXScrFmtText *blit_screen;
    characters = static_cast<const GXCharFmt16 *>(gfx_table->data_by_name("menu_up05.kncg"));
    int size = gfx_table->size_by_name("menu_up05.kncg");
    GXS_LoadBG1Char(characters, 0, size);

    palette = static_cast<const GXRgb *>(gfx_table->data_by_name("menu_up05.kncl"));
    size = gfx_table->size_by_name("menu_up05.kncl");
    GXS_LoadBGPltt(palette, 0x60, size);

    size = gfx_table->size_by_name("syushi_up00.knsc");
    screen = static_cast<const GXScrFmtText *>(gfx_table->data_by_name("syushi_up00.knsc"));
    MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG1], size);

    size = gfx_table->size_by_name("syushi_up01.knsc");
    screen = static_cast<const GXScrFmtText *>(gfx_table->data_by_name("syushi_up01.knsc"));
    MIi_CpuCopy32(screen, bg_screen_buffers[SUB_LAYER_BG2], size);

    screen = static_cast<const GXScrFmtText *>(gfx_table->data_by_name("syushi_up_bg.knsc"));
    size = gfx_table->size_by_name("syushi_up_bg.knsc");
    GXS_LoadBG3Scr(screen, 0, size);

    {
        const char *label = ranch_name_affixes[LANGUAGE_ENGLISH];
        const char *name = GameState::instance()->ranch_name;
        char *title = new ("SubBalance.cpp(160)") char[strlen(name) + strlen(label) + 1];
        strcpy(title, name);
        strcat(title, label);
        draw_text(title, 2, 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT, 1);
        delete[] title;
    }

    unsigned long display_year;
    int seasons_this_year;
    int line_y;
    int year_adjustment;
    int rows_drawn;
    unsigned long year;
    int year_y;
    int income_y;
    int expense_y;
    int day;
    int row;
    int season;
    int divider_y;
    int season_y;
    GameDate date;
    game_date_get(&date);
    year = date.year;
    day = date.day;
    line_y = 4;
    year_y = 5;
    income_y = 4;
    year_adjustment = 0;
    rows_drawn = 0;
    const SeasonTileNames season_tiles = {{
        "syushi_up_spring.knsc",
        "syushi_up_summer.knsc",
        "syushi_up_autumn.knsc",
        "syushi_up_winter.knsc",
    }};
    expense_y = 6;

    Clock *now = game_clock_get();
    static const Clock turnover = {{DAY_START_HOUR, 0}};
    int turnover_seconds = game_clock_hhmm_to_seconds(turnover.v);
    bool before_turnover = turnover_seconds > game_clock_hhmm_to_seconds(now->v);
    season = game_date_season_get();
    if (day == 0 && before_turnover) {
        if (season != 0)
            season = game_date_season_get() - 1;
        else {
            season = SEASON_WINTER;
            --year;
        }
    }

    display_year = year;
    ++display_year;
    int last_year = -1;
    seasons_this_year = season;
    ++seasons_this_year;
    divider_y = 3;
    season_y = 4;

    /* The four seasons up to this one, newest first: the rows past spring belong to the year
     * before, and year 1 has none. */
    for (row = 0; row < SEASON_COUNT; ++row) {
        if (row >= seasons_this_year && year == 0)
            continue;

        if (row > 0) {
            blit_screen =
                static_cast<GXScrFmtText *>(gfx_table->data_by_name("syushi_up_line.knsc"));
            screen_entries_copy(blit_screen,
                                bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(0, divider_y),
                                32, 1);
        }

        blit_screen =
            static_cast<GXScrFmtText *>(gfx_table->data_by_name(season_tiles.names[season]));
        screen_entries_copy(blit_screen,
                            bg_screen_buffers[SUB_LAYER_BG1] + bg_screen_entry(0, season_y), 32, 4);

        unsigned long value = display_year + year_adjustment;
        if (value >= 255)
            value = 255;
        draw_value(value, 4, static_cast<u8>(year_y), 0, SUB_FONT_MENU_YELLOW, SUB_FONT_ROW_TEXT);

        /* A season's totals gain a day only at night (ledger_season_add, from
         * Player::night_sleep_apply): the newest row leaves out today, which the day
         * list below already shows. */
        LedgerEntry *record = GameState::instance()->ledger_season(season);
        draw_value(record->income, 27, static_cast<u8>(income_y), 0, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT);
        record = GameState::instance()->ledger_season(season);
        draw_value(record->expense, 27, static_cast<u8>(expense_y), 0, SUB_FONT_MENU_YELLOW,
                   SUB_FONT_ROW_TEXT);

        line_y += 5;
        divider_y += 5;
        season_y += 5;
        year_y += 5;
        income_y += 5;
        expense_y += 5;
        if (--season < 0) {
            year_adjustment = last_year;
            season = SEASON_WINTER;
        }
        ++rows_drawn;
    }

    if (rows_drawn > 1) {
        blit_screen =
            static_cast<GXScrFmtText *>(gfx_table->data_by_name("syushi_up_line_bottom.knsc"));
        screen_entries_copy(blit_screen,
                            bg_screen_buffers[SUB_LAYER_BG1] +
                                (bg_screen_entry(0, line_y) - BG_SCREEN_WIDTH),
                            32, 1);
    }
}

/* The gfx table and the .bin, then the base classes; delete returns the object to its pool
 * (ObjectNode's operator delete). */
SubBalance::~SubBalance()
{
    delete gfx_table;
    delete gfx;
}

/* Scroll BG3. */
bool SubBalance::update()
{
    SubBgScroll::update();
    return true;
}

/* Nothing to render. */
void SubBalance::render()
{
}

/* Set BG3's scroll and upload the BG screen buffers the base marked dirty. */
void SubBalance::vblank()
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
