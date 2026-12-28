// host-test: src/game/calendar/game_clock.cpp src/lib/nitro/fx/fx_cp.c
/* calendar_dates.cpp: the date arithmetic of the calendar (docs/systems/calendar-weather.md): the day index, the
 * weekday and its Spring 1 wrap (docs/bugs.md), the clamped add; and the SDK's divider as the shared host layer
 * gives it (FX_Div through the hardware divider's registers). Built against the real SDK headers. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <nitro/fx/fx_cp.h>

#include "game/calendar/game_clock.hpp"

namespace {

GameDate date_of(u32 year, int season, int day)
{
    GameDate d = {};
    d.year = year;
    d.season = (s8)season;
    d.day = (s8)day;
    return d;
}

void test_day_index()
{
    // year * 120 + season * 30 + day, and back.
    GameDate d = date_of(2, SEASON_SUMMER, 5);
    CHECK(game_date_to_day_index(&d) == 2 * 120 + 30 + 5);
    for (int index = 0; index < 120 * 30; index += 7) {
        GameDate back;
        game_day_index_to_date(&back, index);
        CHECK(game_date_to_day_index(&back) == (u32)index);
        CHECK(back.weekday == 0);
    }
    // The clamp: below 0 is 0, past 0xFFFFFFFF is 0xFFFFFFFF.
    CHECK(game_day_index_add_clamped(3, -10) == 0);
    CHECK(game_day_index_add_clamped(0xFFFFFFF0u, 100) == 0xFFFFFFFFu);
    CHECK(game_day_index_add_clamped(100, -1) == 99);
    GameDate a = date_of(0, SEASON_SPRING, 0), b = date_of(1, SEASON_WINTER, 29);
    CHECK(game_date_day_difference(&a, &b) == 239);
    CHECK(game_date_day_difference(&b, &a) == -239);
}

void test_weekday()
{
    // Each day moves the weekday on by one, through every season and year, but on Spring 1 of Years 7, 14, 21 ... (the
    // code counts years from 0 and takes year + 1): there `v - 1` wraps in a u32 and 0xFFFFFFFF % 7 gives 3 where the
    // day before was 5 (docs/bugs.md, game_date_weekday).
    int wraps = 0;
    for (u32 index = 1; index < 30 * 120; index++) {
        GameDate prev, cur;
        game_day_index_to_date(&prev, (int)index - 1);
        game_day_index_to_date(&cur, (int)index);
        int want = (game_date_weekday(&prev) + 1) % 7;
        int got = game_date_weekday(&cur);
        bool after_wrap = prev.season == SEASON_SPRING && prev.day == 0 && (prev.year + 1) % 7 == 0;
        if (after_wrap) {
            CHECK(got == 0); // back in step the next day
        } else if (cur.season == SEASON_SPRING && cur.day == 0 && (cur.year + 1) % 7 == 0) {
            CHECK(got == 3);
            CHECK(want == 6);
            wraps++;
        } else {
            CHECK(got == want);
        }
    }
    CHECK(wraps == 4); // Years 7, 14, 21, 28
    // The month grid starts on the first day's weekday: shifted three cells on those Springs.
    GameDate spring7 = date_of(6, SEASON_SPRING, 10);
    const signed char *grid = game_date_fill_month_table(&spring7);
    CHECK(grid[2] == -1 && grid[3] == 0 && grid[3 + 29] == 29 && grid[3 + 30] == -1);
}

void test_divider()
{
    // FX_Div goes through the divider's registers (64 / 32-bit mode): the host layer computes them.
    CHECK(FX_Div(FX32_ONE * 3, FX32_ONE * 2) == FX32_ONE * 3 / 2);
    CHECK(FX_Div(-FX32_ONE * 9, FX32_ONE * 4) == -FX32_ONE * 9 / 4);
    // Division by zero on the hardware: the 32.32 quotient is -1 for a positive numerator and the DIV0 flag is set;
    // FX_Div rounds that to 0.
    CHECK(FX_Div(FX32_ONE, 0) == 0);
    CHECK((host_sdk::at<u16>(0x04000280) & 0x4000) != 0);
}

} // namespace

int main()
{
    test_day_index();
    test_weekday();
    test_divider();
    return host_check_report("calendar_dates");
}
