/* game_clock.cpp: the game clock and the calendar date: the per-frame clock tick, the clock's
 * getter and setter and the day phase it is in, the season's day-phase times, advancing the clock
 * and the date, the month grid, and the day index. */
#include "game/calendar/game_clock.hpp"

#include <float.h>

#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

/* Nonzero stops game_clock_tick (scripts, the title, the diary). */
u8 game_clock_paused;

// --------------------
// FUNCTIONS
// --------------------

/* Counts a frame and advances the clock a minute once 12 * time_scale frames have passed; nothing
 * while the clock is paused. With opt_common_subs off GameState's instance is read again at each
 * use, as in the original. */
#pragma push
#pragma opt_common_subs off
void game_clock_tick(void)
{
    GameState *game_state;

    if (game_clock_paused)
        return;
    game_state = GameState::s_instance;
    game_state->clock_frames++;
    if (12.0f * GameState::s_instance->time_scale <=
        (float)(s32)GameState::s_instance->clock_frames) {
        game_clock_advance_minutes(1);
        GameState::s_instance->clock_frames = 0;
    }
}
#pragma pop

void game_clock_set(const Clock *src)
{
    Clock *dst = &GameState::instance()->clock;

    dst->hour = src->hour;
    dst->minute = src->minute;
}

Clock *game_clock_get(void)
{
    return &GameState::instance()->clock;
}

/* The day phase the clock is in (night before the season's first boundary and after its last,
 * game_clock_season_time). */
DayPhase game_clock_day_phase(void)
{
    Clock now;
    const Clock *phase_start;
    bool is_before;

    now = GameState::instance()->clock;
    phase_start = game_clock_season_time(DAY_PHASE_MORNING);
    is_before = game_clock_hhmm_to_seconds(now.v) < game_clock_hhmm_to_seconds(phase_start->v);
    if (is_before)
        return DAY_PHASE_NIGHT;
    phase_start = game_clock_season_time(DAY_PHASE_DAYTIME);
    is_before = game_clock_hhmm_to_seconds(now.v) < game_clock_hhmm_to_seconds(phase_start->v);
    if (is_before)
        return DAY_PHASE_MORNING;
    phase_start = game_clock_season_time(DAY_PHASE_EVENING);
    is_before = game_clock_hhmm_to_seconds(now.v) < game_clock_hhmm_to_seconds(phase_start->v);
    if (is_before)
        return DAY_PHASE_DAYTIME;
    phase_start = game_clock_season_time(DAY_PHASE_NIGHT);
    is_before = game_clock_hhmm_to_seconds(now.v) < game_clock_hhmm_to_seconds(phase_start->v);
    return is_before ? DAY_PHASE_EVENING : DAY_PHASE_NIGHT;
}

/* Per season, the start of each day phase; game_clock_day_phase compares the clock against them in
 * order. */
static const Clock game_clock_season_times[SEASON_COUNT][DAY_PHASE_COUNT] = {
    /* SEASON_SPRING */ {{5, 0}, {11, 0}, {16, 0}, {18, 0}},
    /* SEASON_SUMMER */ {{4, 0}, {10, 0}, {17, 0}, {20, 0}},
    /* SEASON_FALL */ {{5, 0}, {11, 0}, {16, 0}, {18, 0}},
    /* SEASON_WINTER */ {{6, 0}, {12, 0}, {15, 0}, {17, 0}},
};
IOH_CHECK_COUNT(game_clock_season_times, SEASON_COUNT);

/* The clock time at which the season's day phase `phase` (a DayPhase) begins. */
const Clock *game_clock_season_time(int phase)
{
    GameDate date;

    game_date_get(&date);
    return &game_clock_season_times[date.season][phase];
}

/* Adds `minutes` to the clock; every whole day past midnight advances the date. */
void game_clock_advance_minutes(int minutes)
{
    GameState *game_state = GameState::instance();
    int secs;
    int total;
    int days;

    secs = minutes * SECONDS_PER_MINUTE;
    total = secs + game_clock_hhmm_to_seconds(game_state->clock.v);
    /* Going back past midnight stops at 00:00 of the same day (the date never moves back), and
     * animals_outdoor_time_add still gets the full `secs`. */
    if (total < 0) {
        total = 0;
    } else if (total >= SECONDS_PER_DAY) {
        days = 0;
        do {
            total -= SECONDS_PER_DAY;
            days++;
        } while (total >= SECONDS_PER_DAY);
        game_date_advance_days(days);
    }
    Clock now = game_clock_seconds_to_hhmm(total);
    game_state->clock.hour = now.hour;
    game_state->clock.minute = now.minute;
    animals_outdoor_time_add(secs);
}

/* Adds `secs` to the time every animal in use and outdoors has spent outside today. */
void animals_outdoor_time_add(int secs)
{
    GameState *game_state = GameState::instance();
    Clock outdoor_time;
    int total;
    unsigned int i;
    AnimalRecord *animal = game_state->animals;

    for (i = 0; i < ANIMAL_RECORD_COUNT; i++, animal++) {
        if (animal->is_free())
            continue;
        if (!animal->is_outdoors())
            continue;
        outdoor_time = animal->outdoor_time;
        total = secs + game_clock_hhmm_to_seconds(outdoor_time.v);
        animal->set_outdoor_time(game_clock_seconds_to_hhmm(total));
    }
}

