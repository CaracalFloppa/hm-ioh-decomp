// host-test: src/game/game_state/records_object.cpp src/lib/nitro/rtc/convert.c
/* records.cpp: the records object, RecordsObject (docs/systems/assets-book.md, the Wi-Fi ranking in
 * docs/systems/wifi.md): the masked stat bank, the stat setters and folds, the shipping and quality stats, the ranking
 * weeks and the submission clock. */
#include <cstring>
#include <nitro/rtc.h>

#include "common/item_ids.hpp"

#include "game/calendar/birthday.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/records_object.hpp"

#include "game_heap.hpp"

#include "host_check.hpp"

#include "host_sdk.hpp"

#include "system/math/random.hpp"

template <class T> T *Singleton<T>::s_instance;

namespace {
u32 g_rand = 0x12345678;
int g_rand_calls;
GameDate g_today;
} // namespace

/* The game's random sequence, as the test steps it: each call a new value. */
u32 rand_u32()
{
    g_rand_calls++;
    g_rand = g_rand * 1103515245u + 12345u;
    return g_rand;
}

void game_date_get(GameDate *out) { *out = g_today; }

/* Inhabitant 7's birthday is Summer 13 (days count from 0); every other inhabitant has a day that never comes. */
int birthday_season_get(int id) { return id == 7 ? SEASON_SUMMER : SEASON_WINTER; }
int birthday_day_get(int id) { return id == 7 ? 12 : 30; }

