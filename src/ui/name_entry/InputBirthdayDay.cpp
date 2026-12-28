/* InputBirthdayDay.cpp: the birthday entry screen's thirty day buttons, each the day's number in
 * glyphs on a 7-column grid, which hand their day to the screen when pressed.
 *
 * The class is in ui/name_entry/InputBirthdayDay.hpp. */
#include "ui/name_entry/InputBirthdayDay.hpp"

#include "common/heap.h"

#include "game/calendar/game_clock.hpp"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/text_tables.hpp"

#include "ui/name_entry/input_birthday_date.hpp"
#include "ui/name_entry/InputBirthday.hpp"

// --------------------
// FUNCTIONS
// --------------------

InputBirthdayDay::InputBirthdayDay()
{
}

/* Destructor; releases the digit glyphs. */
InputBirthdayDay::~InputBirthdayDay()
{
    Font *font;

    font = screen_get()->font_get();
    font->glyph_release(&ones);
    if (index >= FIRST_TWO_DIGIT_DAY - 1) {
        font->glyph_release(&tens);
    }
}

/* Draw the digits. */
void InputBirthdayDay::render()
{
    BillboardDrawList &list = *BillboardDrawList::instance();

    list.submit(&ones);
    if (index < FIRST_TWO_DIGIT_DAY - 1)
        return;
    list.submit(&tens);
}

/* The thirty day buttons of `screen`. */
InputBirthdayDay *InputBirthdayDay::array_create(InputBirthday *screen)
{
    signed char i;
    InputBirthdayDay *days = new ("InputBirthdayDay.cpp(93)") InputBirthdayDay[SEASON_DAY_COUNT];
    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        days[i].init(screen, i);
    }
    return days;
}

/* The day's screen, index, grid cell, digit glyphs and touch rectangle. */
void InputBirthdayDay::init(InputBirthday *screen, int index)
{
    Font *font;
    short glyph;
    unsigned char token_kind;
    int digit;

    screen_set(screen);
    this->index = index;
    column = this->index % DAYS_PER_WEEK;
    row = this->index / DAYS_PER_WEEK;

    font = screen_get()->font_get();

    digit = (this->index + 1) % 10;
    font->text_token_decode((unsigned char *)digit_text_tokens[digit], &glyph, &token_kind);
    font->glyph_sprite_create(&ones, glyph, 1, (u8)(x() + BIRTHDAY_DIGIT_WIDTH), y(),
                              FONT_MENU_YELLOW, 0);
    ones.set_depth(2);

    if (this->index + 1 >= FIRST_TWO_DIGIT_DAY) {
        digit = (this->index + 1) / 10;
        font->text_token_decode((unsigned char *)digit_text_tokens[digit], &glyph, &token_kind);
        font->glyph_sprite_create(&tens, glyph, 1, x(), y(), FONT_MENU_YELLOW, 0);
        tens.set_depth(2);
    }

    rect_set(x(), y(), BIRTHDAY_DAY_SIZE, BIRTHDAY_DAY_SIZE);
}

/* Set the screen's day. */
void InputBirthdayDay::apply()
{
    screen_get()->date_get()->day_set(index);
}

/* The cursor's shape (its sequence). */
u16 InputBirthdayDay::cursor_sequence()
{
    return BIRTHDAY_CURSOR_DAY;
}

/* The cursor's x. */
int InputBirthdayDay::cursor_x()
{
    return x() + BIRTHDAY_DAY_SIZE / 2;
}

/* The cursor's y. */
int InputBirthdayDay::cursor_y()
{
    return y() + BIRTHDAY_DAY_SIZE / 2;
}

/* The button's x. */
u8 InputBirthdayDay::x()
{
    return column * BIRTHDAY_COLUMN_STEP + BIRTHDAY_GRID_X;
}

/* The button's y. */
u8 InputBirthdayDay::y()
{
    return row * BIRTHDAY_ROW_STEP + BIRTHDAY_GRID_Y;
}
