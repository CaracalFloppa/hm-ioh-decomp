/* SubFontManager: text and numbers on the upper screen (its BG0 or BG1), in the colors of
 * rom/console/UpperFontPlt.bin. The Sub* screens derive from it. */
#ifndef IOH_SUBFONTMANAGER_HPP
#define IOH_SUBFONTMANAGER_HPP

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/text/Font.hpp"

/* The upper screen's font palettes draw_text and draw_value load, by their .kncl names in
 * rom/console/UpperFontPlt.bin (sub_font_palette_names). */
enum SubFontPalette {
    SUB_FONT_WINDOW, /* the window palette the constructor loads */
    SUB_FONT_MENU_YELLOW,
    SUB_FONT_MENU_WHITE,
    SUB_FONT_MENU_ORANGE,
    SUB_FONT_BLACKBACK_GOLD,
    SUB_FONT_BLACKBACK_WHITE,
    SUB_FONT_BLUE,
    SUB_FONT_BLUE02,
    SUB_FONT_GREEN,
    SUB_FONT_MENU_WHITE_RED,
    SUB_FONT_MENU_YELLOW_PALE,
    SUB_FONT_MENU_YELLOW_RED,
    SUB_FONT_RED,
    SUB_FONT_WINDOW_BLUE,
    SUB_FONT_WINDOW_RED,
    SUB_FONT_EVENT_TITLE,
    SUB_FONT_PALETTE_COUNT,
};

/* The sub screen's BG palette rows draw_text and draw_value load a font palette into (the glyphs'
 * screen entries use that row): row 0 holds the constructor's window palette, and a screen shows
 * its text colors beside it in rows 1 and 2 (a palette loaded into a row recolors the text drawn
 * earlier in that row). */
enum SubFontRow {
    SUB_FONT_ROW_WINDOW,   /* the window palette's row */
    SUB_FONT_ROW_TEXT,     /* the screen's text color (mostly SUB_FONT_MENU_YELLOW) */
    SUB_FONT_ROW_TEXT_ALT, /* its second text color (SUB_FONT_MENU_WHITE titles and names) */
};

struct SubFontManager {
    SubFontManager();
    virtual ~SubFontManager();
    /* One line of text at tile (x, y), loading the font palette `palette` into BG palette row `row`
     * (a SubFontRow; x and y are u8: the callers mask them and the definition wraps x at 0xFF);
     * `on_bg0`: Font::glyph_blit's, BG0's characters and screen entries (else BG1's characters
     * only). */
    void draw_text(const char *text, u8 x, u8 y, u8 palette, u8 row, u8 on_bg0);
    /* A decimal number at tile (x, y), loading the font palette `palette` into BG palette
     * row `row` (a SubFontRow; `unused` is never read: every caller passes 0). */
    void draw_value(u32 value, u8 x, u8 y, int unused, u8 palette, u8 row);

    Font *text_font;          /* its own renderer */
    s32 glyph_cursor;         /* the character slot of the next glyph (Font::glyph_blit's index) */
    u8 *font_gfx;             /* the image of rom/console/UpperFontPlt.bin, the palettes */
    XbbTable *font_gfx_table; /* the table over it, to find a palette by name */
};

IOH_CHECK_OFFSET(SubFontManager, text_font, 0x04);
IOH_CHECK_OFFSET(SubFontManager, glyph_cursor, 0x08);
IOH_CHECK_OFFSET(SubFontManager, font_gfx, 0x0C);
IOH_CHECK_OFFSET(SubFontManager, font_gfx_table, 0x10);
IOH_CHECK_SIZE(SubFontManager, 0x14);

#endif
