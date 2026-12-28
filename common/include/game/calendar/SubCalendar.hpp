/* SubCalendar.hpp: the calendar's day panel on the upper screen. */
#ifndef IOH_SUBCALENDAR_HPP
#define IOH_SUBCALENDAR_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"

#include "system/objects/object_node.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_screen_base.hpp"

struct GameState;
struct Msg;
struct XbbTable;

/* The calendar's upper screen: the festival or birthdays of the chosen day (MSG_BANK_CALENDAR's
 * messages). */
struct SubCalendar : ObjectNode, SubScreenBase, SubFontManager {
    SubCalendar();
    virtual ~SubCalendar();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* the BG uploads */

    void date_show(GameDate *date); /* the day and family texts of `date` */

    struct GameState *game_state; /* set by the ctor */
    bool day_text_visible;        /* day_text is shown */
    bool family_text_visible;     /* family_text is shown */
    u8 *gfx;                      /* SubCalendar.bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's table */
    Msg *day_text;                /* festival / inhabitant's birthday / nothing on */
    Msg *family_text;             /* player/child birthday, anniversary */
};

IOH_CHECK_OFFSET(SubCalendar, game_state, 0x30);
IOH_CHECK_OFFSET(SubCalendar, day_text_visible, 0x34);
IOH_CHECK_OFFSET(SubCalendar, family_text_visible, 0x35);
IOH_CHECK_OFFSET(SubCalendar, gfx, 0x38);
IOH_CHECK_OFFSET(SubCalendar, gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubCalendar, day_text, 0x40);
IOH_CHECK_OFFSET(SubCalendar, family_text, 0x44);
IOH_CHECK_SIZE(SubCalendar, 0x48);

#endif
