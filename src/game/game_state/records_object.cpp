/* records_object.cpp: the records object: the obfuscated stat bank behind the assets book and the
 * Wi-Fi ranking, the two grids of rank records, the ranking week and last-submission dates.
 *
 * The constructor's only caller is the static initializer of the global objects. */
#include "game/game_state/records_object.hpp"

#include <nitro/mi/memory.h>
#include <nitro/rtc.h>

#include "common/item_ids.hpp"
#include "common/ranking_labels.hpp"

#include "game/calendar/birthday.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"

#include "system/math/random.hpp"

// --------------------
// CONSTANTS
// --------------------

#define RECORDS_CIPHER_START_MASK 7 /* stat_bank_cipher: one of the first eight keys */

// --------------------
// DATA
// --------------------

/* The XOR keys of the stat bank. A stat takes two neighbors of the first eight; after the eighth
 * comes the first again (RECORDS_CIPHER_START_MASK). The ninth key is never read. */
static const u16 records_stat_cipher_table[] = {
    0x4F6A, 0x89C4, 0x57AB, 0x342E, 0x1D5F, 0x7AB1, 0xD389, 0xC813, 0xE236,
};

/* The items the shipping stats count, then the items of the best-quality stats. */
static const ItemId shipping_stat_item_id_table[2 * RECORDS_SHIPPING_STATS] = {
    ITEM_CABBAGE, ITEM_PINEAPPLE, ITEM_BELL_PEPPER, ITEM_APPLE,     ITEM_MATSUTAKE,
    ITEM_RICE,    ITEM_WHEAT,     ITEM_SOYBEAN,     ITEM_BUCKWHEAT, ITEM_EDAMAME,
    ITEM_TURNIP,  ITEM_TOMATO,    ITEM_YAM,         ITEM_GRAPE,     ITEM_TOADSTOOL,
    ITEM_RICE,    ITEM_WHEAT,     ITEM_SOYBEAN,     ITEM_BUCKWHEAT, ITEM_EDAMAME,
};

/* The five ranked stats of each of the ten ranking weeks (the shipping and quality stats move by
 * five in odd ten-week blocks). */
static const int records_rank_stat_id_table[RECORDS_RANK_WEEKS][RECORDS_RANK_STATS] = {
    {RECORDS_STAT_SPRING_INCOME, RECORDS_STAT_SHIPPING_FIRST, RECORDS_STAT_BANKROLL,
     RECORDS_STAT_STAR_SHOPPER, RECORDS_STAT_POPULARITY},
    {RECORDS_STAT_SUMMER_INCOME, RECORDS_STAT_WEEKLY_EGG_SHIPMENT, RECORDS_STAT_TRASH_FISHING,
     RECORDS_STAT_MARATHON_MINER, RECORDS_STAT_QUALITY_FIRST},
    {RECORDS_STAT_FALL_INCOME, RECORDS_STAT_SHIPPING_FIRST + 1, RECORDS_STAT_WEEKLY_FISH_SHIPMENT,
     RECORDS_STAT_WELL_FED_RANCHER, RECORDS_STAT_WONDERFULS_COLLECTION},
    {RECORDS_STAT_WINTER_INCOME, RECORDS_STAT_WEEKLY_MILK_SHIPMENT, RECORDS_STAT_ANIMAL_PETTING,
     RECORDS_STAT_MINE_PITFALL_FINDER, RECORDS_STAT_QUALITY_FIRST + 1},
    {RECORDS_STAT_KING_OF_TRAGEDY, RECORDS_STAT_SHIPPING_FIRST + 2, RECORDS_STAT_FLIRT,
     RECORDS_STAT_DAILY_FISH_CATCH, RECORDS_STAT_WORKER_OF_THE_WEEK},
    {RECORDS_STAT_SPRING_INCOME, RECORDS_STAT_WEEKLY_MINING_SHIPMENT, RECORDS_STAT_MARATHON_MINER,
     RECORDS_STAT_CAREER_FISHER, RECORDS_STAT_QUALITY_FIRST + 2},
    {RECORDS_STAT_SUMMER_INCOME, RECORDS_STAT_SHIPPING_FIRST + 3, RECORDS_STAT_WELL_FED_RANCHER,
     RECORDS_STAT_ANIMAL_AFFECTION, RECORDS_STAT_WONDERFULS_COLLECTION},
    {RECORDS_STAT_FALL_INCOME, RECORDS_STAT_WEEKLY_DISH_SHIPMENT, RECORDS_STAT_MASTER_CHEF,
     RECORDS_STAT_ANIMAL_AWARDS, RECORDS_STAT_QUALITY_FIRST + 3},
    {RECORDS_STAT_WINTER_INCOME, RECORDS_STAT_SHIPPING_FIRST + 4, RECORDS_STAT_POPULARITY,
     RECORDS_STAT_BIRTHDAY_GIFTER, RECORDS_STAT_LOUSY_CHEF},
    {RECORDS_STAT_KING_OF_TRAGEDY, RECORDS_STAT_WEEKLY_WOOL_SHIPMENT, RECORDS_STAT_DAILY_FISH_CATCH,
     RECORDS_STAT_NATTO_COLLECTOR, RECORDS_STAT_QUALITY_FIRST + 4},
};

