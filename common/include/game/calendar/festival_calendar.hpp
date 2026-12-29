/* festival_calendar.hpp: which festival a date holds, whether it is held, and whether one is on
 * today. The festivals themselves are scripts (docs/systems/festivals.md). */
#ifndef IOH_FESTIVAL_CALENDAR_HPP
#define IOH_FESTIVAL_CALENDAR_HPP

#include "common/game_stat_ids.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"

/* STAT_STARRY_NIGHT_HOST: whose Starry Night invitation the player accepted (each inhabitant's talk
 * event sets its code, config/events.json; is_starry_night_host_map keeps the host's place open;
 * the dinner events test it). Mark, Chelsea and the Witch Princess come to the player's house
 * (their asked flags pick their dinners). */
enum StarryNightHost {
    STARRY_NIGHT_HOST_NONE = 0,
    STARRY_NIGHT_HOST_NATALIE = 1,
    STARRY_NIGHT_HOST_JULIA = 2,
    STARRY_NIGHT_HOST_LANNA = 3,
    STARRY_NIGHT_HOST_SABRINA = 4,
    STARRY_NIGHT_HOST_WITCH_PRINCESS = 5,
    STARRY_NIGHT_HOST_CHELSEA = 6,
    STARRY_NIGHT_HOST_ELLIOT = 7,
    STARRY_NIGHT_HOST_VAUGHN = 8,
    STARRY_NIGHT_HOST_DENNY = 9,
    STARRY_NIGHT_HOST_PIERRE = 10,
    STARRY_NIGHT_HOST_SHEA = 11,
    STARRY_NIGHT_HOST_MARK = 12,
};

/* The festivals; each id is also the message of its name in MSG_BANK_CALENDAR. */
typedef enum FestivalId {
    FESTIVAL_NONE = -1,
    FESTIVAL_RICE_CAKE = 0,
    FESTIVAL_HARVEST_GODDESS = 1,
    FESTIVAL_SPRING_THANKSGIVING = 2,
    FESTIVAL_SHEEP = 3,
    FESTIVAL_COOKING = 4,
    FESTIVAL_SPRING_CROP = 5,
    FESTIVAL_CHICKEN = 6,
    FESTIVAL_MINING = 7,
    FESTIVAL_HORSE = 8,
    FESTIVAL_FIREWORKS = 9,
    FESTIVAL_SUMMER_CROP = 10,
    FESTIVAL_HARVEST = 11,
    FESTIVAL_COW = 12,
    FESTIVAL_RICE = 13,
    FESTIVAL_FALL_CROP = 14,
    FESTIVAL_PUMPKIN = 15,
    FESTIVAL_SNOW = 16,
    FESTIVAL_DOG = 17,
    FESTIVAL_WINTER_THANKSGIVING = 18,
    FESTIVAL_FISHING_CONTEST = 19,
    FESTIVAL_STARRY_NIGHT = 20,
    FESTIVAL_NEW_YEARS_EVE = 21,
} FestivalId;

/* The festivals' days (GameDate::day, from 0; festival_of_date), the season's day in the comment.
 * FESTIVAL_RICE_CAKE has none: it is on Spring 1 (day 0). */
#define FESTIVAL_HARVEST_GODDESS_DAY 7      /* Spring 8 */
#define FESTIVAL_SPRING_THANKSGIVING_DAY 13 /* Spring 14 */
#define FESTIVAL_SHEEP_DAY 18               /* Spring 19 */
#define FESTIVAL_COOKING_DAY 23             /* Spring 24 */
#define FESTIVAL_SPRING_CROP_DAY 28         /* Spring 29 */
#define FESTIVAL_CHICKEN_DAY 6              /* Summer 7 */
#define FESTIVAL_MINING_DAY 14              /* Summer 15 */
#define FESTIVAL_HORSE_DAY 22               /* Summer 23 */
#define FESTIVAL_FIREWORKS_DAY 25           /* Summer 26 */
#define FESTIVAL_SUMMER_CROP_DAY 28         /* Summer 29 */
#define FESTIVAL_HARVEST_DAY 7              /* Fall 8 */
#define FESTIVAL_COW_DAY 15                 /* Fall 16 */
#define FESTIVAL_RICE_DAY 23                /* Fall 24 */
#define FESTIVAL_FALL_CROP_DAY 27           /* Fall 28 */
#define FESTIVAL_PUMPKIN_DAY 29             /* Fall 30 */
#define FESTIVAL_SNOW_DAY 3                 /* Winter 4 */
#define FESTIVAL_DOG_DAY 9                  /* Winter 10 */
#define FESTIVAL_WINTER_THANKSGIVING_DAY 13 /* Winter 14 */
#define FESTIVAL_FISHING_CONTEST_DAY 19     /* Winter 20 */
#define FESTIVAL_STARRY_NIGHT_DAY 23        /* Winter 24 */
#define FESTIVAL_NEW_YEARS_EVE_DAY 29       /* Winter 30 */

#define FESTIVAL_COUNT 22

bool festival_gathering_active(void);
bool festival_any_active(void);
bool is_festival_date(void);
FestivalId festival_of_date(const GameDate *date);
FestivalId festival_resolve(GameDate *date);

#endif /* IOH_FESTIVAL_CALENDAR_HPP */
