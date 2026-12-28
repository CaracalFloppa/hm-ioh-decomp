/* calendar_return_button.hpp: the calendar screen's return button. */
#ifndef IOH_CALENDAR_RETURN_BUTTON_HPP
#define IOH_CALENDAR_RETURN_BUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Calendar;
struct Cell;

/* The return button, a touch widget (MenuWidget, menu_widget.hpp). Built and owned by Calendar:
 * released inside its rect after a press, it asks the calendar to close. */
struct CalendarReturnButton : MenuWidget {
    CalendarReturnButton(Calendar *owner);
    virtual ~CalendarReturnButton();
    virtual bool update();
    virtual void press();
    virtual void outside();
    virtual void not_touching();

    bool pressed;
    Calendar *owner;
    Cell *cell; /* the Return button */
};

IOH_CHECK_OFFSET(CalendarReturnButton, pressed, 0x0E);
IOH_CHECK_OFFSET(CalendarReturnButton, owner, 0x10);
IOH_CHECK_OFFSET(CalendarReturnButton, cell, 0x14);
IOH_CHECK_SIZE(CalendarReturnButton, 0x18);

#endif