/* 1 ("cleared"): the stat starts again from 0 in each ranking week that ranks it. A week clears
 * only those among its own five (rank_week_reset). */
static const u8 records_stat_reset_flags[RECORDS_STAT_COUNT] = {
    /* RECORDS_STAT_RANCHER_TITLE */ 0,
    /* RECORDS_STAT_SHIPMENT_VALUE */ 0,
    /* RECORDS_STAT_PEDOMETER_COUNT */ 0,
    /* RECORDS_STAT_FESTIVAL_POINTS */ 0,
    /* RECORDS_STAT_CUMULATIVE_RANK */ 0,
    /* RECORDS_STAT_WORKER_OF_THE_WEEK */ 1, // cleared
    /* RECORDS_STAT_BANKROLL */ 0,
    /* RECORDS_STAT_STAR_SHOPPER */ 0,
    /* RECORDS_STAT_SPRING_INCOME */ 0,
    /* RECORDS_STAT_SUMMER_INCOME */ 0,
    /* RECORDS_STAT_FALL_INCOME */ 0,
    /* RECORDS_STAT_WINTER_INCOME */ 0,
    /* RECORDS_STAT_KING_OF_TRAGEDY */ 0,
    /* RECORDS_STAT_SHIPPING_FIRST */ 1,     // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 1 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 2 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 3 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 4 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 5 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 6 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 7 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_FIRST + 8 */ 1, // cleared
    /* RECORDS_STAT_SHIPPING_LAST */ 1,      // cleared
    /* RECORDS_STAT_QUALITY_FIRST */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 1 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 2 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 3 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 4 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 5 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 6 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 7 */ 0,
    /* RECORDS_STAT_QUALITY_FIRST + 8 */ 0,
    /* RECORDS_STAT_QUALITY_LAST */ 0,
    /* RECORDS_STAT_WEEKLY_MILK_SHIPMENT */ 1, // cleared
    /* RECORDS_STAT_WEEKLY_WOOL_SHIPMENT */ 1, // cleared
    /* RECORDS_STAT_WEEKLY_EGG_SHIPMENT */ 1,  // cleared
    /* RECORDS_STAT_ANIMAL_AWARDS */ 0,
    /* RECORDS_STAT_ANIMAL_AFFECTION */ 0,
    /* RECORDS_STAT_ANIMAL_PETTING */ 0,
    /* RECORDS_STAT_WEEKLY_FISH_SHIPMENT */ 1, // cleared
    /* RECORDS_STAT_DAILY_FISH_CATCH */ 0,
    /* RECORDS_STAT_TRASH_FISHING */ 0,
    /* RECORDS_STAT_CAREER_FISHER */ 0,
    /* RECORDS_STAT_WEEKLY_MINING_SHIPMENT */ 1, // cleared
    /* RECORDS_STAT_MARATHON_MINER */ 0,
    /* RECORDS_STAT_MINE_PITFALL_FINDER */ 0,
    /* RECORDS_STAT_MASTER_CHEF */ 0,
    /* RECORDS_STAT_LOUSY_CHEF */ 1, // cleared
    /* RECORDS_STAT_WELL_FED_RANCHER */ 0,
    /* RECORDS_STAT_WONDERFULS_COLLECTION */ 0,
    /* RECORDS_STAT_NATTO_COLLECTOR */ 0,
    /* RECORDS_STAT_WEEKLY_DISH_SHIPMENT */ 1, // cleared
    /* RECORDS_STAT_POPULARITY */ 0,
    /* RECORDS_STAT_FLIRT */ 0,
    /* RECORDS_STAT_BIRTHDAY_GIFTER */ 0,
};
IOH_CHECK_COUNT(records_stat_reset_flags, RECORDS_STAT_COUNT);

