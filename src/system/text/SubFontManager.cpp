/* SubFontManager.cpp: text and numbers on the upper screen, the base of the Sub* screens.
 *
 * The class is in system/text/SubFontManager.hpp. */
#include "system/filesystem/File.hpp"
#include "system/text/SubFontManager.hpp"

#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <string.h>

#include "common/heap.h"

#include "system/debug/debug_print.hpp"
#include "system/filesystem/xbb_file.hpp"

// --------------------
// CONSTANTS
// --------------------

/* draw_value's first digit place: a u32's top decimal place (its 10th digit, counted from 0 at the
 * right) and that place's value. */
#define U32_TOP_PLACE 9
#define U32_TOP_PLACE_VALUE 1000000000

// --------------------
// DATA
// --------------------

/* The upper screen's font palettes (rom/console/UpperFontPlt.bin's .kncl names), by the palette
 * index draw_text and draw_value take. */
const char *sub_font_palette_names[SUB_FONT_PALETTE_COUNT] = {
    /* SUB_FONT_WINDOW */ "window.kncl",
    /* SUB_FONT_MENU_YELLOW */ "font_menu_yellow.kncl",
    /* SUB_FONT_MENU_WHITE */ "font_menu_white.kncl",
    /* SUB_FONT_MENU_ORANGE */ "font_menu_orange.kncl",
    /* SUB_FONT_BLACKBACK_GOLD */ "font_blackback_gold.kncl",
    /* SUB_FONT_BLACKBACK_WHITE */ "font_blackback_white.kncl",
    /* SUB_FONT_BLUE */ "font_blue.kncl",
    /* SUB_FONT_BLUE02 */ "font_blue02.kncl",
    /* SUB_FONT_GREEN */ "font_green.kncl",
    /* SUB_FONT_MENU_WHITE_RED */ "font_menu_white_red.kncl",
    /* SUB_FONT_MENU_YELLOW_PALE */ "font_menu_yellow_pale.kncl",
    /* SUB_FONT_MENU_YELLOW_RED */ "font_menu_yellow_red.kncl",
    /* SUB_FONT_RED */ "font_red.kncl",
    /* SUB_FONT_WINDOW_BLUE */ "font_window_blue.kncl",
    /* SUB_FONT_WINDOW_RED */ "font_window_red.kncl",
    /* SUB_FONT_EVENT_TITLE */ "font_event_title.kncl",
};

// --------------------
// FUNCTIONS
// --------------------

/* Set BG0 of the sub screen up, make the font renderer, load UpperFontPlt.bin
 * with its XBB table and upload the window palette. */
SubFontManager::SubFontManager()
{
    glyph_cursor = 0;

    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(0);

    text_font = new ("SubFontManager.cpp(58)") Font;

    File file;

    font_gfx = (u8 *)file.load_all("rom/console/UpperFontPlt.bin");

    font_gfx_table = new ("SubFontManager.cpp(62)") XbbTable(font_gfx);

    GXS_LoadBGPltt(font_gfx_table->data_by_name("window.kncl"), 0,
                   font_gfx_table->size_by_name("window.kncl"));

    debug_print_mode(1);
}

/* Delete the renderer, free the file image and delete its XBB table. */
SubFontManager::~SubFontManager()
{
    delete text_font;
    delete[] font_gfx;
    delete font_gfx_table;
}

/* Draw a line of text on the sub screen with the selected font palette. */
void SubFontManager::draw_text(const char *text, u8 x, u8 y, u8 palette, u8 row, u8 on_bg0)
{
    const GXRgb *palette_data =
        static_cast<const GXRgb *>(font_gfx_table->data_by_name(sub_font_palette_names[palette]));
    const int palette_size = font_gfx_table->size_by_name(sub_font_palette_names[palette]);
    GXS_LoadBGPltt(palette_data, row * 32, palette_size);

    size_t remaining = strlen(text);
    do {
        s16 token = 0;
        u8 width = 0;
        text_font->text_token_decode((u8 *)text, &token, &width);
        text_font->glyph_blit(token, width, x, y, row, glyph_cursor, on_bg0);
        /* An @ code decodes with width 0, so text never advances and the loop never ends: plain
         * glyphs only (s_no_message's @w would hang it). */
        const u8 advance = width;
        ++glyph_cursor;
        x += advance;
        text += advance;
        remaining -= advance;
    } while (remaining != 0);
}

/* `value` in decimal, its last digit at tile (x, y): the digits from the 1e9 place down with the
 * leading zeros dropped (0 draws one "0"), each glyph at the next cursor cell, then the font
 * palette `palette` into BG palette row `row`. */
#pragma push
#pragma optimization_level 4
void SubFontManager::draw_value(u32 value, u8 x, u8 y, int unused, u8 palette, u8 row)
{
    s16 token;
    u8 width;
    u32 remaining;
    int divisor;
    int place;
    int digit;

    text_font->text_token_decode((u8 *)"0", &token, &width);
    if (value != 0) {
        remaining = value;
        divisor = U32_TOP_PLACE_VALUE;
        place = U32_TOP_PLACE;
        do {
            if (divisor <= value) {
                digit = remaining / divisor;
                text_font->glyph_blit((s16)(token + digit), width, x - place * width, y, row,
                                      glyph_cursor, 1);
                remaining -= divisor * digit;
                glyph_cursor++;
            }
            divisor /= 10;
            place--;
        } while (divisor > 0);
    } else {
        text_font->glyph_blit(token, width, x, y, row, glyph_cursor, 1);
        glyph_cursor++;
    }
    GXS_LoadBGPltt(font_gfx_table->data_by_name(sub_font_palette_names[palette]), row << 5,
                   font_gfx_table->size_by_name(sub_font_palette_names[palette]));
}
#pragma pop
