/* festival_calendar.cpp: the festival calendar: which festival a date holds and whether one is on
 * today. */
#include "game/calendar/festival_calendar.hpp"

#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Whether a festival that gathers the inhabitants is on today (STAT_FESTIVAL_ACTIVE): any but the
 * two Thanksgivings, the Pumpkin Festival and the Starry Night. ScheduleLoader::schedule_select
 * takes the SCHEDULE_DAY_FESTIVAL schedules then. */
bool festival_gathering_active(void)
{
    GameDate date;
    FestivalId festival;

    if (GameState::instance()->stat_get(STAT_FESTIVAL_ACTIVE) == 0)
        return false;
    game_date_get(&date);
    festival = festival_resolve(&date);
    if (festival == FESTIVAL_NONE || festival == FESTIVAL_SPRING_THANKSGIVING ||
        festival == FESTIVAL_PUMPKIN || festival == FESTIVAL_WINTER_THANKSGIVING ||
        festival == FESTIVAL_STARRY_NIGHT)
        return false;
    return true;
}

/* Whether any festival is on today (STAT_FESTIVAL_ACTIVE). */
bool festival_any_active(void)
{
    GameDate date;
    FestivalId festival;

    if (GameState::instance()->stat_get(STAT_FESTIVAL_ACTIVE) == 0)
        return false;
    game_date_get(&date);
    festival = festival_resolve(&date);
    return festival != FESTIVAL_NONE;
}

/* Whether today is a festival's date, held or not. */
bool is_festival_date(void)
{
    GameDate date;
    FestivalId festival;

    game_date_get(&date);
    festival = festival_of_date(&date);
    return festival != FESTIVAL_NONE;
}

/* The festival on `date`'s season and day, held or not, or FESTIVAL_NONE. */
FestivalId festival_of_date(const GameDate *date)
{
    s8 season = date->season;

    if (season == SEASON_SPRING && date->day == 0)
        return FESTIVAL_RICE_CAKE;
    if (season == SEASON_SPRING && date->day == FESTIVAL_HARVEST_GODDESS_DAY)
        return FESTIVAL_HARVEST_GODDESS;
    if (season == SEASON_SPRING && date->day == FESTIVAL_SPRING_THANKSGIVING_DAY)
        return FESTIVAL_SPRING_THANKSGIVING;
    if (season == SEASON_SPRING && date->day == FESTIVAL_SHEEP_DAY)
        return FESTIVAL_SHEEP;
    if (season == SEASON_SPRING && date->day == FESTIVAL_COOKING_DAY)
        return FESTIVAL_COOKING;
    if (season == SEASON_SPRING && date->day == FESTIVAL_SPRING_CROP_DAY)
        return FESTIVAL_SPRING_CROP;
    if (season == SEASON_SUMMER && date->day == FESTIVAL_CHICKEN_DAY)
        return FESTIVAL_CHICKEN;
    if (season == SEASON_SUMMER && date->day == FESTIVAL_MINING_DAY)
        return FESTIVAL_MINING;
    if (season == SEASON_SUMMER && date->day == FESTIVAL_HORSE_DAY)
        return FESTIVAL_HORSE;
    if (season == SEASON_SUMMER && date->day == FESTIVAL_FIREWORKS_DAY)
        return FESTIVAL_FIREWORKS;
    if (season == SEASON_SUMMER && date->day == FESTIVAL_SUMMER_CROP_DAY)
        return FESTIVAL_SUMMER_CROP;
    if (season == SEASON_FALL && date->day == FESTIVAL_HARVEST_DAY)
        return FESTIVAL_HARVEST;
    if (season == SEASON_FALL && date->day == FESTIVAL_COW_DAY)
        return FESTIVAL_COW;
    if (season == SEASON_FALL && date->day == FESTIVAL_RICE_DAY)
        return FESTIVAL_RICE;
    if (season == SEASON_FALL && date->day == FESTIVAL_FALL_CROP_DAY)
        return FESTIVAL_FALL_CROP;
    if (season == SEASON_FALL && date->day == FESTIVAL_PUMPKIN_DAY)
        return FESTIVAL_PUMPKIN;
    if (season == SEASON_WINTER && date->day == FESTIVAL_SNOW_DAY)
        return FESTIVAL_SNOW;
    if (season == SEASON_WINTER && date->day == FESTIVAL_DOG_DAY)
        return FESTIVAL_DOG;
    if (season == SEASON_WINTER && date->day == FESTIVAL_WINTER_THANKSGIVING_DAY)
        return FESTIVAL_WINTER_THANKSGIVING;
    if (season == SEASON_WINTER && date->day == FESTIVAL_FISHING_CONTEST_DAY)
        return FESTIVAL_FISHING_CONTEST;
    if (season == SEASON_WINTER && date->day == FESTIVAL_STARRY_NIGHT_DAY)
        return FESTIVAL_STARRY_NIGHT;
    if (season == SEASON_WINTER && date->day == FESTIVAL_NEW_YEARS_EVE_DAY)
        return FESTIVAL_NEW_YEARS_EVE;
    return FESTIVAL_NONE;
}