// --------------------
// FUNCTIONS
// --------------------

/* Registers the singleton and clears every field. */
RecordsObject::RecordsObject()
{
    MI_CpuFill8(&rank_date, 0, sizeof(RecordsObject) - sizeof(Singleton<RecordsObject>));
}

RecordsObject::~RecordsObject()
{
}

/* The bytes the save file keeps. */
u8 *RecordsObject::save_block()
{
    return (u8 *)&rank_date;
}

/* Restore them from a save. */
void RecordsObject::save_block_load(const u8 *src)
{
    MI_CpuCopy8(src, &rank_date, sizeof(RecordsObject) - sizeof(Singleton<RecordsObject>));
}

/* The per-stat setters and counters. */
void RecordsObject::rancher_title_set(int value)
{
    stat_bank_set(RECORDS_STAT_RANCHER_TITLE, value);
}

void RecordsObject::shipment_value_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_SHIPMENT_VALUE, amount);
}

void RecordsObject::pedometer_count_set(int value)
{
    stat_bank_set(RECORDS_STAT_PEDOMETER_COUNT, value);
}

void RecordsObject::festival_points_add(int points)
{
    stat_bank_add_clamped(RECORDS_STAT_FESTIVAL_POINTS, points);
}

void RecordsObject::cumulative_rank_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_CUMULATIVE_RANK, amount);
}

void RecordsObject::worker_of_the_week_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_WORKER_OF_THE_WEEK, amount);
}

void RecordsObject::bankroll_set(int value)
{
    stat_bank_set(RECORDS_STAT_BANKROLL, value);
}

void RecordsObject::star_shopper_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_STAR_SHOPPER, amount);
}

void RecordsObject::season_income_set(int season, int value)
{
    if (season < 0 || season >= SEASON_COUNT)
        return;
    stat_bank_set(season + RECORDS_STAT_SPRING_INCOME, value);
}

/* The storm-damage tally: Ground::debris_place adds 20 for a Typhoon or Blizzard night, and in such
 * a night 3 for every piece of debris it places and 2 for every tilled cell it turns back into
 * untilled soil. */
void RecordsObject::storm_damage_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_KING_OF_TRAGEDY, amount);
}

/* Count a shipment of item `id` in its shipping stat. */
void RecordsObject::shipping_stat_add(int id, int amount)
{
    int stat = shipping_stat_index(id);

    if (stat == RECORDS_STAT_NONE)
        return;
    stat_bank_add_clamped(stat, amount);
}

/* The shipping stat of item `id`, RECORDS_STAT_NONE for none. */
int RecordsObject::shipping_stat_index(int id)
{
    int i;
    int stat = RECORDS_STAT_NONE;

    for (i = 0; i < RECORDS_SHIPPING_STATS; i++) {
        if (id == shipping_stat_item_id_table[i]) {
            stat = i + RECORDS_STAT_SHIPPING_FIRST;
            break;
        }
    }
    if (stat != RECORDS_STAT_NONE)
        return stat;
    if (id == ITEM_MILK)
        stat = RECORDS_STAT_WEEKLY_MILK_SHIPMENT;
    if (id == ITEM_WOOL)
        stat = RECORDS_STAT_WEEKLY_WOOL_SHIPMENT;
    if (id == ITEM_EGG)
        stat = RECORDS_STAT_WEEKLY_EGG_SHIPMENT;
    if (id >= ITEM_FISH_S && id <= ITEM_FISH_L)
        stat = RECORDS_STAT_WEEKLY_FISH_SHIPMENT;
    if (id >= ITEM_SALAD && id < ITEM_FAILED_DISH)
        stat = RECORDS_STAT_WEEKLY_DISH_SHIPMENT;
    if (id < ITEM_JUNK_ORE)
        return stat;
    if (id < ITEM_THE_SPRING_SUN)
        stat = RECORDS_STAT_WEEKLY_MINING_SHIPMENT;
    return stat;
}

