/* The weather: the roll for a calendar date, with overrides for festivals and special dates; the
 * forecast days; and the sun and water points today's weather gives a crop. */
#include "game/calendar/weather.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/math/random.hpp"

// --------------------
// CONSTANTS
// --------------------

/* weather_roll's percent: a random u32 divided by WEATHER_ROLL_DIVISOR and then by 1000 is
 * 0..99. */
#define WEATHER_ROLL_DIVISOR 42950

// --------------------
// TYPES
// --------------------

/* A list of dates (a struct, so that weather_roll works on its own copy). */
struct DateList16 {
    GameDate dates[16];
};

struct DateList7 {
    GameDate dates[7];
};

// --------------------
// DATA
// --------------------

/* Year 0, Spring, day 1 (Spring 2): the new game's first day (GameState::date_reset), always
 * WEATHER_CLEAR. */
static const GameDate weather_first_day_date = {0, SEASON_SPRING, 1};

/* Per season: the percent chance of each weather (each row sums to 100). */
static const s8 weather_weight_by_season[SEASON_COUNT][WEATHER_COUNT] = {
    /* SEASON_SPRING */ {16, 36, 20, 12, 16, 0, 0, 0},
    /* SEASON_SUMMER */ {50, 28, 12, 4, 1, 0, 5, 0},
    /* SEASON_FALL */ {17, 42, 20, 12, 9, 0, 0, 0},
    /* SEASON_WINTER */ {10, 16, 24, 0, 0, 40, 0, 10},
};
IOH_CHECK_COUNT(weather_weight_by_season, SEASON_COUNT);

/* Winter dates on which a blizzard roll becomes snow: festivals and the days next to them. */
static const DateList7 weather_winter_snow_dates = {{
    {0, SEASON_WINTER, 2},
    {0, SEASON_WINTER, 8},
    {0, SEASON_WINTER, 10},
    {0, SEASON_WINTER, 13},
    {0, SEASON_WINTER, 18},
    {0, SEASON_WINTER, 22},
    {0, SEASON_WINTER, 23},
}};

/* Summer dates on which a typhoon roll becomes sunny: the days next to the festivals. */
static const DateList7 weather_summer_sunny_dates = {{
    {0, SEASON_SUMMER, 5},
    {0, SEASON_SUMMER, 7},
    {0, SEASON_SUMMER, 13},
    {0, SEASON_SUMMER, 21},
    {0, SEASON_SUMMER, 23},
    {0, SEASON_SUMMER, 24},
    {0, SEASON_SUMMER, 27},
}};

/* Festival dates: Sunny, Clear or Cloudy, one in three each. The Fireworks and the Snow Festival
 * have rules of their own (weather_roll); the festivals missing here (both Thanksgivings, the
 * Pumpkin Festival, Starry Night) roll as any day, but on Winter Thanksgiving and Starry Night a
 * blizzard becomes snow (weather_winter_snow_dates). */
static const DateList16 weather_festival_dates = {{
    {0, SEASON_SPRING, 0}, /* FESTIVAL_RICE_CAKE, the first day */
    {0, SEASON_SPRING, FESTIVAL_HARVEST_GODDESS_DAY},
    {0, SEASON_SPRING, FESTIVAL_SHEEP_DAY},
    {0, SEASON_SPRING, FESTIVAL_COOKING_DAY},
    {0, SEASON_SPRING, FESTIVAL_SPRING_CROP_DAY},
    {0, SEASON_SUMMER, FESTIVAL_CHICKEN_DAY},
    {0, SEASON_SUMMER, FESTIVAL_MINING_DAY},
    {0, SEASON_SUMMER, FESTIVAL_HORSE_DAY},
    {0, SEASON_SUMMER, FESTIVAL_SUMMER_CROP_DAY},
    {0, SEASON_FALL, FESTIVAL_HARVEST_DAY},
    {0, SEASON_FALL, FESTIVAL_COW_DAY},
    {0, SEASON_FALL, FESTIVAL_RICE_DAY},
    {0, SEASON_FALL, FESTIVAL_FALL_CROP_DAY},
    {0, SEASON_WINTER, FESTIVAL_DOG_DAY},
    {0, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY},
    {0, SEASON_WINTER, FESTIVAL_NEW_YEARS_EVE_DAY},
}};

// --------------------
// FUNCTIONS
// --------------------

/* The weather of `date`: the festivals' and the special dates' rules first, else a roll by the
 * season's chances (weather_weight_by_season); on the dates listed above a typhoon becomes sunny
 * and a blizzard snow. */
