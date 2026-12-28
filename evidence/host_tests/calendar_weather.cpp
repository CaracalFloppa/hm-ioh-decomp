// host-test: src/game/calendar/weather.cpp src/game/calendar/game_clock.cpp src/game/game_state/game_state.cpp
// host-test: src/system/math/random.cpp src/game/calendar/CalendarDay.cpp src/lib/nitro/fx/fx_cp.c
// host-test: src/game/animals/animal_record.cpp src/game/calendar/festival_calendar.cpp
// host-test: src/game/game_state/game_stat_bank_get.cpp src/game/game_state/game_stat_limits.cpp
// host-test: src/game/calendar/birthday.cpp src/game/script/min_u32.cpp src/game/npcs/InhabitantManager.cpp
/* calendar_weather.cpp: the weather roll and the forecast (docs/systems/calendar-weather.md, The weather and
 * Edges): the festival dates' fair-weather roll in every year, the new game's first day, the Fireworks and the
 * Snow Festival, the season tables (no snow outside winter, no typhoon outside summer), the listed dates that turn
 * a typhoon sunny and a blizzard snow, what a weather gives a crop, the night's shift of the forecast; the clock past
 * midnight, its frames and the day phases; the date arithmetic; the 22 festival dates, every festival's gates and
 * the festival-today helpers; the birthdays; and the calendar screen's icon file names and day icons (with stand-ins
 * for the screen's sprites). The state lives in a zeroed block. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstdio>
#include <cstring>

#include "common/singleton.h"

#include "common/animal_types.hpp"
#include "common/game_stat_ids.hpp"
#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/Calendar.hpp"
#include "game/calendar/CalendarDay.hpp"
#include "game/calendar/birthday.hpp"
#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"

#include "system/math/random.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

template <class T> T *Singleton<T>::s_instance;

/* CalendarDay.cpp's file names (declared in that file only). */
char *calendar_icon_file(int id);
char *calendar_chara_file(int id, int index);