/* Raise item `id`'s best-quality stat to `quality`, a shipment's quality, size and freshness added
 * up; a lower one changes nothing. */
void RecordsObject::shipping_quality_stat_raise(int id, unsigned int quality)
{
    int stat = shipping_quality_stat_index(id);
    unsigned int best;

    if (stat == RECORDS_STAT_NONE)
        return;
    best = stat_bank_get(stat);
    if (quality <= best)
        return;
    stat_bank_set(stat, quality);
}

/* The best-quality stat of item `id`, RECORDS_STAT_NONE for none. */
int RecordsObject::shipping_quality_stat_index(int id)
{
    int i;
    int stat = RECORDS_STAT_NONE;

    for (i = 0; i < RECORDS_SHIPPING_STATS; i++) {
        ItemId item = shipping_stat_item_id_table[i + RECORDS_SHIPPING_STATS];
        if (id == item) {
            stat = i + RECORDS_STAT_QUALITY_FIRST;
            break;
        }
    }
    return stat;
}

void RecordsObject::animal_awards_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_ANIMAL_AWARDS, amount);
}

void RecordsObject::animal_affection_set(int value)
{
    stat_bank_set(RECORDS_STAT_ANIMAL_AFFECTION, value);
}

void RecordsObject::animal_petting_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_ANIMAL_PETTING, amount);
}

/* The day's total catch length in cm (every catch adds its length: two 22 cm fish
 * make 44), the best day kept in RECORDS_STAT_DAILY_FISH_CATCH. */
void RecordsObject::day_catch_length_set(int value)
{
    day_catch_length = value;
}

void RecordsObject::day_catch_length_add(int length)
{
    day_catch_length += length;
}

void RecordsObject::day_catch_length_keep_best()
{
    u32 best = stat_bank_get(RECORDS_STAT_DAILY_FISH_CATCH);
    u32 total = day_catch_length;

    if (best < total)
        stat_bank_set(RECORDS_STAT_DAILY_FISH_CATCH, total);
}

void RecordsObject::trash_fishing_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_TRASH_FISHING, amount);
}

void RecordsObject::career_fisher_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_CAREER_FISHER, amount);
}

/* One mine trip's total value of the finds taken (ores, gems, Lithographs:
 * Copper 10 + Silver 12 make 22), the best trip kept in RECORDS_STAT_MARATHON_MINER. */
void RecordsObject::mine_trip_value_set(int value)
{
    mine_trip_value = value;
}

void RecordsObject::mine_trip_value_add(int amount)
{
    mine_trip_value += amount;
}

void RecordsObject::mine_trip_value_keep_best()
{
    u32 best = stat_bank_get(RECORDS_STAT_MARATHON_MINER);
    u32 total = mine_trip_value;

    if (best < total)
        stat_bank_set(RECORDS_STAT_MARATHON_MINER, total);
}

void RecordsObject::mine_pitfall_finder_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_MINE_PITFALL_FINDER, amount);
}

void RecordsObject::master_chef_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_MASTER_CHEF, amount);
}

void RecordsObject::lousy_chef_add(int amount)
{
    stat_bank_add_clamped(RECORDS_STAT_LOUSY_CHEF, amount);
}

/* The Fullness of everything eaten today (Player::eat_item_apply), whether or not the gauge had
 * room for it; the best day is kept in RECORDS_STAT_WELL_FED_RANCHER. */