namespace {

RTCDate date(u32 year, u32 month, u32 day)
{
    RTCDate d;
    std::memset(&d, 0, sizeof(d));
    d.year = year;
    d.month = month;
    d.day = day;
    return d;
}

RTCTime clock(u32 hour, u32 minute)
{
    RTCTime t;
    std::memset(&t, 0, sizeof(t));
    t.hour = hour;
    t.minute = minute;
    return t;
}

void test_stat_bank()
{
    RecordsObject r;
    CHECK(RecordsObject::instance() == &r);
    // A new object is all zero: the key 0 stores the bank plain.
    CHECK(r.cipher_key == 0 && r.stat_bank_cipher(5) == 0 && r.stat_bank_get(RECORDS_STAT_BANKROLL) == 0);

    // Every write takes a new key from the game's random sequence and masks the whole bank again.
    int calls = g_rand_calls;
    r.bankroll_set(1234567);
    CHECK(g_rand_calls == calls + 1 && r.cipher_key != 0);
    CHECK(r.stat_bank_get(RECORDS_STAT_BANKROLL) == 1234567);
    CHECK(r.stat_bank[RECORDS_STAT_BANKROLL] != 1234567); // stored masked
    u32 key = r.cipher_key;
    r.popularity_set(42);
    CHECK(r.cipher_key != key);
    CHECK(r.stat_bank_get(RECORDS_STAT_BANKROLL) == 1234567 && r.stat_bank_get(RECORDS_STAT_POPULARITY) == 42);
    // Every other stat still reads 0 under the new key.
    for (int i = 0; i < RECORDS_STAT_COUNT; i++)
        if (i != RECORDS_STAT_BANKROLL && i != RECORDS_STAT_POPULARITY)
            CHECK(r.stat_bank_get(i) == 0);

    // The mask: two keys of the table, a window that starts at (key >> 16) & 7 and moves one key per stat, wrapping
    // within the first eight. Stat i and stat i + 8 share a mask.
    r.cipher_key = 0x00030000;
    CHECK((u32)r.stat_bank_cipher(0) == 0x342E1D5Fu);  // keys 3 and 4
    CHECK((u32)r.stat_bank_cipher(4) == 0xC8134F6Au);  // keys 7 and 0: the ninth key is never read
    CHECK(r.stat_bank_cipher(1) == r.stat_bank_cipher(9));
}

void test_clamped_adds()
{
    RecordsObject r;
    // Adds are clamped to 0..1,000,000,000.
    r.shipment_value_add(999999990);
    r.shipment_value_add(100);
    CHECK(r.stat_bank_get(RECORDS_STAT_SHIPMENT_VALUE) == 1000000000);
    r.festival_points_add(5);
    r.festival_points_add(-10);
    CHECK(r.stat_bank_get(RECORDS_STAT_FESTIVAL_POINTS) == 0);
    // A set is not clamped.
    r.bankroll_set(-5);
    CHECK(r.stat_bank_get(RECORDS_STAT_BANKROLL) == -5);
    // The seasons' income: stats 8..11; a season outside 0..3 writes nothing.
    r.season_income_set(SEASON_FALL, 777);
    CHECK(r.stat_bank_get(RECORDS_STAT_FALL_INCOME) == 777);
    int calls = g_rand_calls;
    r.season_income_set(4, 1);
    r.season_income_set(-1, 1);
    CHECK(g_rand_calls == calls && r.stat_bank_get(RECORDS_STAT_KING_OF_TRAGEDY) == 0);
}

void test_shipping_stats()
{
    RecordsObject r;
    // The first ten crops have a shipping stat; the products, fish, dishes and mine finds their weekly stat.
    CHECK(r.shipping_stat_index(ITEM_CABBAGE) == RECORDS_STAT_SHIPPING_FIRST);
    CHECK(r.shipping_stat_index(ITEM_RICE) == RECORDS_STAT_SHIPPING_FIRST + 5);
    CHECK(r.shipping_stat_index(ITEM_MILK) == RECORDS_STAT_WEEKLY_MILK_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_WOOL) == RECORDS_STAT_WEEKLY_WOOL_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_EGG) == RECORDS_STAT_WEEKLY_EGG_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_FISH_S) == RECORDS_STAT_WEEKLY_FISH_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_FISH_L) == RECORDS_STAT_WEEKLY_FISH_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_SALAD) == RECORDS_STAT_WEEKLY_DISH_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_FAILED_DISH) == RECORDS_STAT_NONE);
    CHECK(r.shipping_stat_index(ITEM_JUNK_ORE) == RECORDS_STAT_WEEKLY_MINING_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_THE_SPRING_SUN - 1) == RECORDS_STAT_WEEKLY_MINING_SHIPMENT);
    CHECK(r.shipping_stat_index(ITEM_THE_SPRING_SUN) == RECORDS_STAT_NONE);
    // The Turnip is ranked only by its quality.
    CHECK(r.shipping_stat_index(ITEM_TURNIP) == RECORDS_STAT_NONE);
    CHECK(r.shipping_quality_stat_index(ITEM_TURNIP) == RECORDS_STAT_QUALITY_FIRST);
    CHECK(r.shipping_quality_stat_index(ITEM_CABBAGE) == RECORDS_STAT_NONE);
    // The rice, wheat, soybean, buckwheat and edamame have both.
    CHECK(r.shipping_quality_stat_index(ITEM_RICE) == RECORDS_STAT_QUALITY_FIRST + 5);

    r.shipping_stat_add(ITEM_CABBAGE, 3);
    r.shipping_stat_add(ITEM_CABBAGE, 4);
    CHECK(r.stat_bank_get(RECORDS_STAT_SHIPPING_FIRST) == 7);
    int calls = g_rand_calls;
    r.shipping_stat_add(ITEM_FAILED_DISH, 4); // no stat: nothing written, the random sequence untouched
    CHECK(g_rand_calls == calls);

    // The best quality only goes up.
    r.shipping_quality_stat_raise(ITEM_TURNIP, 50);
    r.shipping_quality_stat_raise(ITEM_TURNIP, 30);
    CHECK(r.stat_bank_get(RECORDS_STAT_QUALITY_FIRST) == 50);
    r.shipping_quality_stat_raise(ITEM_TURNIP, 80);
    CHECK(r.stat_bank_get(RECORDS_STAT_QUALITY_FIRST) == 80);

    // The ranking's labels and items: the shipping stats share one label row, the quality stats another.
    CHECK(r.stat_label_index(RECORDS_STAT_BANKROLL) == RECORDS_STAT_BANKROLL);
    CHECK(r.stat_label_index(RECORDS_STAT_SHIPPING_FIRST + 3) == r.stat_label_index(RECORDS_STAT_SHIPPING_FIRST));
    CHECK(r.stat_label_index(RECORDS_STAT_QUALITY_LAST) == r.stat_label_index(RECORDS_STAT_QUALITY_FIRST));
    CHECK(r.stat_label_index(RECORDS_STAT_QUALITY_LAST + 1) == r.stat_label_index(RECORDS_STAT_QUALITY_FIRST) + 1);
    CHECK(r.stat_item_id(RECORDS_STAT_SHIPPING_FIRST) == ITEM_CABBAGE);
    CHECK(r.stat_item_id(RECORDS_STAT_QUALITY_FIRST) == ITEM_TURNIP);
    CHECK(r.stat_item_id(RECORDS_STAT_BANKROLL) == -1);
}

