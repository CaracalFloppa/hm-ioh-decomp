/* InputBirthdaySeason.hpp: the birthday entry screen's four season buttons. */
#ifndef IOH_INPUTBIRTHDAYSEASON_HPP
#define IOH_INPUTBIRTHDAYSEASON_HPP

#include "common/types.h"

#include "ui/name_entry/input_birthday_button.hpp"

struct CellSprite;
struct InputBirthday;

/* The season buttons' places (pixels): the first one's x, the step to the next, and their y. */
#define BIRTHDAY_SEASON_FIRST_X 40
#define BIRTHDAY_SEASON_SPACING 48
#define BIRTHDAY_SEASON_Y 40

/* A season button: the season's picture (birthday_<season>.NCBR/.NCLR). */
struct InputBirthdaySeason : InputBirthdayButton {
    InputBirthdaySeason();
    virtual ~InputBirthdaySeason();
    virtual void render();
    virtual void apply();
    virtual u16 cursor_sequence();
    virtual int cursor_x();
    virtual int cursor_y();

    void init(InputBirthday *screen, int index);
    u8 x();
    u8 y();

    /* The four season buttons of `screen` (called by the screen's constructor). */
    static InputBirthdaySeason *array_create(InputBirthday *screen);

    s8 index; /* 0 spring .. 3 winter */
    CellSprite *sprite;
};
IOH_CHECK_OFFSET(InputBirthdaySeason, index, 0x18);
IOH_CHECK_OFFSET(InputBirthdaySeason, sprite, 0x1C);
IOH_CHECK_SIZE(InputBirthdaySeason, 0x20);

#endif