void RecordsObject::day_fullness_set(int value)
{
    day_fullness = value;
}

void RecordsObject::day_fullness_add(int amount)
{
    day_fullness += amount;
}

void RecordsObject::day_fullness_keep_best()
{
    u32 best = stat_bank_get(RECORDS_STAT_WELL_FED_RANCHER);
    u32 total = day_fullness;

    if (best < total)
        stat_bank_set(RECORDS_STAT_WELL_FED_RANCHER, total);
}

void RecordsObject::wonderfuls_collection_set(int value)
{
    stat_bank_set(RECORDS_STAT_WONDERFULS_COLLECTION, value);
}

void RecordsObject::natto_collector_set(int value)
{
    stat_bank_set(RECORDS_STAT_NATTO_COLLECTOR, value);
}

void RecordsObject::popularity_set(int value)
{
    stat_bank_set(RECORDS_STAT_POPULARITY, value);
}

void RecordsObject::flirt_set(int value)
{
    stat_bank_set(RECORDS_STAT_FLIRT, value);
}

/* Add `amount` to the birthday stat when today is inhabitant `npc`'s birthday. */
void RecordsObject::birthday_gift_add(int npc, int amount)
{
    GameDate today;
    GameDate now;
    int season;
    int day;

    game_date_get(&now);
    today = now;
    season = birthday_season_get(npc);
    day = birthday_day_get(npc);
    if (today.season != season || today.day != day)
        return;
    stat_bank_add_clamped(RECORDS_STAT_BIRTHDAY_GIFTER, amount);
}

/* Write one stat: unmask the bank, store, pick a new key and mask it again. */
void RecordsObject::stat_bank_set(int stat, int value)
{
    int i;

    for (i = 0; i < RECORDS_STAT_COUNT; i++)
        stat_bank[i] ^= stat_bank_cipher(i);
    stat_bank[stat] = value;
    /* Every write takes a new key from rand_u32, so each records update (a shipment, a catch, a
     * purchase) also steps the game's shared random sequence. */
    cipher_key = rand_u32() ^ RECORDS_CIPHER_SALT;
    for (i = 0; i < RECORDS_STAT_COUNT; i++)
        stat_bank[i] ^= stat_bank_cipher(i);
}

/* Read one stat. */
int RecordsObject::stat_bank_get(int stat)
{
    int masked = stat_bank[stat];

    return masked ^ stat_bank_cipher(stat);
}

/* The mask of stat `i` under the current key (0: the bank is plain). */
int RecordsObject::stat_bank_cipher(int i)
{
    u32 key = cipher_key;
    int mask = 0;

    if (key != 0) {
        int start = (((key >> 16) & RECORDS_CIPHER_START_MASK) + i) & RECORDS_CIPHER_START_MASK;
        mask = records_stat_cipher_table[start] << 16 |
               records_stat_cipher_table[(start + 1) & RECORDS_CIPHER_START_MASK];
    }
    return mask;
}

/* Add to one stat, clamped to 0..GAME_COUNTER_MAX. */
void RecordsObject::stat_bank_add_clamped(int stat, int amount)
{
    int x = stat_bank_get(stat);

    x += amount;
    if (x < 0)
        x = 0;
    else if (x > GAME_COUNTER_MAX)
        x = GAME_COUNTER_MAX;
    stat_bank_set(stat, x);
}

/* The display entry of stat `i`: its value and no place. */
StatEntry *RecordsObject::stat_entry_init(int i)
{
    stats[i].score = stat_bank_get(i);
    stats[i].place = STAT_PLACE_NONE;
    return &stats[i];
}

/* The entry's title prefix (GameState::rancher_title_format). */
void RecordsObject::stat_entry_title_prefix_set(int i, int title_prefix)
{
    stats[i].title_prefix = title_prefix;
}

StatEntry *RecordsObject::stat_entry(int i)
{
    return &stats[i];
}

/* The rank records. */
RankRecord *RecordsObject::regular_rank(int stat, int place)
{
    return &regular_grid[stat][place];
}

