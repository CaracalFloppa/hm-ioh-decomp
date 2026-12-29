/* birthday.hpp: the inhabitants' birthdays: the per-inhabitant season and day queries, the
 * player's and child's birthday tests, the date-to-inhabitant lookup and the store of the
 * child's birthday. */
#ifndef IOH_BIRTHDAY_HPP
#define IOH_BIRTHDAY_HPP

#include "common/types.h"

union GameDate;

/* STAT_CHILD_BIRTH_YEAR is a byte stat: birthday_child_date_store keeps the year at most this, and
 * the Assets book (SubShisanMain) shows it + 1, at most 255. */
#define CHILD_BIRTH_YEAR_MAX 254

/* `id` is an NpcId. */
int birthday_season_get(int id);
int birthday_day_get(int id);
bool is_player_birthday(GameDate *date);
bool is_child_birthday(GameDate *date);
int birthday_inhabitant_get(GameDate *date);
void birthday_child_date_store(u32 year, int season, int day);

#endif