/* The festival held on `date`, or FESTIVAL_NONE: its date's festival when its conditions hold. Most
 * need Kalen met; the Thanksgivings and the Starry Night need nothing. */
FestivalId festival_resolve(GameDate *date)
{
    FestivalId idx;
    int residents_come;
    GameState *game_state;

    game_state = GameState::instance();
    idx = festival_of_date(date);
    if (idx == FESTIVAL_NONE)
        return FESTIVAL_NONE;
    residents_come = game_state->residents_all_come();
    if (date->year >= game_year(2) && idx == FESTIVAL_RICE_CAKE) {
        if (game_state->stat_get(STAT_KALEN_MET) == 1)
            return FESTIVAL_RICE_CAKE;
    }
    if (idx == FESTIVAL_HARVEST_GODDESS) {
        if (game_state->stat_get(STAT_KALEN_MET) == 1 &&
            game_state->stat_get(STAT_GODDESS_FESTIVAL_PLANNED) == 1 &&
            game_state->inhabitant_state_get(NPC_NATHAN) != INHABITANT_NOT_COME &&
            game_state->inhabitant_state_get(NPC_ALISA) != INHABITANT_NOT_COME &&
            residents_come != 0)
            return FESTIVAL_HARVEST_GODDESS;
    }
    if (idx == FESTIVAL_SPRING_THANKSGIVING)
        return FESTIVAL_SPRING_THANKSGIVING;
    if (idx == FESTIVAL_SHEEP && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_SHEEP;
    if (idx == FESTIVAL_COOKING && game_state->stat_get(STAT_KALEN_MET) == 1 &&
        game_state->inhabitant_state_get(NPC_PIERRE) != INHABITANT_NOT_COME)
        return FESTIVAL_COOKING;
    if (idx == FESTIVAL_SPRING_CROP && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_SPRING_CROP;
    if (idx == FESTIVAL_CHICKEN && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_CHICKEN;
    if (idx == FESTIVAL_MINING && game_state->stat_get(STAT_KALEN_MET) == 1 &&
        game_state->inhabitant_state_get(NPC_REGIS) != INHABITANT_NOT_COME &&
        game_state->inhabitant_state_get(NPC_SABRINA) != INHABITANT_NOT_COME)
        return FESTIVAL_MINING;
    if (idx == FESTIVAL_HORSE && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_HORSE;
    if (idx == FESTIVAL_FIREWORKS && game_state->stat_get(STAT_KALEN_MET) == 1 &&
        residents_come != 0 && game_state->stat_get(STAT_FIREWORKS_ANNOUNCED) == 1)
        return FESTIVAL_FIREWORKS;
    if (idx == FESTIVAL_SUMMER_CROP && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_SUMMER_CROP;
    if (idx == FESTIVAL_HARVEST && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_HARVEST;
    if (idx == FESTIVAL_COW && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_COW;
    if (idx == FESTIVAL_RICE && game_state->stat_get(STAT_KALEN_MET) == 1 &&
        game_state->stat_get(STAT_RICE_SHIPPED_YEAR) != 0)
        return FESTIVAL_RICE;
    if (idx == FESTIVAL_FALL_CROP && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_FALL_CROP;
    if (idx == FESTIVAL_PUMPKIN) {
        if (game_state->inhabitant_state_get(NPC_CHARLIE) == INHABITANT_PRESENT ||
            game_state->inhabitant_state_get(NPC_ELIZA) == INHABITANT_PRESENT ||
            game_state->inhabitant_state_get(NPC_POPURI) == INHABITANT_PRESENT ||
            game_state->stat_get(STAT_MARRIED) != 0)
            return FESTIVAL_PUMPKIN;
    }
    if (idx == FESTIVAL_SNOW && game_state->stat_get(STAT_KALEN_MET) == 1 && residents_come != 0 &&
        game_state->stat_get(STAT_SNOW_FESTIVAL_ANNOUNCED) == 1)
        return FESTIVAL_SNOW;
    if (idx == FESTIVAL_DOG && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_DOG;
    if (idx == FESTIVAL_WINTER_THANKSGIVING)
        return FESTIVAL_WINTER_THANKSGIVING;
    if (idx == FESTIVAL_FISHING_CONTEST && game_state->stat_get(STAT_KALEN_MET) == 1 &&
        game_state->inhabitant_state_get(NPC_DENNY) != INHABITANT_NOT_COME &&
        game_state->inhabitant_state_get(NPC_LANNA) != INHABITANT_NOT_COME)
        return FESTIVAL_FISHING_CONTEST;
    if (idx == FESTIVAL_STARRY_NIGHT)
        return FESTIVAL_STARRY_NIGHT;
    if (idx == FESTIVAL_NEW_YEARS_EVE && game_state->stat_get(STAT_KALEN_MET) == 1)
        return FESTIVAL_NEW_YEARS_EVE;
    return FESTIVAL_NONE;
}