namespace {

alignas(8) unsigned char g_state_bytes[sizeof(GameState)];
alignas(8) unsigned char g_inhabitants_bytes[sizeof(InhabitantManager)];

GameState *state_reset()
{
    std::memset(g_state_bytes, 0, sizeof(g_state_bytes));
    GameState *gs = reinterpret_cast<GameState *>(g_state_bytes);
    Singleton<GameState>::s_instance = gs;
    Singleton<InhabitantManager>::s_instance = reinterpret_cast<InhabitantManager *>(g_inhabitants_bytes);
    return gs;
}

GameDate date_of(u32 year, int season, int day)
{
    GameDate d = {};
    d.year = year;
    d.season = (s8)season;
    d.day = (s8)day;
    return d;
}

/* How often each weather comes out of `rolls` rolls on `d`. */
void histogram(GameDate d, int rolls, int *out)
{
    for (int w = 0; w < WEATHER_COUNT; w++)
        out[w] = 0;
    for (int i = 0; i < rolls; i++) {
        int w = weather_roll(&d);
        CHECK(w >= 0 && w < WEATHER_COUNT);
        if (w >= 0 && w < WEATHER_COUNT)
            out[w]++;
    }
}

void test_special_dates()
{
    state_reset();
    rand_seed_set(1);
    int h[WEATHER_COUNT];
    // A festival date rolls sunny, clear or cloudy (rand_up_to(2) is 0..2), in any year: the Harvest Goddess
    // Festival, Spring 8, in Years 1 and 4.
    for (u32 year = 0; year < 4; year += 3) {
        histogram(date_of(year, SEASON_SPRING, FESTIVAL_HARVEST_GODDESS_DAY), 600, h);
        CHECK(h[WEATHER_SUNNY] > 100 && h[WEATHER_CLEAR] > 100 && h[WEATHER_CLOUDY] > 100);
        CHECK(h[WEATHER_SUNNY] + h[WEATHER_CLEAR] + h[WEATHER_CLOUDY] == 600);
    }
    // Spring 2 of the first year, the new game's first day, is clear; the same day a year on is not fixed.
    histogram(date_of(0, SEASON_SPRING, 1), 200, h);
    CHECK(h[WEATHER_CLEAR] == 200);
    histogram(date_of(1, SEASON_SPRING, 1), 200, h);
    CHECK(h[WEATHER_CLEAR] < 200);
    // The Fireworks, Summer 26: always sunny. The Snow Festival, Winter 4: sunny or snow (rand_up_to(1) is 0..1).
    histogram(date_of(2, SEASON_SUMMER, FESTIVAL_FIREWORKS_DAY), 200, h);
    CHECK(h[WEATHER_SUNNY] == 200);
    histogram(date_of(2, SEASON_WINTER, FESTIVAL_SNOW_DAY), 400, h);
    CHECK(h[WEATHER_SUNNY] > 100 && h[WEATHER_SNOW] > 100 && h[WEATHER_SUNNY] + h[WEATHER_SNOW] == 400);
}

void test_season_tables()
{
    state_reset();
    rand_seed_set(7);
    int h[WEATHER_COUNT];
    // A plain spring day (Spring 3) follows the spring row, 16 / 36 / 20 / 12 / 16 percent, and never snows.
    histogram(date_of(0, SEASON_SPRING, 2), 5000, h);
    const int spring[WEATHER_COUNT] = {16, 36, 20, 12, 16, 0, 0, 0};
    for (int w = 0; w < WEATHER_COUNT; w++)
        CHECK(h[w] >= spring[w] * 50 - 150 && h[w] <= spring[w] * 50 + 150);
    // Summer 6 is a listed date: a typhoon roll becomes sunny. Summer 9 is not: typhoons come (5 percent).
    histogram(date_of(0, SEASON_SUMMER, 5), 3000, h);
    CHECK(h[WEATHER_TYPHOON] == 0 && h[WEATHER_SNOW] == 0);
    histogram(date_of(0, SEASON_SUMMER, 8), 3000, h);
    CHECK(h[WEATHER_TYPHOON] > 60 && h[WEATHER_SNOW] == 0 && h[WEATHER_BLIZZARD] == 0);
    // Winter 3 is a listed date: a blizzard roll becomes snow. Winter 6 is not: blizzards come (10 percent); no rain.
    histogram(date_of(0, SEASON_WINTER, 2), 3000, h);
    CHECK(h[WEATHER_BLIZZARD] == 0 && h[WEATHER_SNOW] > 1200);
    histogram(date_of(0, SEASON_WINTER, 5), 3000, h);
    CHECK(h[WEATHER_BLIZZARD] > 150 && h[WEATHER_RAIN] == 0 && h[WEATHER_TYPHOON] == 0);
    // Fall: no snow, typhoon or blizzard.
    histogram(date_of(0, SEASON_FALL, 2), 3000, h);
    CHECK(h[WEATHER_SNOW] == 0 && h[WEATHER_TYPHOON] == 0 && h[WEATHER_BLIZZARD] == 0);
}

void test_points_and_forecast()
{
    GameState *gs = state_reset();
    // Sun: 3 sunny, 1 clear; water: 1 drizzle, 2 rain or snow, 3 typhoon or blizzard.
    const int sun[WEATHER_COUNT] = {3, 1, 0, 0, 0, 0, 0, 0};
    const int water[WEATHER_COUNT] = {0, 0, 0, 2, 1, 2, 3, 3};
    for (int w = 0; w < WEATHER_COUNT; w++) {
        gs->weather_day_set(0, w);
        CHECK(weather_get(0) == w);
        CHECK(weather_sun_points() == sun[w]);
        CHECK(weather_water_points() == water[w]);
    }
    // The night's shift: yesterday takes today's weather, each day the next one's, and day 6 gets a new roll, for the
    // date six days on. From Summer 14 that is Summer 20, a plain summer day: any weather may come but snow and a blizzard.
    for (int day = -1; day < WEATHER_FORECAST_DAYS; day++)
        gs->weather_day_set(day, (day + 1) % WEATHER_COUNT);
    GameDate today = date_of(0, SEASON_SUMMER, 13);
    game_date_set(&today);
    rand_seed_set(3);
    weather_forecast_shift_day();
    for (int day = -1; day < WEATHER_FORECAST_DAYS - 1; day++)
        CHECK(gs->weather_day_get(day) == (day + 2) % WEATHER_COUNT);
    int rolled = gs->weather_day_get(WEATHER_FORECAST_DAYS - 1);
    CHECK(rolled >= 0 && rolled < WEATHER_COUNT && rolled != WEATHER_SNOW && rolled != WEATHER_BLIZZARD);
}

void test_clock()
{
    GameState *gs = state_reset();
    // 23:30 plus 90 minutes is 1:00 the next day; Winter 30 of Year 1 rolls over to Spring 1 of Year 2.
    GameDate last = date_of(0, SEASON_WINTER, 29);
    game_date_set(&last);
    gs->clock.hour = 23;
    gs->clock.minute = 30;
    game_clock_advance_minutes(90);
    CHECK(gs->clock.hour == 1 && gs->clock.minute == 0);
    GameDate now;
    game_date_get(&now);
    CHECK(now.year == 1 && now.season == SEASON_SPRING && now.day == 0);
    // Two whole days and a minute on from 0:00.
    gs->clock.hour = 0;
    gs->clock.minute = 0;
    game_clock_advance_minutes(2 * 24 * 60 + 1);
    game_date_get(&now);
    CHECK(now.year == 1 && now.day == 2 && gs->clock.hour == 0 && gs->clock.minute == 1);
    // Back past midnight stops at 0:00 of the same day: the date never moves back.
    gs->clock.hour = 0;
    gs->clock.minute = 30;
    game_clock_advance_minutes(-90);
    game_date_get(&now);
    CHECK(now.day == 2 && gs->clock.hour == 0 && gs->clock.minute == 0);
}

void test_icon_names()
{
    // The festival icons: the festivals' own 0, the crop contests' 2, the animal contests' 3, the cooking's 4.
    CHECK(std::strcmp(calendar_icon_file(FESTIVAL_NEW_YEARS_EVE), "calendar_icon00.NCBR") == 0);
    CHECK(std::strcmp(calendar_icon_file(FESTIVAL_SUMMER_CROP), "calendar_icon02.NCBR") == 0);
    CHECK(std::strcmp(calendar_icon_file(FESTIVAL_DOG), "calendar_icon03.NCBR") == 0);
    CHECK(std::strcmp(calendar_icon_file(FESTIVAL_COOKING), "calendar_icon04.NCBR") == 0);
    // A character's icon: id - 1 in two hex digits, upper case.
    CHECK(std::strcmp(calendar_chara_file(1, CELL_FILE_TILES), "calendar_chara00.NCBR") == 0);
    CHECK(std::strcmp(calendar_chara_file(0x1B, CELL_FILE_PALETTE), "calendar_chara1A.NCLR") == 0);
    CHECK(calendar_chara_file(1, 7) == nullptr);
}

void test_festival_dates()
{
    state_reset();
    // 22 dates a year, each its own slot 0..21, the same in every year; every other day has none.
    int seen[22] = {};
    int found = 0;
    for (u32 year = 0; year < 3; year += 2) {
        for (int season = 0; season < 4; season++) {
            for (int day = 0; day < 30; day++) {
                GameDate d = date_of(year, season, day);
                int slot = festival_of_date(&d);
                CHECK(slot >= FESTIVAL_NONE && slot < 22);
                if (slot >= 0 && slot < 22) {
                    found++;
                    seen[slot]++;
                }
            }
        }
    }
    CHECK(found == 44);
    for (int slot = 0; slot < 22; slot++)
        CHECK(seen[slot] == 2);
    GameDate snow = date_of(0, SEASON_WINTER, FESTIVAL_SNOW_DAY), plain = date_of(0, SEASON_WINTER, 4);
    CHECK(festival_of_date(&snow) == FESTIVAL_SNOW && festival_of_date(&plain) == FESTIVAL_NONE);
    // The gates: Starry Night and the two Thanksgivings have none; the Rice Cake Festival needs the second year
    // and Kalen met, so a new state's first day has no festival.
    GameDate starry = date_of(0, SEASON_WINTER, FESTIVAL_STARRY_NIGHT_DAY);
    GameDate thanks = date_of(0, SEASON_SPRING, FESTIVAL_SPRING_THANKSGIVING_DAY);
    GameDate rice = date_of(0, SEASON_SPRING, 0);
    CHECK(festival_resolve(&starry) == FESTIVAL_STARRY_NIGHT);
    CHECK(festival_resolve(&thanks) == FESTIVAL_SPRING_THANKSGIVING);
    CHECK(festival_resolve(&rice) == FESTIVAL_NONE);
}

void test_birthdays()
{
    GameState *gs = state_reset();
    // A date's inhabitant: Mark on Winter 27, Charlie on Summer 30 (the season's last day); Spring 2 has nobody.
    GameDate mark = date_of(0, SEASON_WINTER, 26), charlie = date_of(3, SEASON_SUMMER, 29);
    GameDate nobody = date_of(0, SEASON_SPRING, 1);
    CHECK(birthday_inhabitant_get(&mark) == NPC_MARK);
    CHECK(birthday_inhabitant_get(&charlie) == NPC_CHARLIE);
    CHECK(birthday_inhabitant_get(&nobody) == 0xff);
    // The child's date: the birth year is capped, and the birthday counts only once a child is born.
    birthday_child_date_store(1000, SEASON_FALL, 4);
    GameDate child = date_of(5, SEASON_FALL, 4);
    CHECK(gs->stat_get(STAT_CHILD_BIRTH_YEAR) == (int)CHILD_BIRTH_YEAR_MAX);
    CHECK(!is_child_birthday(&child));
    gs->stat_set(STAT_CHILD_BORN, 1);
    CHECK(is_child_birthday(&child));
}

/* Every inhabitant on the island, every festival's stat set, Kalen met: each festival is held (Year 2). */
GameState *festival_state_full()
{
    GameState *gs = state_reset();
    for (int npc = 0; npc < NPC_NOE; npc++)
        gs->inhabitant_state_set(npc, INHABITANT_PRESENT);
    gs->stat_set(STAT_KALEN_MET, 1);
    gs->stat_set(STAT_GODDESS_FESTIVAL_PLANNED, 1);
    gs->stat_set(STAT_FIREWORKS_ANNOUNCED, 1);
    gs->stat_set(STAT_SNOW_FESTIVAL_ANNOUNCED, 1);
    gs->stat_set(STAT_RICE_SHIPPED_YEAR, 1);
    return gs;
}

/* What festival `id` needs besides its date. */
enum Need { NEED_KALEN, NEED_ROSTER, NEED_STAT, NEED_INHABITANT_1, NEED_INHABITANT_2, NEED_COUNT };

struct FestivalGate {
    int id;
    int season;
    int day;
    bool kalen;    /* STAT_KALEN_MET */
    bool roster;   /* GameState::residents_all_come */
    int stat;      /* a stat that must be 1 (or, for the Rice Festival, nonzero); -1 none */
    int inhabitants[2]; /* inhabitants that must have come; -1 none */
};

const FestivalGate festival_gates[] = {
    {FESTIVAL_RICE_CAKE, SEASON_SPRING, 0, true, false, -1, {-1, -1}},
    {FESTIVAL_HARVEST_GODDESS, SEASON_SPRING, FESTIVAL_HARVEST_GODDESS_DAY, true, true,
     STAT_GODDESS_FESTIVAL_PLANNED, {NPC_NATHAN, NPC_ALISA}},
    {FESTIVAL_SPRING_THANKSGIVING, SEASON_SPRING, FESTIVAL_SPRING_THANKSGIVING_DAY, false, false, -1, {-1, -1}},
    {FESTIVAL_SHEEP, SEASON_SPRING, FESTIVAL_SHEEP_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_COOKING, SEASON_SPRING, FESTIVAL_COOKING_DAY, true, false, -1, {NPC_PIERRE, -1}},
    {FESTIVAL_SPRING_CROP, SEASON_SPRING, FESTIVAL_SPRING_CROP_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_CHICKEN, SEASON_SUMMER, FESTIVAL_CHICKEN_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_MINING, SEASON_SUMMER, FESTIVAL_MINING_DAY, true, false, -1, {NPC_REGIS, NPC_SABRINA}},
    {FESTIVAL_HORSE, SEASON_SUMMER, FESTIVAL_HORSE_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_FIREWORKS, SEASON_SUMMER, FESTIVAL_FIREWORKS_DAY, true, true, STAT_FIREWORKS_ANNOUNCED, {-1, -1}},
    {FESTIVAL_SUMMER_CROP, SEASON_SUMMER, FESTIVAL_SUMMER_CROP_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_HARVEST, SEASON_FALL, FESTIVAL_HARVEST_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_COW, SEASON_FALL, FESTIVAL_COW_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_RICE, SEASON_FALL, FESTIVAL_RICE_DAY, true, false, STAT_RICE_SHIPPED_YEAR, {-1, -1}},
    {FESTIVAL_FALL_CROP, SEASON_FALL, FESTIVAL_FALL_CROP_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_SNOW, SEASON_WINTER, FESTIVAL_SNOW_DAY, true, true, STAT_SNOW_FESTIVAL_ANNOUNCED, {-1, -1}},
    {FESTIVAL_DOG, SEASON_WINTER, FESTIVAL_DOG_DAY, true, false, -1, {-1, -1}},
    {FESTIVAL_WINTER_THANKSGIVING, SEASON_WINTER, FESTIVAL_WINTER_THANKSGIVING_DAY, false, false, -1, {-1, -1}},
    {FESTIVAL_FISHING_CONTEST, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY, true, false, -1, {NPC_DENNY, NPC_LANNA}},
    {FESTIVAL_STARRY_NIGHT, SEASON_WINTER, FESTIVAL_STARRY_NIGHT_DAY, false, false, -1, {-1, -1}},
    {FESTIVAL_NEW_YEARS_EVE, SEASON_WINTER, FESTIVAL_NEW_YEARS_EVE_DAY, true, false, -1, {-1, -1}},
};

int resolve_at(u32 year, int season, int day)
{
    GameDate d = date_of(year, season, day);
    return festival_resolve(&d);
}

void test_festival_gates()
{
    // Each festival but the Pumpkin Festival (test_pumpkin_festival), held with everything set and lost by taking
    // away one of its needs at a time; a need it does not have changes nothing.
    for (const FestivalGate &g : festival_gates) {
        for (int need = -1; need < NEED_COUNT; need++) {
            GameState *gs = festival_state_full();
            bool needed = false;
            switch (need) {
            case NEED_KALEN:
                gs->stat_set(STAT_KALEN_MET, 0);
                needed = g.kalen;
                break;
            case NEED_ROSTER:
                // Gannon is a resident no festival names: only the roster test misses him.
                gs->inhabitant_state_set(NPC_GANNON, INHABITANT_NOT_COME);
                needed = g.roster;
                break;
            case NEED_STAT:
                if (g.stat >= 0)
                    gs->stat_set(g.stat, 0);
                needed = g.stat >= 0;
                break;
            case NEED_INHABITANT_1:
            case NEED_INHABITANT_2: {
                int npc = g.inhabitants[need - NEED_INHABITANT_1];
                if (npc >= 0)
                    gs->inhabitant_state_set(npc, INHABITANT_NOT_COME);
                needed = npc >= 0;
                break;
            }
            default:
                break;
            }
            int got = resolve_at(1, g.season, g.day);
            CHECK(got == (needed ? FESTIVAL_NONE : g.id));
            if (got != (needed ? FESTIVAL_NONE : g.id))
                std::printf("festival %d, need %d: resolved %d\n", g.id, need, got);
        }
    }
    GameState *gs = festival_state_full();
    // The Rice Cake Festival needs the second year: Spring 1 of Year 1 has none, even with Kalen met.
    CHECK(resolve_at(0, SEASON_SPRING, 0) == FESTIVAL_NONE);
    CHECK(resolve_at(1, SEASON_SPRING, 0) == FESTIVAL_RICE_CAKE);
    CHECK(resolve_at(7, SEASON_SPRING, 0) == FESTIVAL_RICE_CAKE);
    // The other festivals are held in the first year too.
    CHECK(resolve_at(0, SEASON_SPRING, FESTIVAL_SHEEP_DAY) == FESTIVAL_SHEEP);
    CHECK(resolve_at(0, SEASON_WINTER, FESTIVAL_NEW_YEARS_EVE_DAY) == FESTIVAL_NEW_YEARS_EVE);
    // Away inhabitants count as come: Nathan, Alisa, Pierre, Regis, Sabrina, Denny and Lanna away keep their
    // festivals. (The Harvest Goddess Festival's own Nathan and Alisa tests repeat the roster's.)
    const int away[] = {NPC_NATHAN, NPC_ALISA, NPC_REGIS, NPC_SABRINA, NPC_DENNY, NPC_LANNA, NPC_PIERRE};
    for (int npc : away)
        gs->inhabitant_state_set(npc, INHABITANT_AWAY);
    CHECK(resolve_at(1, SEASON_SPRING, FESTIVAL_HARVEST_GODDESS_DAY) == FESTIVAL_HARVEST_GODDESS);
    CHECK(resolve_at(1, SEASON_SPRING, FESTIVAL_COOKING_DAY) == FESTIVAL_COOKING);
    CHECK(resolve_at(1, SEASON_SUMMER, FESTIVAL_MINING_DAY) == FESTIVAL_MINING);
    CHECK(resolve_at(1, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY) == FESTIVAL_FISHING_CONTEST);
    // The roster leaves out the children and Karen, Popuri, Dr. Trent and Cliff: without them it still holds.
    gs = festival_state_full();
    const int not_in_roster[] = {NPC_CHILD_A, NPC_CHILD_B, NPC_KAREN, NPC_POPURI, NPC_DR_TRENT, NPC_CLIFF};
    for (int npc : not_in_roster)
        gs->inhabitant_state_set(npc, INHABITANT_NOT_COME);
    CHECK(resolve_at(1, SEASON_SUMMER, FESTIVAL_FIREWORKS_DAY) == FESTIVAL_FIREWORKS);
    // ...and it starts at Vaughn: the player, Mark and Chelsea are not in it.
    gs = festival_state_full();
    const int before_roster[] = {NPC_PLAYER, NPC_MARK, NPC_CHELSEA};
    for (int npc : before_roster)
        gs->inhabitant_state_set(npc, INHABITANT_NOT_COME);
    CHECK(resolve_at(1, SEASON_WINTER, FESTIVAL_SNOW_DAY) == FESTIVAL_SNOW);
    // The Rice Festival takes any rice shipped this year.
    gs = festival_state_full();
    gs->stat_set(STAT_RICE_SHIPPED_YEAR, 40);
    CHECK(resolve_at(1, SEASON_FALL, FESTIVAL_RICE_DAY) == FESTIVAL_RICE);
}

void test_pumpkin_festival()
{
    // Held while Charlie, Eliza or Popuri lives on the island, or once the player is married; Kalen is not needed.
    GameState *gs = state_reset();
    CHECK(resolve_at(1, SEASON_FALL, FESTIVAL_PUMPKIN_DAY) == FESTIVAL_NONE);
    const int pumpkin_people[] = {NPC_CHARLIE, NPC_ELIZA, NPC_POPURI};
    for (int npc : pumpkin_people) {
        gs = state_reset();
        gs->inhabitant_state_set(npc, INHABITANT_PRESENT);
        CHECK(resolve_at(0, SEASON_FALL, FESTIVAL_PUMPKIN_DAY) == FESTIVAL_PUMPKIN);
        // Away from the island is not enough here (the test is INHABITANT_PRESENT, not "has come").
        gs->inhabitant_state_set(npc, INHABITANT_AWAY);
        CHECK(resolve_at(0, SEASON_FALL, FESTIVAL_PUMPKIN_DAY) == FESTIVAL_NONE);
    }
    gs = state_reset();
    gs->stat_set(STAT_MARRIED, 1);
    CHECK(resolve_at(0, SEASON_FALL, FESTIVAL_PUMPKIN_DAY) == FESTIVAL_PUMPKIN);
    // Every other inhabitant on the island, everything else set: still none.
    gs = festival_state_full();
    for (int npc : pumpkin_people)
        gs->inhabitant_state_set(npc, INHABITANT_NOT_COME);
    CHECK(resolve_at(1, SEASON_FALL, FESTIVAL_PUMPKIN_DAY) == FESTIVAL_NONE);
}

void set_today(u32 year, int season, int day)
{
    GameDate d = date_of(year, season, day);
    game_date_set(&d);
}

void test_festival_today()
{
    // The latch, STAT_FESTIVAL_ACTIVE: without it neither helper sees a festival, even on one's day.
    GameState *gs = festival_state_full();
    set_today(1, SEASON_SPRING, FESTIVAL_SHEEP_DAY);
    CHECK(festival_any_active() == 0 && festival_gathering_active() == 0);
    CHECK(is_festival_date() == 1);
    gs->stat_set(STAT_FESTIVAL_ACTIVE, 1);
    CHECK(festival_any_active() == 1 && festival_gathering_active() == 1);
    // The four that are not special: the two Thanksgivings, the Pumpkin Festival and Starry Night.
    struct {
        int season, day;
        int special;
    } days[] = {
        {SEASON_SPRING, FESTIVAL_SPRING_THANKSGIVING_DAY, 0}, {SEASON_FALL, FESTIVAL_PUMPKIN_DAY, 0},
        {SEASON_WINTER, FESTIVAL_WINTER_THANKSGIVING_DAY, 0}, {SEASON_WINTER, FESTIVAL_STARRY_NIGHT_DAY, 0},
        {SEASON_SPRING, 0, 1}, {SEASON_SUMMER, FESTIVAL_FIREWORKS_DAY, 1}, {SEASON_WINTER, FESTIVAL_NEW_YEARS_EVE_DAY, 1},
    };
    for (auto &d : days) {
        set_today(1, d.season, d.day);
        CHECK(festival_any_active() == 1);
        CHECK(festival_gathering_active() == d.special);
    }
    // Spring 1, slot 0 (the Rice Cake Festival): a slot like any other.
    set_today(1, SEASON_SPRING, 0);
    GameDate first = date_of(1, SEASON_SPRING, 0);
    CHECK(festival_of_date(&first) == FESTIVAL_RICE_CAKE && is_festival_date() == 1);
    // A plain day, and a festival day whose festival is not held (Kalen not met): none, though the slot is there.
    set_today(1, SEASON_SPRING, 2);
    CHECK(festival_any_active() == 0 && festival_gathering_active() == 0 && is_festival_date() == 0);
    gs->stat_set(STAT_KALEN_MET, 0);
    set_today(1, SEASON_SPRING, FESTIVAL_SHEEP_DAY);
    CHECK(festival_any_active() == 0 && festival_gathering_active() == 0 && is_festival_date() == 1);
}

void test_clock_tick()
{
    GameState *gs = state_reset();
    set_today(0, SEASON_SPRING, 4);
    gs->time_scale = 1.0f;
    gs->clock.hour = 6;
    gs->clock.minute = 0;
    // A minute every 12 frames at time_scale 1; the frame counter starts again.
    for (int f = 0; f < 11; f++)
        game_clock_tick();
    CHECK(gs->clock.minute == 0 && gs->clock_frames == 11);
    game_clock_tick();
    CHECK(gs->clock.minute == 1 && gs->clock_frames == 0);
    // At time_scale 2, every 24 frames.
    gs->time_scale = 2.0f;
    for (int f = 0; f < 23; f++)
        game_clock_tick();
    CHECK(gs->clock.minute == 1);
    game_clock_tick();
    CHECK(gs->clock.minute == 2 && gs->clock_frames == 0);
    // Paused: no frame counted.
    game_clock_paused = 1;
    for (int f = 0; f < 100; f++)
        game_clock_tick();
    CHECK(gs->clock.minute == 2 && gs->clock_frames == 0);
    game_clock_paused = 0;
    // 23:59 and a minute's frames: midnight, the next day.
    gs->time_scale = 1.0f;
    gs->clock.hour = 23;
    gs->clock.minute = 59;
    for (int f = 0; f < 12; f++)
        game_clock_tick();
    GameDate now;
    game_date_get(&now);
    CHECK(gs->clock.hour == 0 && gs->clock.minute == 0 && now.day == 5);

    // The animals' time out of doors moves with the clock: an animal in use on an outdoor map gets the minutes added,
    // one in a barn and a free record keep theirs; going back past midnight still adds the whole (negative) amount.
    AnimalRecord *animals = gs->animals;
    for (int k = 0; k < 3; k++) {
        animals[k].type = ANIMAL_COW;
        animals[k].map_id = 0;
        animals[k].outdoor_time.hour = 1;
        animals[k].outdoor_time.minute = 0;
    }
    std::strcpy(animals[0].name, "a");
    std::strcpy(animals[1].name, "b");
    animals[1].map_id = MAP_ROOM_FIRST;
    gs->clock.hour = 6;
    gs->clock.minute = 0;
    game_clock_advance_minutes(90);
    CHECK(gs->clock.hour == 7 && gs->clock.minute == 30);
    CHECK(animals[0].outdoor_time.hour == 2 && animals[0].outdoor_time.minute == 30);
    CHECK(animals[1].outdoor_time.hour == 1 && animals[1].outdoor_time.minute == 0);
    CHECK(animals[2].outdoor_time.hour == 1 && animals[2].outdoor_time.minute == 0);
    gs->clock.hour = 0;
    gs->clock.minute = 30;
    game_clock_advance_minutes(-60);
    CHECK(gs->clock.hour == 0 && gs->clock.minute == 0);
    CHECK(animals[0].outdoor_time.hour == 1 && animals[0].outdoor_time.minute == 30);
}

void test_day_phases()
{
    GameState *gs = state_reset();
    // Each season's boundaries: night until morning's start, then daytime, evening, night again.
    const int starts[SEASON_COUNT][DAY_PHASE_COUNT] = {{5, 11, 16, 18}, {4, 10, 17, 20}, {5, 11, 16, 18}, {6, 12, 15, 17}};
    for (int season = 0; season < SEASON_COUNT; season++) {
        set_today(2, season, 10);
        for (int phase = 0; phase < DAY_PHASE_COUNT; phase++) {
            const Clock *c = game_clock_season_time(phase);
            CHECK(c->hour == starts[season][phase] && c->minute == 0);
            // A minute before the phase's start is still the phase before (night before morning).
            gs->clock.hour = starts[season][phase] - 1;
            gs->clock.minute = 59;
            CHECK(game_clock_day_phase() == (phase + DAY_PHASE_COUNT - 1) % DAY_PHASE_COUNT);
            gs->clock.hour = starts[season][phase];
            gs->clock.minute = 0;
            CHECK(game_clock_day_phase() == phase);
        }
        gs->clock.hour = 0;
        gs->clock.minute = 0;
        CHECK(game_clock_day_phase() == DAY_PHASE_NIGHT);
        gs->clock.hour = 23;
        gs->clock.minute = 59;
        CHECK(game_clock_day_phase() == DAY_PHASE_NIGHT);
    }
}

void test_date_arithmetic()
{
    // Out = date + days; the state's date is not touched.
    state_reset();
    set_today(3, SEASON_SUMMER, 10);
    GameDate out, d = date_of(0, SEASON_WINTER, 29);
    game_date_add_days(&out, &d, 1);
    CHECK(out.year == 1 && out.season == SEASON_SPRING && out.day == 0);
    d = date_of(2, SEASON_SPRING, 0);
    game_date_add_days(&out, &d, -1);
    CHECK(out.year == 1 && out.season == SEASON_WINTER && out.day == 29);
    game_date_add_days(&out, &d, 120 * 3 + 45);
    CHECK(out.year == 5 && out.season == SEASON_SUMMER && out.day == 15);
    // Before the first day it stops at Spring 1 of Year 1.
    d = date_of(0, SEASON_SPRING, 2);
    game_date_add_days(&out, &d, -10);
    CHECK(out.year == 0 && out.season == SEASON_SPRING && out.day == 0);
    GameDate now;
    game_date_get(&now);
    CHECK(now.year == 3 && now.season == SEASON_SUMMER && now.day == 10);
    // The days from a to b: negative when b is earlier.
    GameDate a = date_of(0, SEASON_SPRING, 0), b = date_of(1, SEASON_SPRING, 0);
    CHECK(game_date_day_difference(&a, &b) == 120);
    CHECK(game_date_day_difference(&b, &a) == -120);
    b = date_of(0, SEASON_FALL, 5);
    CHECK(game_date_day_difference(&a, &b) == 65);
    // game_date_set keeps the date and recomputes the weekday; game_date_advance_days moves it.
    d = date_of(0, SEASON_SPRING, 0);
    d.weekday = 5;
    game_date_set(&d);
    game_date_get(&now);
    CHECK(now.weekday == game_date_weekday(&d));
    game_date_advance_days(7);
    game_date_get(&now);
    CHECK(now.day == 7 && now.weekday == game_date_weekday(&d));
    CHECK(game_date_season_get() == SEASON_SPRING);
}

void test_birthday_getters()
{
    GameState *gs = state_reset();
    // A visitor (Noe .. the last, 31..100) has none.
    const int visitors[] = {NPC_NOE, 64, 100};
    for (int id : visitors) {
        CHECK(birthday_season_get(id) == -1);
        CHECK(birthday_day_get(id) == -1);
    }
    // The table's: Mark Winter 27, the Goddess Spring 8, Charlie Summer 30 (the code counts the days from 0).
    CHECK(birthday_season_get(NPC_MARK) == SEASON_WINTER && birthday_day_get(NPC_MARK) == 26);
    CHECK(birthday_season_get(NPC_HARVEST_GODDESS) == SEASON_SPRING && birthday_day_get(NPC_HARVEST_GODDESS) == 7);
    CHECK(birthday_season_get(NPC_CHARLIE) == SEASON_SUMMER && birthday_day_get(NPC_CHARLIE) == 29);
    // The player's and both children's come from the stats.
    gs->stat_set(STAT_PLAYER_BIRTHDAY_SEASON, SEASON_FALL);
    gs->stat_set(STAT_PLAYER_BIRTHDAY_DAY, 12);
    gs->stat_set(STAT_CHILD_BIRTHDAY_SEASON, SEASON_SUMMER);
    gs->stat_set(STAT_CHILD_BIRTHDAY_DAY, 3);
    CHECK(birthday_season_get(NPC_PLAYER) == SEASON_FALL && birthday_day_get(NPC_PLAYER) == 12);
    const int children[] = {NPC_CHILD_A, NPC_CHILD_B};
    for (int id : children)
        CHECK(birthday_season_get(id) == SEASON_SUMMER && birthday_day_get(id) == 3);
    // Every table entry agrees with birthday_inhabitant_get for its own date.
    for (int id = NPC_MARK; id < NPC_NOE; id++) {
        if (id == NPC_CHILD_A || id == NPC_CHILD_B)
            continue;
        GameDate d = date_of(0, birthday_season_get(id), birthday_day_get(id));
        CHECK(birthday_inhabitant_get(&d) == id);
    }
    GameDate own = date_of(4, SEASON_FALL, 12), other = date_of(4, SEASON_FALL, 13);
    CHECK(is_player_birthday(&own) && !is_player_birthday(&other));
}

/* CalendarDay's icons, with stand-ins for the screen: each sprite keeps a copy of its cell file's name (the name
 * builders return one static buffer each, rewritten by the next call). */
struct FakeSprite {
    alignas(8) unsigned char bytes[sizeof(CellSprite)];
    char cells[32];
};
FakeSprite g_sprites[16];
int g_sprite_count;
XbbTable *g_table = reinterpret_cast<XbbTable *>(g_sprites);

} // namespace

