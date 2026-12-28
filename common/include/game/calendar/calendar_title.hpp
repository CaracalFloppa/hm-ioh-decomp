/* calendar_title.hpp: the calendar screen's month title. */
#ifndef IOH_CALENDAR_TITLE_HPP
#define IOH_CALENDAR_TITLE_HPP

#include "common/types.h"

#include "game/calendar/game_clock.hpp"

struct Calendar;
struct CellSprite;
struct XbbTable;

/* The month title. Built and owned by Calendar: the constructor makes the background and the
 * season's two sprites and lays out the date line and the weekday header in the calendar's fonts;
 * render submits the three sprites to the billboard draw list. */
struct CalendarTitle {
    CalendarTitle(Calendar *owner);
    virtual ~CalendarTitle();
    virtual void render();

    void date_line(GameDate *date); /* "<season>,  Year <n>" */
    void weekday_header();
    void season_sprites_create(GameDate *date, XbbTable *gfx_table);

    Calendar *owner; /* the calendar screen it titles */
    CellSprite *background;
    CellSprite *season[2]; /* the season's left and right strips */
};

IOH_CHECK_OFFSET(CalendarTitle, owner, 0x04);
IOH_CHECK_OFFSET(CalendarTitle, background, 0x08);
IOH_CHECK_OFFSET(CalendarTitle, season, 0x0C);
IOH_CHECK_SIZE(CalendarTitle, 0x14);

#endif
