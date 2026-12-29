/* CalendarDay.cpp: the calendar screen's day buttons: the day's number in the weekday's color,
 * birthday, anniversary and festival icons, and the cursor when it is chosen. */
#include "game/calendar/CalendarDay.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <string.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "game/calendar/birthday.hpp"
#include "game/calendar/Calendar.hpp"
#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/FontManager.hpp"

// --------------------
// CONSTANTS
// --------------------

/* calendar_chara_file's two hex digits: four bits each, a letter for a value of DECIMAL_DIGITS or
 * more. */
#define HEX_DIGIT_BITS 4
#define HEX_DIGIT_MASK 0xf
#define DECIMAL_DIGITS 10

/* The festival icons' files (calendar_icon0<n>): the festivals' own, the wedding anniversary's, the
 * crop contests', the animal contests', the cooking contest's. */
enum CalendarIcon {
    CALENDAR_ICON_FESTIVAL,
    CALENDAR_ICON_ANNIVERSARY,
    CALENDAR_ICON_CROP,
    CALENDAR_ICON_ANIMAL,
    CALENDAR_ICON_COOKING,
};

// --------------------
// DATA
// --------------------

/* The icons' palette. */
static const char *s_icon_palette = "calendar_icon.NCLR";

// --------------------
// FUNCTIONS
// --------------------

/* The festival icon's cell file, "calendar_icon0<n>.NCBR" for festival `id`. */
char *calendar_icon_file(FestivalId id)
{
    static char name[] = "calendar_icon00.NCBR";
    signed char digit = '0';

    switch (id) {
    case FESTIVAL_SPRING_CROP:
    case FESTIVAL_SUMMER_CROP:
    case FESTIVAL_FALL_CROP:
        digit += CALENDAR_ICON_CROP;
        break;
    case FESTIVAL_SHEEP:
    case FESTIVAL_CHICKEN:
    case FESTIVAL_HORSE:
    case FESTIVAL_COW:
    case FESTIVAL_DOG:
        digit += CALENDAR_ICON_ANIMAL;
        break;
    case FESTIVAL_COOKING:
        digit += CALENDAR_ICON_COOKING;
        break;
    case FESTIVAL_NEW_YEARS_EVE:
        break;
    }
    name[strlen("calendar_icon0")] = digit;
    return name;
}

/* The character `id`'s icon files, "calendar_chara<id - 1 in hex>":
 * the tiles (.NCBR) for a `file_kind` of CELL_FILE_TILES, the palette (.NCLR) for
 * CELL_FILE_PALETTE. */
char *calendar_chara_file(int id, CellFileKind file_kind)
{
    static char tiles[] = "calendar_chara00.NCBR";
    static char palette[] = "calendar_chara00.NCLR";
    int low = (id - 1) & HEX_DIGIT_MASK;
    signed char low_digit;
    signed char high_digit;
    char *name;

    if (low < DECIMAL_DIGITS) {
        low_digit = low + '0';
    } else {
        low_digit = low + 'A' - DECIMAL_DIGITS;
    }
    high_digit = ((id - 1) >> HEX_DIGIT_BITS) + '0';
    name = 0;
    switch (file_kind) {
    case CELL_FILE_TILES:
        tiles[strlen("calendar_chara0")] = low_digit;
        tiles[strlen("calendar_chara")] = high_digit;
        name = tiles;
        break;
    case CELL_FILE_PALETTE:
        palette[strlen("calendar_chara0")] = low_digit;
        palette[strlen("calendar_chara")] = high_digit;
        name = palette;
        break;
    }
    return name;
}

/* Constructor: no icons or cursor. */
CalendarDay::CalendarDay()
{
    int i;

    cursor = 0;
    for (i = 0; i < ARRAY_COUNT(icons); i++) {
        icons[i] = 0;
    }
}

CalendarDay::~CalendarDay()
{
    int i;

    if (today_frame != 0) {
        CellSprite::destroy(today_frame);
    }
    for (i = 0; i < ARRAY_COUNT(icons); i++) {
        if (icons[i] != 0) {
            CellSprite::destroy(icons[i]);
        }
    }
}

