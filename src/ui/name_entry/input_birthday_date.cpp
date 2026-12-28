/* input_birthday_date.cpp: the birthday entry screen's chosen date: the day and the season the
 * buttons hand over, and the glyphs that show them.
 *
 * The class is in ui/name_entry/input_birthday_date.hpp. */
#include "ui/name_entry/input_birthday_date.hpp"

#include <string.h>

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/text_tables.hpp"

#include "ui/name_entry/InputBirthday.hpp"
#include "ui/name_entry/InputBirthdayDay.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor; nothing chosen yet. */
InputBirthdayDate::InputBirthdayDate(InputBirthday *screen)
{
    this->screen = screen;
    init(screen->font_get());
    day = -1;
    season = -1;
}

/* Destructor; releases the day's and the season's glyphs. */
InputBirthdayDate::~InputBirthdayDate()
{
    Font *font;
    unsigned int i;

    font = screen->font_get();
    if (day != -1) {
        font->glyph_release(&day_ones);
        if (day + 1 >= FIRST_TWO_DIGIT_DAY) {
            font->glyph_release(&day_tens);
        }
    }
    if (season != -1) {
        for (i = 0; i < strlen(season_name_table[season]); i++) {
            font->glyph_release(&season_glyphs[i]);
        }
    }
}

/* Submit the day's glyphs (the tens from day 10 on) and the season name's to the
 * billboard draw list. */
void InputBirthdayDate::render()
{
    BillboardDrawList &list = *BillboardDrawList::instance();
    unsigned int i;

    if (day != -1) {
        list.submit(&day_ones);
        if (day + 1 >= FIRST_TWO_DIGIT_DAY) {
            list.submit(&day_tens);
        }
    }
    if (season == -1) {
        return;
    }
    for (i = 0; i < strlen(season_name_table[season]); i++) {
        list.submit(&season_glyphs[i]);
    }
}

/* Whether both the day and the season are chosen. */
bool InputBirthdayDate::is_chosen()
{
    return day != -1 && season != -1;
}

/* Does nothing. The constructor calls it with the screen's font. */
void InputBirthdayDate::init(Font *font)
{
}

/* Choose day `day` (0 .. 29): release the old number's glyphs, build the new
 * number's. */
void InputBirthdayDate::day_set(int day)
{
    Font *font;
    short glyph;
    unsigned char token_kind;

    if (this->day == day) {
        return;
    }
    font = screen->font_get();
    if (this->day != -1) {
        font->glyph_release(&day_ones);
        if (this->day + 1 >= FIRST_TWO_DIGIT_DAY) {
            font->glyph_release(&day_tens);
        }
    }
    this->day = day;

    font->text_token_decode((unsigned char *)digit_text_tokens[(this->day + 1) % 10], &glyph,
                            &token_kind);
    font->glyph_sprite_create(&day_ones, glyph, 1, 208, 16, FONT_MENU_YELLOW, 0);
    day_ones.set_depth(2);
    if (this->day + 1 >= FIRST_TWO_DIGIT_DAY) {
        font->text_token_decode((unsigned char *)digit_text_tokens[(this->day + 1) / 10], &glyph,
                                &token_kind);
        font->glyph_sprite_create(&day_tens, glyph, 1, 200, 16, FONT_MENU_YELLOW, 0);
        day_tens.set_depth(2);
    }
}

/* Choose season `season` (0 spring .. 3 winter): release the old name's glyphs,
 * build the new name's, one glyph per character. */
void InputBirthdayDate::season_set(int season)
{
    Font *font;
    int j;
    int i;
    short glyph;
    unsigned char token_kind;

    if (this->season == season) {
        return;
    }
    font = screen->font_get();
    if (this->season != -1) {
        for (i = 0; i < strlen(season_name_table[this->season]); i++) {
            font->glyph_release(&season_glyphs[i]);
        }
    }
    this->season = season;

    for (j = 0; j < strlen(season_name_table[this->season]); j++) {
        font->text_token_decode((unsigned char *)season_name_table[this->season] + j, &glyph,
                                &token_kind);
        font->glyph_sprite_create(&season_glyphs[j], glyph, 1, j * 16 / 2 + 104, 16,
                                  FONT_MENU_YELLOW, 0);
        season_glyphs[j].set_depth(2);
    }
}

/* The chosen season, -1 until chosen. */
int InputBirthdayDate::season_get()
{
    return season;
}

/* The chosen day (0 .. 29, the day number - 1), -1 until chosen. */
int InputBirthdayDate::day_get()
{
    return day;
}