void test_folds()
{
    RecordsObject r;
    // The day's totals keep the best day.
    r.day_catch_length_set(22);
    r.day_catch_length_add(22);
    r.day_catch_length_keep_best();
    CHECK(r.stat_bank_get(RECORDS_STAT_DAILY_FISH_CATCH) == 44);
    r.day_catch_length_set(30);
    r.day_catch_length_keep_best();
    CHECK(r.stat_bank_get(RECORDS_STAT_DAILY_FISH_CATCH) == 44);
    r.mine_trip_value_set(10);
    r.mine_trip_value_add(12);
    r.mine_trip_value_keep_best();
    CHECK(r.stat_bank_get(RECORDS_STAT_MARATHON_MINER) == 22);
    r.day_fullness_set(5);
    r.day_fullness_add(7);
    r.day_fullness_keep_best();
    CHECK(r.stat_bank_get(RECORDS_STAT_WELL_FED_RANCHER) == 12);
    // The compare is unsigned: a negative total would count as the best day.
    r.day_fullness_set(-1);
    r.day_fullness_keep_best();
    CHECK(r.stat_bank_get(RECORDS_STAT_WELL_FED_RANCHER) == -1);

    // The birthday stat counts a gift only on that inhabitant's birthday.
    g_today.season = SEASON_SUMMER;
    g_today.day = 12;
    r.birthday_gift_add(7, 3);
    r.birthday_gift_add(8, 3);
    g_today.day = 13;
    r.birthday_gift_add(7, 3);
    CHECK(r.stat_bank_get(RECORDS_STAT_BIRTHDAY_GIFTER) == 3);

    // An entry's amount is at most 99999; a new entry has none.
    CHECK(r.stat_entry_init(RECORDS_STAT_FLIRT)->place == STAT_PLACE_NONE);
    r.stat_entry_place_set(RECORDS_STAT_FLIRT, 123456);
    CHECK(r.stat_entry(RECORDS_STAT_FLIRT)->place == STAT_PLACE_MAX);
}

