/* records_object.hpp: the records object reached through RecordsObject::instance(). Its data:
 * the 55-stat bank, the two 5x10 ranking record grids and the week and last-submission dates. */
#ifndef IOH_RECORDS_OBJECT_H
#define IOH_RECORDS_OBJECT_H

#include <nitro/rtc.h>

#include "common/singleton.h"
#include "common/types.h"

/* One stat as the screens show it, beside the obfuscated stat bank: the bank's value, the player's
 * ranking place (0..STAT_PLACE_MAX, STAT_PLACE_NONE = none) and the title prefix, as bitfields. */
#define STAT_PLACE_MAX 99999   /* stat_entry_place_set clamps to it */
#define STAT_PLACE_NONE 100000 /* stat_entry_init: no place yet */
struct StatEntry {
    s32 score;
    u32 place : 24;
    u32 title_prefix : 8;
};

/* One record of a ranking: a place of the weekly grid or the regular grid (weekly_rank,
 * regular_rank and their _write). */
struct RankRecord {
    u32 score; /* the ranked player's value of the stat */
    u16 place;
    u8 title_prefix;
    char name[13]; /* the player's name as the ranking shows it */
};

/* The stat bank's stats, named from the ranking each one feeds (stat_label_index;
 * common/ranking_labels.hpp has the titles): the shipping stats share RANKING_TOP_SHIPPER, the
 * quality stats RANKING_QUALITY. */
enum RecordsStat {
    RECORDS_STAT_RANCHER_TITLE = 0x00,
    RECORDS_STAT_SHIPMENT_VALUE = 0x01, /* Player::shipping_income_payout: pending_income */
    RECORDS_STAT_PEDOMETER_COUNT = 0x02,
    RECORDS_STAT_FESTIVAL_POINTS = 0x03, /* SCRIPT_CMD_FESTIVAL_POINTS_ADD */
    RECORDS_STAT_CUMULATIVE_RANK = 0x04, /* the Cumulative Rank: WifiGame::weekly_rank_points_add */
    /* +1 a tool swing that worked, a hit on the wild dog, an animal brushed, its product taken */
    RECORDS_STAT_WORKER_OF_THE_WEEK = 0x05,
    RECORDS_STAT_BANKROLL = 0x06,
    RECORDS_STAT_STAR_SHOPPER = 0x07,  /* GameState::ledger_day_add: expense */
    RECORDS_STAT_SPRING_INCOME = 0x08, /* the season's income: season_income_set's season + this */
    RECORDS_STAT_SUMMER_INCOME = 0x09,
    RECORDS_STAT_FALL_INCOME = 0x0A,
    RECORDS_STAT_WINTER_INCOME = 0x0B,
    RECORDS_STAT_KING_OF_TRAGEDY = 0x0C, /* storm_damage_add: a storm night's damage on the ranch */
    /* the shipments of the first ten of shipping_stat_item_id_table */
    RECORDS_STAT_SHIPPING_FIRST = 0x0D,
    RECORDS_STAT_SHIPPING_LAST = 0x16,
    RECORDS_STAT_QUALITY_FIRST = 0x17, /* the best quality of the table's last ten */
    RECORDS_STAT_QUALITY_LAST = 0x20,
    RECORDS_STAT_WEEKLY_MILK_SHIPMENT = 0x21,
    RECORDS_STAT_WEEKLY_WOOL_SHIPMENT = 0x22,
    RECORDS_STAT_WEEKLY_EGG_SHIPMENT = 0x23,
    RECORDS_STAT_ANIMAL_AWARDS = 0x24,
    RECORDS_STAT_ANIMAL_AFFECTION = 0x25,
    /* the animals petted: every friendship gain of 1 to 9 points that a script gives an animal
     * (SCRIPT_CMD_ANIMAL_ADD_FRIENDSHIP), and each animal's first holding of a day */
    RECORDS_STAT_ANIMAL_PETTING = 0x26,
    RECORDS_STAT_WEEKLY_FISH_SHIPMENT = 0x27,
    /* the best day's total catch length (cm), from day_catch_length */
    RECORDS_STAT_DAILY_FISH_CATCH = 0x28,
    RECORDS_STAT_TRASH_FISHING = 0x29, /* fish_catch_roll, index >= FISH_SPECIES_FISH_COUNT */
    RECORDS_STAT_CAREER_FISHER = 0x2A, /* fish_catch_roll, index < FISH_SPECIES_FISH_COUNT */
    RECORDS_STAT_WEEKLY_MINING_SHIPMENT = 0x2B,
    RECORDS_STAT_MARATHON_MINER = 0x2C, /* the best mine trip's total value, from mine_trip_value */
    RECORDS_STAT_MINE_PITFALL_FINDER = 0x2D,
    RECORDS_STAT_MASTER_CHEF = 0x2E,
    RECORDS_STAT_LOUSY_CHEF = 0x2F,
    RECORDS_STAT_WELL_FED_RANCHER = 0x30, /* the best day's fullness, from day_fullness */
    RECORDS_STAT_WONDERFULS_COLLECTION = 0x31,
    RECORDS_STAT_NATTO_COLLECTOR = 0x32,
    RECORDS_STAT_WEEKLY_DISH_SHIPMENT = 0x33,
    RECORDS_STAT_POPULARITY = 0x34,
    RECORDS_STAT_FLIRT = 0x35,
    RECORDS_STAT_BIRTHDAY_GIFTER = 0x36, /* birthday_gift_add */
    RECORDS_STAT_COUNT = 0x37,           /* the bank's stats (0x37 = the ranking list's length) */
    RECORDS_STAT_NONE = 0x38             /* "no stat" (shipping_stat_index) */
};
/* The shipping stats and the quality stats: one each for the RECORDS_SHIPPING_STATS crops of
 * shipping_stat_item_id_table, the quality stats' crops after them. */
