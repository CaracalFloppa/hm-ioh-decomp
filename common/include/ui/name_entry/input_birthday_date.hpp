/* input_birthday_date.hpp: the birthday entry screen's chosen date. */
#ifndef IOH_INPUT_BIRTHDAY_DATE_HPP
#define IOH_INPUT_BIRTHDAY_DATE_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

struct Font;
struct InputBirthday;

/* The chosen date: the day and season, -1 until chosen, and the glyphs that show them. The day is
 * 0..29 (the day - 1), the season 0 spring .. 3 winter. The screen builds it (InputBirthday.cpp's
 * constructor). */
struct InputBirthdayDate {
    InputBirthdayDate(InputBirthday *screen);
    virtual ~InputBirthdayDate();

    void render();
    bool is_chosen();      /* the day and the season */
    void init(Font *font); /* empty */
    void day_set(int day);
    void season_set(int season);
    int season_get();
    int day_get();

    s8 day;    /* -1 until chosen; the day number's index */
    s8 season; /* -1 until chosen; 0 spring .. 3 winter */
    InputBirthday *screen;
    CellSprite day_ones;         /* the day number's units glyph */
    CellSprite day_tens;         /* the tens glyph, days 10..30 */
    CellSprite season_glyphs[9]; /* one glyph per character of the season name */
};
IOH_CHECK_OFFSET(InputBirthdayDate, day, 0x04);
IOH_CHECK_OFFSET(InputBirthdayDate, season, 0x05);
IOH_CHECK_OFFSET(InputBirthdayDate, screen, 0x08);
IOH_CHECK_OFFSET(InputBirthdayDate, day_ones, 0x0C);
IOH_CHECK_OFFSET(InputBirthdayDate, day_tens, 0xA0);
IOH_CHECK_OFFSET(InputBirthdayDate, season_glyphs, 0x134);
IOH_CHECK_SIZE(InputBirthdayDate, 0x668);

#endif