/* Pressed: choose this day and put the cursor on it. */
void CalendarDay::press()
{
    int x;
    int y;

    if (cursor != 0) {
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    cursor = calendar->select_day(this);
    x = this->x();
    y = this->y();
    cursor->set_position(x + 16, y + 8);
}

/* Handle the touch and queue the cursor. */
bool CalendarDay::update()
{
    MenuWidget::update();
    if (cursor != 0)
        WidgetList::instance()->add(cursor);
    return true;
}

/* Draw today's frame and the icons. */
void CalendarDay::render()
{
    int i;
    BillboardDrawList &list = *BillboardDrawList::instance();

    if (today_frame != 0) {
        list.submit(today_frame);
    }
    for (i = 0; i < ARRAY_COUNT(icons); i++) {
        if (icons[i] != 0) {
            list.submit(icons[i]);
        }
    }
}

/* The month's thirty days; the first one sits under the month's first weekday. */
CalendarDay *CalendarDay::array_create(Calendar *calendar)
{
    GameDate date;
    GameDate today;
    s8 *month;
    s8 first;
    CalendarDay *days;
    s8 i;
    s8 day;

    game_date_get(&today);
    date = today;
    month = game_date_fill_month_table(&date);
    first = 0;
    while (month[first] == -1) {
        first++;
    }
    days = new ("CalendarDay.cpp(276)") CalendarDay[SEASON_DAY_COUNT];
    day = date.day;
    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        days[i].init(first, i, calendar, &date, day);
    }
    return days;
}

/* Day `index` of the month in the grid after `first` empty cells: its number,
 * today's frame, its icons and its touch rectangle. */
void CalendarDay::init(s8 first, s8 index, Calendar *calendar, GameDate *date, s8 today)
{
    int cell = first + index;

    this->calendar = calendar;
    day = index;
    column = cell % DAYS_PER_WEEK;
    row = cell / DAYS_PER_WEEK;
    date->day = day;
    draw_number(today);
    build_today_frame(today);
    build_player_birthday(date);
    build_anniversary(date);
    build_child_birthday(date);
    /* Order matters: build_festival skips a day whose icons[DAY_ICON_FESTIVAL] is set, so an
     * inhabitant's birthday hides that day's festival icon, while SubCalendar::date_show shows the
     * festival and not the birthday. The game's data has one such day: NPC_HARVEST_GODDESS's
     * birthday, Spring 8. */
    build_inhabitant_birthday(date);
    build_festival(date);
    rect_set(x() + 1, y() + 1, 30, 22);
}

/* The player's birthday: the player character's icon. */
void CalendarDay::build_player_birthday(GameDate *date)
{
    int player_npc; /* whose icon: NPC_MARK or NPC_CHELSEA */
    XbbTable *table;
    const char *tiles_name;
    const char *palette_name;
    int x;
    int y;

    if (!is_player_birthday(date)) {
        return;
    }
    player_npc = NPC_MARK + GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL);
    table = calendar->table_get();
    tiles_name = calendar_chara_file(player_npc, CELL_FILE_TILES);
    palette_name = calendar_chara_file(player_npc, CELL_FILE_PALETTE);
    x = this->x();
    y = this->y();
    icons[DAY_ICON_PERSON] = icon_create(table, tiles_name, palette_name, x + 8, y);
}

/* The wedding anniversary (married, on the wedding's season and day). */
void CalendarDay::build_anniversary(GameDate *date)
{
    GameState *game;
    XbbTable *table;
    int x;
    int y;

    game = GameState::instance();
    if (icons[DAY_ICON_PERSON] != 0) {
        return;
    }
    if (game->stat_get(STAT_MARRIED) == 0) {
        return;
    }
    if (date->season != game->stat_get(STAT_WEDDING_SEASON)) {
        return;
    }
    if (date->day != game->stat_get(STAT_WEDDING_DAY)) {
        return;
    }
    table = calendar->table_get();
    x = this->x();
    y = this->y();
    icons[DAY_ICON_PERSON] =
        icon_create(table, "calendar_icon01.NCBR", s_icon_palette, x + 8, y + 3);
}

/* The child's birthday: the child's icon (NPC_CHILD_A, or NPC_CHILD_B when
 * STAT_CHILD_IS_GIRL is set). */
void CalendarDay::build_child_birthday(GameDate *date)
{
    int child;
    NpcId chara;
    XbbTable *table;
    const char *tiles_name;
    const char *palette_name;
    int x;
    int y;

    /* BUG: tests icons[DAY_ICON_FESTIVAL] but fills icons[DAY_ICON_PERSON]: a child's birthday on
     * the player's birthday or the wedding anniversary replaces that day's icon on the grid, and
     * the replaced sprite is never destroyed. */
    if (icons[DAY_ICON_FESTIVAL] != 0) {
        return;
    }
    if (!is_child_birthday(date)) {
        return;
    }
    child = GameState::instance()->stat_get(STAT_CHILD_IS_GIRL);
    chara = child == 0 ? NPC_CHILD_A : NPC_CHILD_B;
    table = calendar->table_get();
    tiles_name = calendar_chara_file(chara, CELL_FILE_TILES);
    palette_name = calendar_chara_file(chara, CELL_FILE_PALETTE);
    x = this->x();
    y = this->y();
    icons[DAY_ICON_PERSON] = icon_create(table, tiles_name, palette_name, x + 8, y);
}

