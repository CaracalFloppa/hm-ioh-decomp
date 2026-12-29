/* CalendarDay.hpp: a day button of the calendar screen. */
#ifndef IOH_CALENDARDAY_HPP
#define IOH_CALENDARDAY_HPP

#include "common/types.h"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/menu_widget.hpp"

struct Calendar;
struct Cell;

/* The day grid (pixels): the first day's corner and the steps to the next column and row. */
#define CALENDAR_DAY_X 16
#define CALENDAR_DAY_Y 48
#define CALENDAR_COLUMN_STEP 32
#define CALENDAR_ROW_STEP 24

/* CalendarDay::icons: the day's two icons. */
enum DayIcon {
    DAY_ICON_PERSON,   /* the player's or the child's birthday, or the wedding anniversary */
    DAY_ICON_FESTIVAL, /* a festival or an inhabitant's birthday */
    DAY_ICON_COUNT,
};

/* One day button, a touch widget. The calendar builds thirty. */
struct CalendarDay : MenuWidget {
    CalendarDay(); /* the array's new[] */
    virtual ~CalendarDay();
    virtual bool update(); /* touch, then queue the cursor */
    virtual void render(); /* the day and its icons */
    virtual void press();  /* choose this day */

    void init(s8 first, s8 index, Calendar *calendar, GameDate *date, s8 today);
    void build_player_birthday(GameDate *date);
    void build_anniversary(GameDate *date);
    void build_child_birthday(GameDate *date);
    void build_festival(GameDate *date);
    void build_inhabitant_birthday(GameDate *date);
    void build_today_frame(s8 today);
    void draw_number(s8 today);
    void cursor_clear();
    s8 day_get();
    u8 x();
    u8 y();

    static CellSprite *icon_create(XbbTable *gfx_table, const char *tiles_name,
                                   const char *palette_name, int x, int y);

    static CalendarDay *array_create(Calendar *calendar);

    s8 day;                  /* 0..29 */
    s8 column;               /* the weekday, 0..6 */
    s8 row;                  /* the week in the grid, from 0 */
    Calendar *calendar;      /* the owner */
    CellSprite *today_frame; /* today's frame (build_today_frame), 0 on the other days */
    CellSprite *icons[DAY_ICON_COUNT];
    Cell *cursor; /* the calendar's cursor while this day is chosen */
};
IOH_CHECK_OFFSET(CalendarDay, day, 0x0E);
IOH_CHECK_OFFSET(CalendarDay, column, 0x0F);
IOH_CHECK_OFFSET(CalendarDay, row, 0x10);
IOH_CHECK_OFFSET(CalendarDay, calendar, 0x14);
IOH_CHECK_OFFSET(CalendarDay, today_frame, 0x18);
IOH_CHECK_OFFSET(CalendarDay, icons, 0x1C);
IOH_CHECK_OFFSET(CalendarDay, cursor, 0x24);
IOH_CHECK_SIZE(CalendarDay, 0x28);

char *calendar_chara_file(int id, CellFileKind file_kind);
char *calendar_icon_file(FestivalId id);

#endif
