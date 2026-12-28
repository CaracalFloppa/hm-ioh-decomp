/* input_birthday_button.hpp: the button the birthday entry screen's season and day buttons derive
 * from. */
#ifndef IOH_INPUT_BIRTHDAY_BUTTON_HPP
#define IOH_INPUT_BIRTHDAY_BUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct InputBirthday;

/* The cursor's shapes: the sequences of birthday_cursor.NANR. */
enum BirthdayCursor {
    BIRTHDAY_CURSOR_DAY = 0,
    BIRTHDAY_CURSOR_SEASON = 1,
};

/* A season or day button: a touch widget (MenuWidget, ui/menu_widget.hpp) that, when pressed, takes
 * the screen's cursor and applies its choice. The season and day buttons supply the four choice
 * functions. */
struct InputBirthdayButton : MenuWidget {
    InputBirthdayButton();
    virtual ~InputBirthdayButton();
    virtual bool update();
    virtual void press();              /* take the cursor */
    virtual void apply() = 0;          /* hand the choice to the screen */
    virtual u16 cursor_sequence() = 0; /* a BirthdayCursor */
    virtual int cursor_x() = 0;
    virtual int cursor_y() = 0;

    void clear_cursor();
    InputBirthday *screen_get();
    void screen_set(InputBirthday *screen);
    void set_enabled(int value);

    u8 enabled; /* 1 from the constructor; set_enabled */
    InputBirthday *screen;
    Cell *cursor; /* the screen's cursor cell while this button has it */
};
IOH_CHECK_OFFSET(InputBirthdayButton, enabled, 0x0E);
IOH_CHECK_OFFSET(InputBirthdayButton, screen, 0x10);
IOH_CHECK_OFFSET(InputBirthdayButton, cursor, 0x14);
IOH_CHECK_SIZE(InputBirthdayButton, 0x18);

#endif