RankRecord *RecordsObject::weekly_rank(int stat, int place)
{
    return &weekly_grid[stat][place];
}

/* The ranking week the rank date falls in. */
int RecordsObject::rank_week_index()
{
    return week_index(&rank_date);
}

/* The five ranked stats of the rank date's week. */
int RecordsObject::rank_week_stats_fill(s32 *stats)
{
    int week = week_index(&rank_date);

    return week_stats_fill(week, stats);
}

/* Start a ranking week on `date`: clear the week's ranked stats that reset and their entries'
 * places. */
void RecordsObject::rank_week_reset(const RTCDate *date)
{
    s32 row[RECORDS_RANK_STATS];
    int i;

    rank_date = *date;
    rank_week_stats_fill(row);
    for (i = 0; i < ARRAY_COUNT(row); i++) {
        if (records_stat_reset_flags[row[i]] != 0)
            stat_bank_set(row[i], 0);
        stats[row[i]].place = 0;
    }
}

/* The entry's place, at most STAT_PLACE_MAX. */
void RecordsObject::stat_entry_place_set(int i, unsigned int place)
{
    if (place > STAT_PLACE_MAX)
        place = STAT_PLACE_MAX;
    stats[i].place = place;
}

/* Store a rank record. */
void RecordsObject::regular_rank_write(int stat, int place, const RankRecord *record)
{
    MI_CpuCopy8(record, &regular_grid[stat][place], sizeof(RankRecord));
}

void RecordsObject::weekly_rank_write(int stat, int place, const RankRecord *record)
{
    MI_CpuCopy8(record, &weekly_grid[stat][place], sizeof(RankRecord));
}

/* The last submission (a date and a time). */
void RecordsObject::last_submit_set(const RTCDate *date, const RTCTime *time)
{
    last_submit_date = *date;
    last_submit_time = *time;
}

/* The ranking's clock: a submission at most every RECORDS_SUBMIT_INTERVAL_HOURS, the weeks from the
 * epoch (a Sunday), closed from Saturday RECORDS_WEEK_CLOSE_HOUR to Sunday
 * RECORDS_WEEK_OPEN_HOUR. */
#define RECORDS_SUBMIT_INTERVAL_HOURS 12
#define RECORDS_WEEK_OPEN_HOUR 7
#define RECORDS_WEEK_CLOSE_HOUR 23
/* The ranking weeks' epoch, a Sunday: 2006-09-10 (RTCDate's year counts from 2000). */
#define RANKING_EPOCH_YEAR 6
#define RANKING_EPOCH_MONTH 9
#define RANKING_EPOCH_DAY 10

/* Whether `date`/`time` is more than 12 hours after the last submission (a new one is allowed). */
bool RecordsObject::submit_allowed(const RTCDate *date, const RTCTime *time)
{
    bool allowed = false;
    int days = day_diff(&last_submit_date, date);

    if (days > 1) {
        allowed = true;
    } else if (days >= 0) {
        int minutes =
            (days * HOURS_PER_DAY + time->hour - last_submit_time.hour) * MINUTES_PER_HOUR;
        int late = minutes - last_submit_time.minute;

        late += time->minute;
        /* A negative `late` (the console clock set back within the day) passes as a huge
         * unsigned value and allows a submit; a date before the last submission's never does. */
        if ((unsigned int)late > RECORDS_SUBMIT_INTERVAL_HOURS * MINUTES_PER_HOUR)
            allowed = true;
    }
    return allowed;
}

/* Today's date. */
void RecordsObject::current_date_set(const RTCDate *date)
{
    current_date = *date;
}

/* The ranking week before today's. */
int RecordsObject::last_week_index()
{
    return week_index(&current_date) - 1;
}

/* That week's five ranked stats. */
int RecordsObject::last_week_stats_fill(s32 *stats)
{
    int week = last_week_index();

    return week_stats_fill(week, stats);
}

/* `week`'s five ranked stats: row week % 10 of the table, the shipping and
 * quality stats moved by five in odd ten-week blocks; -1 before the first week. */