/* The day's festival icon. */
void CalendarDay::build_festival(GameDate *date)
{
    FestivalId id;
    XbbTable *table;
    const char *tiles_name;
    int x;
    int y;

    if (icons[DAY_ICON_FESTIVAL] != 0) {
        return;
    }
    id = festival_resolve(date);
    if (id == FESTIVAL_NONE) {
        return;
    }
    table = calendar->table_get();
    tiles_name = calendar_icon_file(id);
    x = this->x();
    y = this->y();
    icons[DAY_ICON_FESTIVAL] = icon_create(table, tiles_name, s_icon_palette, x + 8, y + 12);
}

/* An inhabitant's birthday, once they have come to the island. Mark or Chelsea, whichever the
 * player is, shows no icon. */
void CalendarDay::build_inhabitant_birthday(GameDate *date)
{
    int inhabitant;
    GameState *game;
    XbbTable *table;
    const char *tiles_name;
    const char *palette_name;
    int x;
    int y;

    inhabitant = birthday_inhabitant_get(date);
    game = GameState::instance();
    if (inhabitant == NPC_NONE) {
        return;
    }
    if (game->inhabitant_state_get(inhabitant) == INHABITANT_NOT_COME) {
        return;
    }
    if (inhabitant == NPC_MARK && game->stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        return;
    }
    if (inhabitant == NPC_CHELSEA && game->stat_get(STAT_PLAYER_IS_GIRL) != 0) {
        return;
    }
    table = calendar->table_get();
    tiles_name = calendar_chara_file(inhabitant, CELL_FILE_TILES);
    palette_name = calendar_chara_file(inhabitant, CELL_FILE_PALETTE);
    x = this->x();
    y = this->y();
    icons[DAY_ICON_FESTIVAL] = icon_create(table, tiles_name, palette_name, x + 8, y + 12);
}

/* Today's frame and its palette. */
static const char *s_today_tiles = "calendar_today.NCBR";
static const char *s_today_palette = "calendar00.NCLR";

/* Today's frame and the cursor on today; other days have no frame. */
void CalendarDay::build_today_frame(s8 today)
{
    XbbTable *table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    int x;
    int y;

    if (today != day) {
        today_frame = 0;
        return;
    }
    table = calendar->table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(table->data_by_name(s_today_tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(table->data_by_name(s_today_palette));
    x = this->x();
    y = this->y();
    today_frame = sprite_create_screen_named(tiles, palette, x + 16, y + 8, s_today_tiles,
                                             s_today_palette, 0, 0);
    today_frame->set_depth(2);
    cursor = calendar->select_day(this);
    x = this->x();
    y = this->y();
    cursor->set_position(x + 16, y + 8);
}

/* The day's number: today's in FONT_TODAY, else red on the first weekday and blue on the last. */
void CalendarDay::draw_number(s8 today)
{
    FontManager *fonts = calendar->fonts_get();
    unsigned char color = FONT_MENU_YELLOW;
    int x;
    u8 y;

    if (today == day) {
        color = FONT_TODAY;
    } else if (column == 0) {
        color = FONT_RED;
    } else if (column == DAYS_PER_WEEK - 1) {
        color = FONT_BLUE;
    }
    x = this->x();
    y = this->y();
    fonts->add_number(day + 1, (x + 20) & 0xff, y, 3, 1, color);
}

/* The cursor left this day. */
void CalendarDay::cursor_clear()
{
    cursor = 0;
}

/* The day of the month, 0..29. */
s8 CalendarDay::day_get()
{
    return day;
}

/* The day's cell in the grid, in pixels. */
u8 CalendarDay::x()
{
    return column * CALENDAR_COLUMN_STEP + CALENDAR_DAY_X;
}

u8 CalendarDay::y()
{
    return row * CALENDAR_ROW_STEP + CALENDAR_DAY_Y;
}

/* A sprite of the tile file `tiles_name` and the palette `palette_name` of the
 * calendar's table at (x, y). */
CellSprite *CalendarDay::icon_create(XbbTable *gfx_table, const char *tiles_name,
                                     const char *palette_name, int x, int y)
{
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(tiles_name));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_name));
    CellSprite *sprite =
        sprite_create_screen_named(tiles, palette, x, y, tiles_name, palette_name, 0, 0);
    sprite->set_depth(5);
    return sprite;
}
