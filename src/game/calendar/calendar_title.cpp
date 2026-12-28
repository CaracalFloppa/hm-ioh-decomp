/* calendar_title.cpp: the calendar screen's month title: the background, the season's two sprites,
 * the date line and the weekday header. */
#include "game/calendar/calendar_title.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/language.hpp"

#include "game/calendar/Calendar.hpp"
#include "game/calendar/game_clock.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/text_tables.hpp"

struct FontNode;

// --------------------
// CONSTANTS
// --------------------

/* weekday_header's middle columns: Monday to Friday (Sunday and Saturday have their own) */
#define CALENDAR_WORKDAYS 5

// --------------------
// FUNCTIONS
// --------------------

/* The background from the calendar's files, then the season's sprites, the date line
 * and the weekday header for today. */
CalendarTitle::CalendarTitle(Calendar *owner) : owner(owner)
{
    /* The background's tiles and palette. */
    static TileFiles s_plate_files = {"calendar00.NCBR", "calendar00.NCLR"};
    XbbTable *table = owner->table_get();

    background = sprite_create_screen_named_sized(
        table->data_by_name(s_plate_files.tiles), table->data_by_name(s_plate_files.palette), 128,
        96, 256, 192, s_plate_files.tiles, s_plate_files.palette, 0, 0);
    background->set_depth(0);
    GameDate date;
    GameDate now;

    game_date_get(&now);
    date = now;
    season_sprites_create(&date, table);
    date_line(&date);
    weekday_header();
}

/* "Year" by language (nothing here reads it; the date line writes ",  Year"). */
static const char *s_year[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "Year",
    /* LANGUAGE_FRENCH */
    "Ann\xA3"
    "e",
    /* LANGUAGE_GERMAN */ ". Jahr",
    /* LANGUAGE_ITALIAN */ "anno",
    /* LANGUAGE_SPANISH */ "a\xC1o",
};

CalendarTitle::~CalendarTitle()
{
    CellSprite::destroy(background);
    for (int i = 0; i < ARRAY_COUNT(season); i++) {
        CellSprite::destroy(season[i]);
    }
}

void CalendarTitle::render()
{
    BillboardDrawList &list = *BillboardDrawList::instance();
    int i;

    list.submit(background);
    for (i = 0; i < ARRAY_COUNT(season); i++) {
        list.submit(season[i]);
    }
}

/* The season's name, ",  Year" and the year (counted from 1, at most 255). */
void CalendarTitle::date_line(GameDate *date)
{
    FontManager *fonts = owner->fonts_get();
    unsigned int year;

    fonts->add_text(season_name_table[date->season], 80, 2, 1, 1, FONT_MENU_YELLOW);
    fonts->add_text(",  Year", 128, 2, 1, 1, FONT_MENU_YELLOW);
    year = date->year + 1;
    if (year >= 255)
        year = 255;
    fonts->add_number(year, 192, 2, 1, 1, FONT_MENU_YELLOW);
}

/* Sunday at the left, Saturday at the right, Monday to Friday between them. */
void CalendarTitle::weekday_header()
{
    /* The weekdays' short names by language: Monday to Friday, then Sunday and Saturday. Only the
     * English ones are read. */
    static const char *s_weekdays[LANGUAGE_COUNT][CALENDAR_WORKDAYS] = {
        /* LANGUAGE_ENGLISH */ {"Mo", "Tu", "We", "Th", "Fr"},
        /* LANGUAGE_FRENCH */ {"Lu", "Ma", "Me", "Je", "Ve"},
        /* LANGUAGE_GERMAN */ {"Mo", "Di", "Mi", "Do", "Fr"},
        /* LANGUAGE_ITALIAN */ {"Lu", "Ma", "Me", "Gi", "Ve"},
        /* LANGUAGE_SPANISH */ {"Lu", "Ma", "Mi", "Ju", "Vi"},
    };
    static const char *s_sunday[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Su",
        /* LANGUAGE_FRENCH */ "Di",
        /* LANGUAGE_GERMAN */ "So",
        /* LANGUAGE_ITALIAN */ "Do",
        /* LANGUAGE_SPANISH */ "Do",
    };
    static const char *s_saturday[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Sa",
        /* LANGUAGE_FRENCH */ "Sa",
        /* LANGUAGE_GERMAN */ "Sa",
        /* LANGUAGE_ITALIAN */ "Sa",
        /* LANGUAGE_SPANISH */ "Sa",
    };
    FontManager *fonts = owner->fonts_get();

    fonts->add_text(s_sunday[LANGUAGE_ENGLISH], 24, 25, 1, 1, FONT_WINDOW);
    fonts->add_text(s_saturday[LANGUAGE_ENGLISH], 216, 25, 1, 1, FONT_BLUE);
    for (int i = 0; i < ARRAY_COUNT(s_weekdays[LANGUAGE_ENGLISH]); i++) {
        fonts->add_text(s_weekdays[LANGUAGE_ENGLISH][i], (i * 32 + 56) & 0xff, 25, 1, 1,
                        FONT_MENU_YELLOW);
    }
}

/* The season's left and right strips under the season's palette. */
void CalendarTitle::season_sprites_create(GameDate *date, XbbTable *gfx_table)
{
    const char *palette;
    const char *left;
    const char *right;
    int i;

    switch (date->season) {
    case SEASON_SPRING:
        left = "calendar_spr_l.NCBR";
        right = "calendar_spr_r.NCBR";
        palette = "calendar_spring.NCLR";
        break;
    case SEASON_SUMMER:
        left = "calendar_sum_l.NCBR";
        right = "calendar_sum_r.NCBR";
        palette = "calendar_summer.NCLR";
        break;
    case SEASON_FALL:
        left = "calendar_aut_l.NCBR";
        right = "calendar_aut_r.NCBR";
        palette = "calendar_autumn.NCLR";
        break;
    case SEASON_WINTER:
        left = "calendar_win_l.NCBR";
        right = "calendar_win_r.NCBR";
        palette = "calendar_winter.NCLR";
        break;
    }

    NNSG2dBinaryFileHeader *palette_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette));
    season[0] = sprite_create_screen_named_sized(gfx_table->data_by_name(left), palette_data, 8, 96,
                                                 16, 192, left, palette, 0, 0);
    season[1] = sprite_create_screen_named_sized(gfx_table->data_by_name(right), palette_data, 248,
                                                 96, 16, 192, right, palette, 0, 0);
    for (i = 0; i < ARRAY_COUNT(season); i++) {
        season[i]->set_depth(0);
    }
}
