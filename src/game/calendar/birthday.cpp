/* birthday.cpp: the inhabitants' birthdays: the birthday table, the per-inhabitant season and day
 * queries (the player and the two children keep theirs in game stats), the player's and child's
 * birthday tests, the date-to-inhabitant lookup and the store of the child's birthday. */
#include "game/calendar/birthday.hpp"

#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/script/min_u32.hpp"

// --------------------
// TYPES
// --------------------

/* An inhabitant's birthday: the Season and the day of the season, counted from 1. */
struct BirthdayEntry {
    s8 season;
    s8 day;
};
IOH_CHECK_SIZE(BirthdayEntry, 0x2);

// --------------------
// DATA
// --------------------

/* Per inhabitant id 0..30 (NpcId); -1 where the date is kept in game stats (the player and the
 * children). Popuri, Dr. Trent, Cliff and the Goddess have dates too, but their gift scripts make
 * no birthday test (SCRIPT_CMD_INHABITANT_BIRTHDAY_TODAY). */
static const BirthdayEntry birthday_table[] = {
    {-1, -1},            /* NPC_PLAYER */
    {SEASON_WINTER, 27}, /* NPC_MARK */
    {SEASON_SPRING, 20}, /* NPC_CHELSEA */
    {SEASON_SPRING, 3},  /* NPC_VAUGHN */
    {SEASON_SUMMER, 21}, /* NPC_ELLIOT */
    {SEASON_FALL, 26},   /* NPC_DENNY */
    {SEASON_WINTER, 2},  /* NPC_SHEA */
    {SEASON_SPRING, 13}, /* NPC_PIERRE */
    {SEASON_SPRING, 6},  /* NPC_JULIA */
    {SEASON_SUMMER, 28}, /* NPC_NATALIE */
    {SEASON_FALL, 2},    /* NPC_LANNA */
    {SEASON_WINTER, 12}, /* NPC_SABRINA */
    {SEASON_WINTER, 29}, /* NPC_WITCH_PRINCESS */
    {-1, -1},            /* NPC_CHILD_A */
    {-1, -1},            /* NPC_CHILD_B */
    {SEASON_FALL, 15},   /* NPC_KAREN */
    {SEASON_SUMMER, 3},  /* NPC_POPURI */
    {SEASON_FALL, 19},   /* NPC_DR_TRENT */
    {SEASON_SUMMER, 6},  /* NPC_CLIFF */
    {SEASON_SPRING, 17}, /* NPC_CHEN */
    {SEASON_SUMMER, 30}, /* NPC_CHARLIE */
    {SEASON_FALL, 9},    /* NPC_FELICIA */
    {SEASON_WINTER, 3},  /* NPC_TARO */
    {SEASON_SPRING, 27}, /* NPC_GANNON */
    {SEASON_SUMMER, 12}, /* NPC_ELIZA */
    {SEASON_FALL, 4},    /* NPC_NATHAN */
    {SEASON_WINTER, 17}, /* NPC_ALISA */
    {SEASON_SPRING, 11}, /* NPC_MIRABELLE */
    {SEASON_SUMMER, 17}, /* NPC_REGIS */
    {SEASON_FALL, 20},   /* NPC_WADA */
    {SEASON_SPRING, 8},  /* NPC_HARVEST_GODDESS */
};

// --------------------
// FUNCTIONS
// --------------------

/* Inhabitant `id`'s birthday season, -1 for a visitor. */
int birthday_season_get(int id)
{
    if (InhabitantManager::instance()->is_visitor(id))
        return -1;
    if (id == NPC_PLAYER)
        return (s8)GameState::instance()->stat_get(STAT_PLAYER_BIRTHDAY_SEASON);
    if (id == NPC_CHILD_A || id == NPC_CHILD_B)
        return (s8)GameState::instance()->stat_get(STAT_CHILD_BIRTHDAY_SEASON);
    return birthday_table[id].season;
}

/* Inhabitant `id`'s birthday day of the season (from 0), -1 for a visitor. */
int birthday_day_get(int id)
{
    if (InhabitantManager::instance()->is_visitor(id))
        return -1;
    if (id == NPC_PLAYER)
        return (s8)GameState::instance()->stat_get(STAT_PLAYER_BIRTHDAY_DAY);
    if (id == NPC_CHILD_A || id == NPC_CHILD_B)
        return (s8)GameState::instance()->stat_get(STAT_CHILD_BIRTHDAY_DAY);
    return (s8)(birthday_table[id].day - 1);
}

/* Whether `date` is the player's birthday. */
bool is_player_birthday(GameDate *date)
{
    GameState *state = GameState::instance();

    return date->season == state->stat_get(STAT_PLAYER_BIRTHDAY_SEASON) &&
           date->day == state->stat_get(STAT_PLAYER_BIRTHDAY_DAY);
}

/* Whether there is a child and `date` is its birthday. */
bool is_child_birthday(GameDate *date)
{
    GameState *game_state = GameState::instance();

    return game_state->stat_get(STAT_CHILD_BORN) == 1 &&
           date->season == game_state->stat_get(STAT_CHILD_BIRTHDAY_SEASON) &&
           date->day == game_state->stat_get(STAT_CHILD_BIRTHDAY_DAY);
}

/* The inhabitant whose birthday is `date`, NPC_NONE for none. */
int birthday_inhabitant_get(GameDate *date)
{
    u32 i;
    s8 season = date->season;

    for (i = 0; i < ARRAY_COUNT(birthday_table); i++) {
        if (season != birthday_table[i].season)
            continue;
        if (date->day == birthday_table[i].day - 1)
            return i;
    }
    return NPC_NONE;
}

/* Stores the child's birthday; the year is kept to CHILD_BIRTH_YEAR_MAX. */
void birthday_child_date_store(u32 year, int season, int day)
{
    GameState *game_state = GameState::instance();

    game_state->stat_set(STAT_CHILD_BIRTH_YEAR, min_u32(year, CHILD_BIRTH_YEAR_MAX));
    game_state->stat_set(STAT_CHILD_BIRTHDAY_SEASON, season);
    game_state->stat_set(STAT_CHILD_BIRTHDAY_DAY, day);
}