XbbTable *Calendar::table_get() { return g_table; }
void *XbbTable::data_by_name(const char *name) { return const_cast<char *>(name); }
void CellSprite::set_depth(int) {}
CellSprite *sprite_create_screen_named(void *, void *, short, short, const char *tiles_name, const char *,
                                       unsigned int, unsigned char)
{
    FakeSprite &s = g_sprites[g_sprite_count++];
    std::strncpy(s.cells, tiles_name, sizeof(s.cells) - 1);
    return reinterpret_cast<CellSprite *>(s.bytes);
}

namespace {

const char *cells_of(CellSprite *s)
{
    for (int i = 0; i < g_sprite_count; i++)
        if (reinterpret_cast<CellSprite *>(g_sprites[i].bytes) == s)
            return g_sprites[i].cells;
    return "";
}

alignas(8) unsigned char g_day_bytes[sizeof(CalendarDay)];

alignas(8) unsigned char g_calendar_bytes[sizeof(Calendar)];

/* A day of the grid with no icons, as CalendarDay::init has it before the builders. */
CalendarDay *day_reset(int day)
{
    std::memset(g_day_bytes, 0, sizeof(g_day_bytes));
    std::memset(g_sprites, 0, sizeof(g_sprites));
    g_sprite_count = 0;
    CalendarDay *d = reinterpret_cast<CalendarDay *>(g_day_bytes);
    d->day = (s8)day;
    d->calendar = reinterpret_cast<Calendar *>(g_calendar_bytes);
    return d;
}

void build_all(CalendarDay *d, GameDate *date)
{
    d->build_player_birthday(date);
    d->build_anniversary(date);
    d->build_child_birthday(date);
    d->build_inhabitant_birthday(date);
    d->build_festival(date);
}

void test_calendar_icons()
{
    // The player's birthday (a boy: the character file 00) on a festival day: both icons.
    GameState *gs = festival_state_full();
    gs->stat_set(STAT_PLAYER_BIRTHDAY_SEASON, SEASON_SPRING);
    gs->stat_set(STAT_PLAYER_BIRTHDAY_DAY, FESTIVAL_SHEEP_DAY);
    GameDate date = date_of(1, SEASON_SPRING, FESTIVAL_SHEEP_DAY);
    CalendarDay *d = day_reset(FESTIVAL_SHEEP_DAY);
    build_all(d, &date);
    CHECK(g_sprite_count == 2);
    CHECK(std::strcmp(cells_of(d->icons[0]), "calendar_chara00.NCBR") == 0);
    CHECK(std::strcmp(cells_of(d->icons[1]), "calendar_icon03.NCBR") == 0);
    // The anniversary on the player's birthday: the birthday icon stays and no anniversary sprite is made.
    gs->stat_set(STAT_MARRIED, 1);
    gs->stat_set(STAT_WEDDING_SEASON, SEASON_SPRING);
    gs->stat_set(STAT_WEDDING_DAY, FESTIVAL_SHEEP_DAY);
    d = day_reset(FESTIVAL_SHEEP_DAY);
    build_all(d, &date);
    CHECK(g_sprite_count == 2 && std::strcmp(cells_of(d->icons[0]), "calendar_chara00.NCBR") == 0);
    // BUG (CalendarDay::build_child_birthday): the child's birthday on the same day tests icons[1], finds it
    // empty, and puts the child's icon over the birthday's in icons[0]; the player's sprite is made and lost.
    gs->stat_set(STAT_CHILD_BORN, 1);
    gs->stat_set(STAT_CHILD_IS_GIRL, 1);
    gs->stat_set(STAT_CHILD_BIRTHDAY_SEASON, SEASON_SPRING);
    gs->stat_set(STAT_CHILD_BIRTHDAY_DAY, FESTIVAL_SHEEP_DAY);
    d = day_reset(FESTIVAL_SHEEP_DAY);
    build_all(d, &date);
    CHECK(g_sprite_count == 3);
    CHECK(std::strcmp(g_sprites[0].cells, "calendar_chara00.NCBR") == 0);
    CHECK(std::strcmp(cells_of(d->icons[0]), "calendar_chara0D.NCBR") == 0);
    CHECK(std::strcmp(cells_of(d->icons[1]), "calendar_icon03.NCBR") == 0);
    // An inhabitant's birthday takes icons[1], so that day's festival icon is not made: the Goddess on Spring 8.
    gs = festival_state_full();
    date = date_of(1, SEASON_SPRING, FESTIVAL_HARVEST_GODDESS_DAY);
    d = day_reset(FESTIVAL_HARVEST_GODDESS_DAY);
    build_all(d, &date);
    CHECK(g_sprite_count == 1 && d->icons[0] == nullptr);
    CHECK(std::strcmp(cells_of(d->icons[1]), "calendar_chara1D.NCBR") == 0);
    // An inhabitant who has not come has no icon; the Goddess is also in the roster, so her festival goes too.
    gs->inhabitant_state_set(NPC_HARVEST_GODDESS, INHABITANT_NOT_COME);
    d = day_reset(FESTIVAL_HARVEST_GODDESS_DAY);
    build_all(d, &date);
    CHECK(g_sprite_count == 0);
    // Mark's birthday shows only to a girl, Chelsea's only to a boy.
    gs = festival_state_full();
    date = date_of(1, SEASON_WINTER, 26);
    d = day_reset(26);
    build_all(d, &date);
    CHECK(g_sprite_count == 0);
    gs->stat_set(STAT_PLAYER_IS_GIRL, 1);
    d = day_reset(26);
    build_all(d, &date);
    CHECK(g_sprite_count == 1 && std::strcmp(cells_of(d->icons[1]), "calendar_chara00.NCBR") == 0);
    date = date_of(1, SEASON_SPRING, 19);
    d = day_reset(19);
    build_all(d, &date);
    CHECK(g_sprite_count == 0);
}

} // namespace

int main()
{
    test_special_dates();
    test_season_tables();
    test_points_and_forecast();
    test_clock();
    test_festival_dates();
    test_birthdays();
    test_icon_names();
    test_festival_gates();
    test_pumpkin_festival();
    test_festival_today();
    test_clock_tick();
    test_day_phases();
    test_date_arithmetic();
    test_birthday_getters();
    test_calendar_icons();
    return host_check_report("calendar_weather");
}
