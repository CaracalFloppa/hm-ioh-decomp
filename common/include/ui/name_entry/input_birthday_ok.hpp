/* input_birthday_ok.hpp: the birthday entry screen's OK button. */
#ifndef IOH_INPUT_BIRTHDAY_OK_HPP
#define IOH_INPUT_BIRTHDAY_OK_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct InputBirthday;

/* The OK button (the game's files call this button both decision and ok): a touch widget showing
 * birthday01, frame 1 while pressed; releasing it confirms the screen's date. The screen builds it
 * (InputBirthday.cpp's constructor). */
struct InputBirthdayOk : MenuWidget {
    InputBirthdayOk(InputBirthday *screen);
    virtual ~InputBirthdayOk();
    virtual bool update(); /* render stays MenuWidget's */
    virtual void press();
    virtual void outside();
    virtual void not_touching();

    void set_enabled(int value);

    bool pressed; /* set by press */
    u8 enabled;   /* set_enabled */
    InputBirthday *screen;
    Cell *cell; /* frame 1 while pressed */
};
IOH_CHECK_OFFSET(InputBirthdayOk, pressed, 0x0E);
IOH_CHECK_OFFSET(InputBirthdayOk, enabled, 0x0F);
IOH_CHECK_OFFSET(InputBirthdayOk, screen, 0x10);
IOH_CHECK_OFFSET(InputBirthdayOk, cell, 0x14);
IOH_CHECK_SIZE(InputBirthdayOk, 0x18);

#endif