#define RECORDS_SHIPPING_STATS 10
/* The weekly rankings' cycle (week_stats_fill): RECORDS_RANK_WEEKS weeks of RECORDS_RANK_STATS
 * stats each; every other cycle ranks the other half of the shipping and quality stats. */
#define RECORDS_RANK_WEEKS 10
#define RECORDS_RANK_STATS 5
#define RECORDS_RANK_SHIPPING_HALF (RECORDS_SHIPPING_STATS / 2)

/* The ranking grids (weekly_grid, regular_grid): RANK_GRID_STATS stats, each ranked to
 * RANK_GRID_PLACES places. The regular grid ranks the regular stats (0 .. RANK_GRID_STATS - 1), the
 * weekly grid a week's five (rank_week_stats_fill). */
#define RANK_GRID_STATS 5
#define RANK_GRID_PLACES 10
/* The stats a submission uploads (WifiGame, WIFI_RECORDS_SUBMIT_SCORE): the regular stats, then
 * this week's. */
#define RANK_SUBMIT_STATS (RANK_GRID_STATS * 2)

/* Mixed into every new stat bank key: cipher_key = rand_u32() ^ RECORDS_CIPHER_SALT
 * (stat_bank_set). */
#define RECORDS_CIPHER_SALT 0x1E66E051

/* The records object (records_object.cpp). Its members are saved as they are in each slot's Wi-Fi
 * data page (SaveWifiPage::records, docs/systems/game-state-and-saves.md), so the layout here is
 * the save's. */
struct RecordsObject : Singleton<RecordsObject> {
    RecordsObject();
    virtual ~RecordsObject();