void test_weeks()
{
    RecordsObject r;
    // The weeks count from Sunday 2006-09-10 (RTCDate's year from 2000).
    RTCDate epoch = date(6, 9, 10);
    CHECK(r.week_index(&epoch) == 0 && r.days_since_epoch(&epoch) == 0);
    RTCDate before = date(6, 9, 9);
    CHECK(r.week_index(&before) == -1);
    RTCDate sat = date(6, 9, 16), sun = date(6, 9, 17);
    CHECK(r.week_index(&sat) == 0 && r.week_index(&sun) == 1);
    RTCDate later = date(9, 1, 1); // 2009-01-01: 844 days on, week 120
    CHECK(r.days_since_epoch(&later) == 844 && r.week_index(&later) == 120);

    // Week n ranks row n % 10; the odd ten-week blocks move the shipping and quality stats by five.
    s32 row[5];
    CHECK(r.week_stats_fill(-1, row) == -1);
    CHECK(r.week_stats_fill(0, row) == 0 && row[0] == RECORDS_STAT_SPRING_INCOME &&
          row[1] == RECORDS_STAT_SHIPPING_FIRST && row[4] == RECORDS_STAT_POPULARITY);
    CHECK(r.week_stats_fill(10, row) == 0 && row[0] == RECORDS_STAT_SPRING_INCOME &&
          row[1] == RECORDS_STAT_SHIPPING_FIRST + 5 && row[4] == RECORDS_STAT_POPULARITY);
    CHECK(r.week_stats_fill(21, row) == 0 && row[4] == RECORDS_STAT_QUALITY_FIRST);

    // A new ranking week clears its ranked stats that reset (the weekly shipments), keeps the others, and zeroes
    // every ranked entry's amount.
    r.shipping_stat_add(ITEM_CABBAGE, 9);
    r.bankroll_set(55);
    r.stat_entry_place_set(RECORDS_STAT_BANKROLL, 7);
    r.rank_week_reset(&epoch);
    CHECK(r.rank_week_index() == 0);
    CHECK(r.stat_bank_get(RECORDS_STAT_SHIPPING_FIRST) == 0 && r.stat_bank_get(RECORDS_STAT_BANKROLL) == 55);
    CHECK(r.stat_entry(RECORDS_STAT_BANKROLL)->place == 0);

    // The week before today's is the one submitted.
    r.current_date_set(&sun);
    CHECK(r.last_week_index() == 0);
    CHECK(r.last_week_stats_fill(row) == 0 && row[0] == RECORDS_STAT_SPRING_INCOME);
    r.current_date_set(&epoch);
    CHECK(r.last_week_stats_fill(row) == -1);

    // The ranking is closed on Sunday before 7:00 and on Saturday from 23:00.
    RTCTime six = clock(6, 59), seven = clock(7, 0), late = clock(23, 0), eleven = clock(22, 59);
    CHECK(!r.is_ranking_open(&sun, &six) && r.is_ranking_open(&sun, &seven));
    CHECK(!r.is_ranking_open(&sat, &late) && r.is_ranking_open(&sat, &eleven));
    CHECK(!r.is_ranking_open(&before, &seven));
    // Minutes into the week, plus a week; 0 before the first.
    CHECK(r.week_minutes(&sat, &eleven) == 7 * 24 * 60 + (6 * 24 + 22) * 60 + 59);
    CHECK(r.week_minutes(&before, &seven) == 0);
}

void test_submit_clock()
{
    RecordsObject r;
    RTCDate day = date(9, 1, 1), next = date(9, 1, 2), after = date(9, 1, 3), earlier = date(8, 12, 31);
    RTCTime noon = clock(12, 0);
    r.last_submit_set(&day, &noon);
    // More than twelve hours after the last submission.
    RTCTime t = clock(23, 59);
    CHECK(!r.submit_allowed(&day, &t));
    t = clock(0, 0);
    CHECK(!r.submit_allowed(&next, &t)); // exactly twelve hours: not yet
    t = clock(0, 1);
    CHECK(r.submit_allowed(&next, &t));
    t = clock(0, 0);
    CHECK(r.submit_allowed(&after, &t)); // two days on, at any time
    // A date before the last submission never allows one ...
    CHECK(!r.submit_allowed(&earlier, &noon));
    // ... but a time set back within the same day does: the negative difference passes the unsigned compare.
    t = clock(11, 0);
    CHECK(r.submit_allowed(&day, &t));
}

void test_save_block()
{
    RecordsObject a;
    a.bankroll_set(99);
    RTCDate d = date(9, 2, 3);
    a.rank_week_reset(&d);
    RecordsObject b;
    b.save_block_load(a.save_block());
    // Everything after the Singleton base travels, the key with the masked bank.
    CHECK(b.cipher_key == a.cipher_key && b.stat_bank_get(RECORDS_STAT_BANKROLL) == 99);
    CHECK(b.rank_week_index() == a.rank_week_index());
}

} // namespace

int main()
{
    test_stat_bank();
    test_clamped_adds();
    test_shipping_stats();
    test_folds();
    test_weeks();
    test_submit_clock();
    test_save_block();
    return host_check_report("records");
}