/* A clock's {hour, minute} as seconds since midnight. */
int game_clock_hhmm_to_seconds(const s8 *time)
{
    return time[0] * SECONDS_PER_HOUR + time[1] * SECONDS_PER_MINUTE;
}

/* The inverse of game_clock_hhmm_to_seconds. */
Clock game_clock_seconds_to_hhmm(int seconds)
{
    Clock time;

    time.hour = seconds / SECONDS_PER_HOUR;
    time.minute = (seconds % SECONDS_PER_HOUR) / SECONDS_PER_MINUTE;
    return time;
}

/* Sets the date; the weekday is recomputed from the date (the caller's is replaced). */
void game_date_set(GameDate *date)
{
    GameDate new_date;
    GameState *game_state;

    game_date_validate(date);
    new_date = *date;
    new_date.weekday = (s8)game_date_weekday(date);
    game_state = GameState::instance();
    game_state->date.year = new_date.year;
    game_state->date.season = new_date.season;
    game_state->date.day = new_date.day;
    game_state->date.weekday = new_date.weekday;
}

void game_date_get(GameDate *out)
{
    *out = GameState::instance()->date;
}

int game_date_season_get(void)
{
    GameDate date;

    game_date_get(&date);
    return date.season;
}

/* Advances the date by whole days and recomputes the weekday. */
void game_date_advance_days(int days)
{
    GameDate new_date;
    GameDate date;
    GameState *game_state;
    unsigned int index;

    index = game_date_to_day_index(&GameState::instance()->date);
    index = game_day_index_add_clamped(index, days);
    game_day_index_to_date(&date, (int)index);
    new_date = date;
    new_date.weekday = (s8)game_date_weekday(&new_date);
    game_state = GameState::instance();
    game_state->date.year = new_date.year;
    game_state->date.season = new_date.season;
    game_state->date.day = new_date.day;
    game_state->date.weekday = new_date.weekday;
}

/* Out = date + days (the game state is not changed). */
void game_date_add_days(GameDate *out, GameDate *date, int days)
{
    u32 index;

    game_date_validate(date);
    index = game_date_to_day_index(date);
    index = game_day_index_add_clamped(index, days);
    game_day_index_to_date(out, (int)index);
}

/* The number of days from `from` to `to`. */
int game_date_day_difference(GameDate *from, GameDate *to)
{
    int from_index;
    int to_index;

    game_date_validate(from);
    game_date_validate(to);
    from_index = game_date_to_day_index(from);
    to_index = game_date_to_day_index(to);
    return to_index - from_index;
}

/* The month grid game_date_fill_month_table fills. */
signed char game_date_month_table[GAME_DATE_MONTH_CELLS];

/* Fill the month grid for a date: the days 0..29, from the weekday of the season's first day on,
 * and -1 in the cells without a day. */
signed char *game_date_fill_month_table(GameDate *date)
{
    game_date_validate(date);
    for (s32 i = 0; i < GAME_DATE_MONTH_CELLS; i++) {
        game_date_month_table[i] = -1;
    }
    GameDate first = *date;
    first.day = 0;
    int weekday = game_date_weekday(&first);
    s8 day = 0;
    for (s32 i = weekday; i < weekday + SEASON_DAY_COUNT; i++) {
        game_date_month_table[i] = day;
        day++;
    }
    return game_date_month_table;
}

/* A date as a count of days from Spring 1 of Year 1. */
u32 game_date_to_day_index(GameDate *date)
{
    game_date_validate(date);
    return date->year * YEAR_DAY_COUNT + date->season * SEASON_DAY_COUNT + date->day;
}

/* The inverse of game_date_to_day_index; the weekday comes out 0. */
void game_day_index_to_date(GameDate *out, int index)
{
    unsigned int rest = (unsigned int)index;
    u32 year = rest / YEAR_DAY_COUNT;
    rest %= YEAR_DAY_COUNT;
    GameDate date = {};

    date.year = year;
    date.season = (s8)(rest / SEASON_DAY_COUNT);
    date.day = (s8)(rest % SEASON_DAY_COUNT);
    *out = date;
}

/* The date's weekday (0..6): a year moves it on by 1 (120 days), a season by 2 (30 days). */
int game_date_weekday(GameDate *date)
{
    u32 weekday;

    game_date_validate(date);
    weekday = (date->year + 1) % DAYS_PER_WEEK;
    /* BUG: when (year + 1) % 7 is 0, `weekday - 1` wraps, and on Spring 1 the unsigned sum gives
     * the wrong weekday: Spring 1 of Years 7, 14, 21 ... is a Wednesday, not a Saturday, and that
     * Spring's calendar page (game_date_fill_month_table) is shifted three cells. */
    weekday = (date->day + ((weekday - 1) + (date->season << 1))) % DAYS_PER_WEEK;
    return weekday;
}

/* Index + days, clamped to 0..0xFFFFFFFF; the sum is computed in double. */
u32 game_day_index_add_clamped(u32 index, int days)
{
    double sum = (double)index + (double)days;

    if (sum < 0.0)
        sum = 0.0;
    else if (4294967295.0 < sum)
        sum = 4294967295.0;
    return (u32)sum;
}

/* The date check, empty in the release build. */
void game_date_validate(GameDate *date)
{
}