    u8 *save_block();
    void save_block_load(const u8 *src);
    void rancher_title_set(int value);
    void shipment_value_add(int amount);
    void pedometer_count_set(int value);
    void festival_points_add(int points);
    void cumulative_rank_add(int amount);
    void worker_of_the_week_add(int amount);
    void bankroll_set(int value);
    void star_shopper_add(int amount);
    void season_income_set(int season, int value);
    void storm_damage_add(int amount);
    /* `id` is an ItemId. */
    void shipping_stat_add(int id, int amount);
    int shipping_stat_index(int id);
    void shipping_quality_stat_raise(int id, unsigned int quality);
    int shipping_quality_stat_index(int id);
    void animal_awards_add(int amount);
    void animal_affection_set(int value);
    void animal_petting_add(int amount);
    void day_catch_length_set(int value);
    void day_catch_length_add(int length);
    void day_catch_length_keep_best();
    void trash_fishing_add(int amount);
    void career_fisher_add(int amount);
    void mine_trip_value_set(int value);
    void mine_trip_value_add(int amount);
    void mine_trip_value_keep_best();
    void mine_pitfall_finder_add(int amount);
    void master_chef_add(int amount);
    void lousy_chef_add(int amount);
    void day_fullness_set(int value);
    void day_fullness_add(int amount);
    void day_fullness_keep_best();
    void wonderfuls_collection_set(int value);
    void natto_collector_set(int value);
    void popularity_set(int value);
    void flirt_set(int value);
    void birthday_gift_add(int npc, int amount);
    void stat_bank_set(int stat, int value);
    int stat_bank_get(int stat);
    int stat_bank_cipher(int i);
    void stat_bank_add_clamped(int stat, int amount);
    StatEntry *stat_entry_init(int i);
    void stat_entry_title_prefix_set(int i, int title_prefix);
    StatEntry *stat_entry(int i);
    RankRecord *regular_rank(int stat, int place);
    RankRecord *weekly_rank(int stat, int place);
    int rank_week_index();
    int rank_week_stats_fill(s32 *stats);
    void rank_week_reset(const RTCDate *date);
    void stat_entry_place_set(int i, unsigned int place);
    void regular_rank_write(int stat, int place, const RankRecord *record);
    void weekly_rank_write(int stat, int place, const RankRecord *record);
    void last_submit_set(const RTCDate *date, const RTCTime *time);
    bool submit_allowed(const RTCDate *date, const RTCTime *time);
    void current_date_set(const RTCDate *date);
    int last_week_index();
    int last_week_stats_fill(s32 *stats);
    int week_stats_fill(int week, s32 *out);
    int stat_label_index(int stat);
    int stat_item_id(int stat);
    int week_minutes(const RTCDate *date, const RTCTime *time);
    bool is_ranking_open(const RTCDate *date, const RTCTime *time);
    int week_index(const RTCDate *date);
    int days_since_epoch(const RTCDate *date);
    int day_diff(const RTCDate *from, const RTCDate *to);

    RTCDate rank_date;        /* week base of the rank grids (rank_week_reset) */
    RTCDate last_submit_date; /* last_submit_set; submit_allowed reads it */
    RTCTime last_submit_time; /* last_submit_set; hour/minute read by submit_allowed */
    RTCDate current_date;     /* current_date_set; last_week_index */
    RankRecord weekly_grid[RANK_GRID_STATS][RANK_GRID_PLACES];  /* weekly_rank */
    RankRecord regular_grid[RANK_GRID_STATS][RANK_GRID_PLACES]; /* regular_rank */
    StatEntry stats[RECORDS_STAT_COUNT];                        /* stat_entry */
    s32 stat_bank[RECORDS_STAT_COUNT]; /* XOR-masked by cipher_key (stat_bank_set/_get) */
    s32 mine_trip_value;  /* mine_trip_value_set/_add; the best is RECORDS_STAT_MARATHON_MINER */
    s32 day_catch_length; /* day_catch_length_set/_add; the best is RECORDS_STAT_DAILY_FISH_CATCH */
    s32 day_fullness;     /* day_fullness_set/_add; the best is RECORDS_STAT_WELL_FED_RANCHER */
    u32 cipher_key;       /* rand_u32() ^ RECORDS_CIPHER_SALT; 0 = bank stored plain */
};

IOH_CHECK_SIZE(StatEntry, 0x8);
IOH_CHECK_SIZE(RankRecord, 0x14);
IOH_CHECK_OFFSET(RankRecord, place, 0x4);
IOH_CHECK_OFFSET(RankRecord, title_prefix, 0x6);
IOH_CHECK_OFFSET(RankRecord, name, 0x7);

IOH_CHECK_OFFSET(RecordsObject, rank_date, 0x004);
IOH_CHECK_OFFSET(RecordsObject, last_submit_date, 0x014);
IOH_CHECK_OFFSET(RecordsObject, last_submit_time, 0x024);
IOH_CHECK_OFFSET(RecordsObject, current_date, 0x030);
IOH_CHECK_OFFSET(RecordsObject, weekly_grid, 0x040);
IOH_CHECK_OFFSET(RecordsObject, regular_grid, 0x428);
IOH_CHECK_OFFSET(RecordsObject, stats, 0x810);
IOH_CHECK_OFFSET(RecordsObject, stat_bank, 0x9C8);
IOH_CHECK_OFFSET(RecordsObject, mine_trip_value, 0xAA4);
IOH_CHECK_OFFSET(RecordsObject, day_catch_length, 0xAA8);
IOH_CHECK_OFFSET(RecordsObject, day_fullness, 0xAAC);
IOH_CHECK_OFFSET(RecordsObject, cipher_key, 0xAB0);
IOH_CHECK_SIZE(RecordsObject, 0xAB4);

#endif