int RecordsObject::week_stats_fill(int week, s32 *out)
{
    int block;
    const int *row;
    int i;
    int shift;

    if (week < 0)
        return -1;
    block = week / RECORDS_RANK_WEEKS;
    row = records_rank_stat_id_table[week % RECORDS_RANK_WEEKS];
    shift = (block & 1) * RECORDS_RANK_SHIPPING_HALF;
    for (i = 0; i < RECORDS_RANK_STATS; i++) {
        out[i] = *row;
        if (*row >= RECORDS_STAT_SHIPPING_FIRST && *row <= RECORDS_STAT_QUALITY_LAST)
            out[i] += shift;
        row++;
    }
    return 0;
}

/* The label row of a stat: the ten shipping stats share RANKING_TOP_SHIPPER and the ten quality
 * stats RANKING_QUALITY, the others have one each. */
int RecordsObject::stat_label_index(int stat)
{
    int index;

    if (stat < RECORDS_STAT_SHIPPING_FIRST)
        return stat;
    if (stat >= RECORDS_STAT_SHIPPING_FIRST && stat <= RECORDS_STAT_QUALITY_LAST) {
        if (stat < RECORDS_STAT_QUALITY_FIRST)
            return RANKING_TOP_SHIPPER;
        return RANKING_QUALITY;
    }
    if (stat > RECORDS_STAT_QUALITY_LAST)
        index = stat - (RECORDS_STAT_QUALITY_LAST - RANKING_QUALITY);
    /* Always set here: every other stat has returned above. */
    return index;
}

/* The item a shipping or quality stat counts, -1 for other stats. */
int RecordsObject::stat_item_id(int stat)
{
    if (stat >= RECORDS_STAT_SHIPPING_FIRST && stat <= RECORDS_STAT_QUALITY_LAST)
        return shipping_stat_item_id_table[stat - RECORDS_STAT_SHIPPING_FIRST];
    return -1;
}

/* Minutes since the start of `date`'s week at `time`, plus one week; 0 before the
 * first week. */
int RecordsObject::week_minutes(const RTCDate *date, const RTCTime *time)
{
    int days = days_since_epoch(date);
    int minutes;

    if (days < 0)
        return 0;
    minutes = DAYS_PER_WEEK * HOURS_PER_DAY * MINUTES_PER_HOUR;
    minutes +=
        ((days % DAYS_PER_WEEK) * HOURS_PER_DAY + time->hour) * MINUTES_PER_HOUR + time->minute;
    return minutes;
}

/* False on Sunday mornings before 7:00, on Saturday nights from 23:00 and before the first week. */
bool RecordsObject::is_ranking_open(const RTCDate *date, const RTCTime *time)
{
    int days = days_since_epoch(date);
    int weekday;

    if (days < 0)
        return false;
    weekday = days % DAYS_PER_WEEK;
    if (weekday == RTC_WEEK_SUNDAY) {
        if (time->hour < RECORDS_WEEK_OPEN_HOUR)
            return false;
    }
    if (weekday == RTC_WEEK_SATURDAY) {
        if (time->hour >= RECORDS_WEEK_CLOSE_HOUR)
            return false;
    }
    return true;
}

/* The ranking week `date` falls in, -1 before the first. */
int RecordsObject::week_index(const RTCDate *date)
{
    int days = days_since_epoch(date);

    if (days < 0)
        return -1;
    return days / DAYS_PER_WEEK;
}

/* Days from the ranking epoch to `date`. */
int RecordsObject::days_since_epoch(const RTCDate *date)
{
    RTCDate epoch;

    epoch.year = RANKING_EPOCH_YEAR;
    epoch.month = RANKING_EPOCH_MONTH;
    epoch.day = RANKING_EPOCH_DAY;
    epoch.week = RTC_WEEK_SUNDAY;
    return day_diff(&epoch, date);
}

/* Days from `from` to `to`. */
int RecordsObject::day_diff(const RTCDate *from, const RTCDate *to)
{
    int from_day = RTC_ConvertDateToDay(from);
    int to_day = RTC_ConvertDateToDay(to);

    return to_day - from_day;
}
