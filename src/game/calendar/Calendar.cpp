/* Calendar.cpp: the calendar screen: the month's day buttons, the festival or birthdays of the
 * chosen day on the upper screen, the month title, the return button and the cursor on the chosen
 * day. */
#include "system/filesystem/File.hpp"
#include "game/calendar/Calendar.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"

#include "game/calendar/calendar_return_button.hpp"
#include "game/calendar/calendar_title.hpp"
#include "game/calendar/CalendarDay.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/SubCalendar.hpp"
#include "game/field/Game.hpp"
#include "game/field/scene_request.hpp"

#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/text/FontManager.hpp"

// --------------------
// FUNCTIONS
// --------------------

Calendar::Calendar(FieldScene *owner) : owner(owner)
{
    {
        const char *path = "rom/console/calendar.bin";
        File file;

        file.open(path);
        gfx = new ("Calendar.cpp(39)") u8[file.length()];
        file.read(file.length(), gfx);
        file.close();
        gfx_table = new ("Calendar.cpp(43)") XbbTable(gfx);
    }
    cursor_create();
    panel = new (g_object_manager.pool[POOL_SUB_CALENDAR]) SubCalendar;
    fonts = new ("Calendar.cpp(53)") FontManager;
    title = new ("Calendar.cpp(56)") CalendarTitle(this);
    return_button = new ("Calendar.cpp(59)") CalendarReturnButton(this);
    days = CalendarDay::array_create(this);
}

Calendar::~Calendar()
{
    delete panel;
    Cell::release(cursor, 1);
    delete[] days;
    delete title;
    delete return_button;
    delete[] gfx;
    delete gfx_table;
    delete fonts;
}

/* Update the days and the return button. */
bool Calendar::update()
{
    int i;

    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        days[i].update();
    }
    return_button->update();
    return true;
}

/* Draw the days, the title and the labels. */
void Calendar::render()
{
    int i;

    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        days[i].render();
    }
    title->render();
    fonts->draw_all();
}

/* Closes the calendar: back to the map, or to the script scene that opened it. */
void Calendar::request_close()
{
    int page;
    int title;

    if (owner->field_mode == FIELD_MODE_NONE) {
        SceneRequest::begin(SCENE_HUD, 1);
        return;
    }
    page = SceneRequest::committed_page();
    title = SceneRequest::committed_title();
    SceneRequest::submit(SCENE_SUB_EVENT, page, title, 1);
}

/* The cursor's tiles, palette, cells and animations. */
static CellFiles s_cursor_files = {"calendar_cursor.NCBR", "calendar00.NCLR",
                                   "calendar_cursor.NCER", "calendar_cursor.NANR"};

/* The cursor's cell from the table, hidden until a day is chosen. */
void Calendar::cursor_create()
{
    const char *animation_name = s_cursor_files.anims;
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor_files.tiles));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor_files.palette));
    NNSG2dBinaryFileHeader *cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor_files.cells));
    NNSG2dBinaryFileHeader *animation =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(animation_name));

    cursor = cell_create_data_animated(tiles, palette, cells, animation, s_cursor_files.tiles,
                                       s_cursor_files.palette, s_cursor_files.cells, animation_name,
                                       0, 0);
    cursor->sequence_set(0);
    cursor->set_depth(4);
    chosen_day = 0;
}

/* `day` was chosen: take the cursor off the old day, show the day's panel
 * (today's year and season, the day's day) and return the cursor. */
Cell *Calendar::select_day(CalendarDay *day)
{
    GameDate date;
    GameDate today;

    if (chosen_day != 0) {
        chosen_day->cursor_clear();
    }
    chosen_day = day;
    game_date_get(&today);
    date = today;
    date.day = chosen_day->day_get();
    panel->date_show(&date);
    return cursor;
}

XbbTable *Calendar::table_get()
{
    return gfx_table;
}

FontManager *Calendar::fonts_get()
{
    return fonts;
}