int weather_roll(GameDate *date)
{
    DateList16 festival = weather_festival_dates;
    GameDate start;
    unsigned int acc;
    int roll;
    int weather;
    bool same;
    unsigned int i, j, k;

    /* Matched by season and day only: a festival festival_resolve does not hold yet still gets
     * the fair-weather roll, in every year. */
    for (i = 0; i < ARRAY_COUNT(festival.dates); i++) {
        if (date->season == festival.dates[i].season && date->day == festival.dates[i].day)
            return rand_up_to(2);
    }

    start = weather_first_day_date;
    same = game_date_to_day_index(date) == game_date_to_day_index(&start);
    if (same)
        return WEATHER_CLEAR;

    if (date->season == SEASON_SUMMER && date->day == FESTIVAL_FIREWORKS_DAY)
        return WEATHER_SUNNY;

    if (date->season == SEASON_WINTER && date->day == FESTIVAL_SNOW_DAY)
        return rand_up_to(1) ? WEATHER_SUNNY : WEATHER_SNOW;

    u32 rng = rand_u32();
    roll = rng / WEATHER_ROLL_DIVISOR / 1000;
    acc = 0;
    /* A season row summing under 100 leaves the rolls past its sum at WEATHER_CLEAR; a row over
     * 100 never reaches its last weathers. */
    weather = WEATHER_CLEAR;
    for (unsigned int index = 0; index < WEATHER_COUNT; index++) {
        acc += weather_weight_by_season[date->season][index];
        if (roll < acc) {
            weather = index;
            break;
        }
    }

    if (weather == WEATHER_TYPHOON) {
        DateList7 summer = weather_summer_sunny_dates;
        for (j = 0; j < ARRAY_COUNT(summer.dates); j++) {
            if (date->season == summer.dates[j].season && date->day == summer.dates[j].day)
                return WEATHER_SUNNY;
        }
    }

    if (weather == WEATHER_BLIZZARD) {
        DateList7 winter = weather_winter_snow_dates;
        for (k = 0; k < ARRAY_COUNT(winter.dates); k++) {
            if (date->season == winter.dates[k].season && date->day == winter.dates[k].day)
                return WEATHER_SNOW;
        }
    }

    return weather;
}

/* The weather of forecast day `day`: -1 yesterday, 0 today, 1..6 the days ahead. */
int weather_get(int day)
{
    return GameState::instance()->weather_day_get(day);
}

/* Moves every forecast day back one (today becomes yesterday) and rolls the weather six days
 * ahead. */
void weather_forecast_shift_day(void)
{
    GameDate roll_date;
    GameDate last_day;
    GameDate today;
    int i;

    for (i = -1; i < WEATHER_FORECAST_DAYS - 1; i++)
        GameState::s_instance->weather_day_set(i, GameState::s_instance->weather_day_get(i + 1));
    game_date_get(&today);
    game_date_add_days(&last_day, &today, WEATHER_FORECAST_DAYS - 1);
    roll_date = last_day;
    {
        GameState *game_state = GameState::s_instance;
        game_state->weather_day_set(WEATHER_FORECAST_DAYS - 1, weather_roll(&roll_date));
    }
}

/* The sun points each weather gives a crop. */
static const unsigned char weather_sun_points_table[WEATHER_COUNT] = {
    /* WEATHER_SUNNY */ 3,
    /* WEATHER_CLEAR */ 1,
    /* WEATHER_CLOUDY */ 0,
    /* WEATHER_RAIN */ 0,
    /* WEATHER_DRIZZLE */ 0,
    /* WEATHER_SNOW */ 0,
    /* WEATHER_TYPHOON */ 0,
    /* WEATHER_BLIZZARD */ 0,
};
IOH_CHECK_COUNT(weather_sun_points_table, WEATHER_COUNT);

/* Today's sun points; the field adds them to a crop's sun (ground.cpp). */
int weather_sun_points(void)
{
    return weather_sun_points_table[GameState::instance()->weather_day_get(0)];
}

/* The water points each weather gives a crop. */
static const unsigned char weather_water_points_table[WEATHER_COUNT] = {
    /* WEATHER_SUNNY */ 0,
    /* WEATHER_CLEAR */ 0,
    /* WEATHER_CLOUDY */ 0,
    /* WEATHER_RAIN */ 2,
    /* WEATHER_DRIZZLE */ 1,
    /* WEATHER_SNOW */ 2,
    /* WEATHER_TYPHOON */ 3,
    /* WEATHER_BLIZZARD */ 3,
};
IOH_CHECK_COUNT(weather_water_points_table, WEATHER_COUNT);

/* Today's water points; the field adds them to a crop's water (ground.cpp). */
int weather_water_points(void)
{
    return weather_water_points_table[GameState::instance()->weather_day_get(0)];
}
