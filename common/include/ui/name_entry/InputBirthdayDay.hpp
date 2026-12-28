/* InputBirthdayDay.hpp: the birthday entry screen's thirty day buttons. */
#ifndef IOH_INPUTBIRTHDAYDAY_HPP
#define IOH_INPUTBIRTHDAYDAY_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/name_entry/input_birthday_button.hpp"

struct InputBirthday;

/* The day buttons' grid (pixels): the first button's corner, the step to the next column and row, a
 * button's square; a digit's width (the ones digit sits right of the tens). */
#define BIRTHDAY_GRID_X 24
#define BIRTHDAY_GRID_Y 64
#define BIRTHDAY_COLUMN_STEP 32
#define BIRTHDAY_ROW_STEP 24
#define BIRTHDAY_DAY_SIZE 16
#define BIRTHDAY_DIGIT_WIDTH 8
#define FIRST_TWO_DIGIT_DAY 10 /* the first day with a tens digit */

/* A day button: the day's number in glyphs on a 7-column grid. */
struct InputBirthdayDay : InputBirthdayButton {
    InputBirthdayDay();
    virtual ~InputBirthdayDay();
    virtual void render();
    virtual void apply();
    virtual u16 cursor_sequence();
    virtual int cursor_x();
    virtual int cursor_y();

    void init(InputBirthday *screen, int index);
    u8 x();
    u8 y();

    /* The thirty day buttons of `screen` (called by the screen's constructor). */
    static InputBirthdayDay *array_create(InputBirthday *screen);

    s8 index;        /* 0 .. 29, the day - 1 */
    s8 column;       /* index % DAYS_PER_WEEK */
    s8 row;          /* index / DAYS_PER_WEEK */
    CellSprite ones; /* the units digit */
    CellSprite tens; /* the tens digit, days 10 .. 30 (index >= 9) */
};
IOH_CHECK_OFFSET(InputBirthdayDay, index, 0x18);
IOH_CHECK_OFFSET(InputBirthdayDay, column, 0x19);
IOH_CHECK_OFFSET(InputBirthdayDay, row, 0x1A);
IOH_CHECK_OFFSET(InputBirthdayDay, ones, 0x1C);
IOH_CHECK_OFFSET(InputBirthdayDay, tens, 0xB0);
IOH_CHECK_SIZE(InputBirthdayDay, 0x144);

#endif
