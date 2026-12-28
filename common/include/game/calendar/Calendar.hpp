/* Calendar.hpp: the calendar screen. Calendar also owns the day panel (SubCalendar,
 * game/calendar/SubCalendar.hpp), the month title (game/calendar/calendar_title.hpp), the return
 * button (game/calendar/calendar_return_button.hpp) and the day buttons
 * (game/calendar/CalendarDay.hpp). */
#ifndef IOH_CALENDAR_HPP
#define IOH_CALENDAR_HPP

#include "common/types.h"

#include "game/calendar/SubCalendar.hpp"

#include "system/objects/object_node.hpp"
#include "system/text/FontManager.hpp"

struct CalendarDay;
struct CalendarReturnButton;
struct CalendarTitle;
struct Cell;
struct FieldScene;
struct XbbTable;

/* The calendar screen. */
struct Calendar : ObjectNode {
    Calendar(FieldScene *owner);
    virtual ~Calendar();
    virtual bool update(); /* the days and the return button */
    virtual void render(); /* the days, the title and the labels */

    void request_close();
    void cursor_create();
    Cell *select_day(CalendarDay *day);
    XbbTable *table_get();
    FontManager *fonts_get();

    SubCalendar *panel; /* the day panel on the top screen */
    CalendarTitle *title;
    CalendarDay *days; /* thirty (CalendarDay::array_create) */
    CalendarReturnButton *return_button;
    FieldScene *owner;       /* the scene that opened the calendar */
    XbbTable *gfx_table;     /* over gfx */
    FontManager *fonts;      /* the day numbers, the date line and the weekday header */
    u8 *gfx;                 /* rom/console/calendar.bin */
    CalendarDay *chosen_day; /* the day the cursor is on */
    Cell *cursor;            /* the cursor's cell */
};
IOH_CHECK_OFFSET(Calendar, panel, 0x14);
IOH_CHECK_OFFSET(Calendar, title, 0x18);
IOH_CHECK_OFFSET(Calendar, days, 0x1C);
IOH_CHECK_OFFSET(Calendar, return_button, 0x20);
IOH_CHECK_OFFSET(Calendar, owner, 0x24);
IOH_CHECK_OFFSET(Calendar, gfx_table, 0x28);
IOH_CHECK_OFFSET(Calendar, fonts, 0x2C);
IOH_CHECK_OFFSET(Calendar, gfx, 0x30);
IOH_CHECK_OFFSET(Calendar, chosen_day, 0x34);
IOH_CHECK_OFFSET(Calendar, cursor, 0x38);
IOH_CHECK_SIZE(Calendar, 0x3C);

#endif
