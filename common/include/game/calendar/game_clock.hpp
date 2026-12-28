/* game_clock.hpp: the time of day (GameState::clock), and the Clock and GameDate types the calendar
 * files share. */
#ifndef IOH_GAME_CLOCK_H
#define IOH_GAME_CLOCK_H

#include "common/types.h"

/* How long an animal has been outside (AnimalRecord::outdoor_time), hours and minutes. */
struct OutdoorTime {
    s8 hour;
    s8 minute;
};

/* An hour and a minute. */
typedef union Clock {
    struct {
        s8 hour;
        s8 minute;
    };
    s8 v[2];
    OutdoorTime hm;
} Clock;

IOH_CHECK_SIZE(Clock, 2);

/* A calendar date, all counted from 0 (Year 1 is 0). */
typedef union GameDate {
    struct {
        u32 year;
        s8 season;
        s8 day;
        s8 weekday;
    };
    u32 words[2];
} GameDate;

/* The seasons, GameDate::season. */
enum Season {
    SEASON_SPRING = 0,
    SEASON_SUMMER = 1,
    SEASON_FALL = 2,
    SEASON_WINTER = 3,
    /* no growing season: the greenhouse with no sun placed (STAT_GREENHOUSE_SEASON) */
    SEASON_NONE = 4,
    SEASON_COUNT = 4,
};

#define HOURS_PER_DAY 24 /* added to an hour after midnight to compare it with one before */
/* The game's day starts at 06:00: the wake time (Player::night_sleep_apply's), and before it the
 * night still belongs to the day before (Ground's season, the first-of-spring snow until 06:00). */
#define DAY_START_HOUR 6

#define SEASON_DAY_COUNT 30 /* the days of a season (GameDate::day 0..29) */

/* A day of the season and a year as the game shows them (Spring 1, Year 1) in GameDate's 0-based
 * terms: `date.day <= season_day(25)` is "up to the 25th", `date.year >= game_year(3)` "from Year
 * 3". */
inline int season_day(int day_num)
{
    return day_num - 1;
}
inline int game_year(int year_num)
{
    return year_num - 1;
}
#define YEAR_DAY_COUNT                                                                             \
    (SEASON_COUNT * SEASON_DAY_COUNT) /* the days of a year (game_date_to_day_index) */
#define DAYS_PER_WEEK 7
/* GameDate::weekday: the calendar's columns from the left (CalendarTitle::weekday_header writes
 * their initials). */
enum Weekday {
    WEEKDAY_SUNDAY = 0,
    WEEKDAY_MONDAY = 1,
    WEEKDAY_TUESDAY = 2,
    WEEKDAY_WEDNESDAY = 3,
    WEEKDAY_THURSDAY = 4,
    WEEKDAY_FRIDAY = 5,
    WEEKDAY_SATURDAY = 6,
};
/* game_date_fill_month_table's calendar page: the first day's weekday offset, then the season's
 * days, -1 around them. */
#define GAME_DATE_MONTH_CELLS 36
#define SECONDS_PER_DAY 86400 /* game_clock_hhmm_to_seconds' day */
#define MINUTES_PER_HOUR 60
#define SECONDS_PER_MINUTE 60
#define SECONDS_PER_HOUR (MINUTES_PER_HOUR * SECONDS_PER_MINUTE)
#define FRAMES_PER_SECOND 30 /* the main loop's rate (docs/systems/main-loop-and-scenes.md) */

/* The day phases, game_clock_day_phase's result, under the developers' names (MiniMap.cpp's name
 * table: "MORNING", "DAYTIME", "EVENING", "NIGHT"). Each season sets their start times
 * (game_clock_season_time). */
enum DayPhase {
    DAY_PHASE_MORNING = 0,
    DAY_PHASE_DAYTIME = 1,
    DAY_PHASE_EVENING = 2,
    DAY_PHASE_NIGHT = 3,
    DAY_PHASE_COUNT = 4,
};
IOH_CHECK_OFFSET(GameDate, season, 0x04);
IOH_CHECK_OFFSET(GameDate, day, 0x05);
IOH_CHECK_SIZE(GameDate, 0x08);

void game_clock_tick(void); /* once a frame */
void game_clock_set(const Clock *src);
Clock *game_clock_get(void);    /* &GameState::instance()->clock */
int game_clock_day_phase(void); /* a DayPhase */

/* Nonzero stops game_clock_tick (scripts, the title, the diary). */
extern u8 game_clock_paused;

/* The season's clock for a day phase. */
const Clock *game_clock_season_time(int phase);

/* Advancing the clock, hh:mm conversions and the date. */
void game_clock_advance_minutes(int minutes);
void animals_outdoor_time_add(int secs);
int game_clock_hhmm_to_seconds(const s8 *time);
Clock game_clock_seconds_to_hhmm(int seconds);
void game_date_set(GameDate *date);
void game_date_get(GameDate *out);
int game_date_season_get(void);
void game_date_advance_days(int days);
void game_date_add_days(GameDate *out, GameDate *date, int days);
int game_date_day_difference(GameDate *from, GameDate *to);
signed char *game_date_fill_month_table(GameDate *date);

/* The day index: a date as a count of days (year * 120 + season * 30 + day) and back. */
u32 game_date_to_day_index(GameDate *date);
void game_date_validate(GameDate *date);
int game_date_weekday(GameDate *date);
u32 game_day_index_add_clamped(u32 index, int days);
void game_day_index_to_date(GameDate *out, int index);

#endif
