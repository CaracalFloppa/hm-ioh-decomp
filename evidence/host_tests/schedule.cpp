// host-test: src/game/npcs/schedule.cpp src/game/game_state/game_state.cpp src/game/calendar/game_clock.cpp
// host-test: src/game/calendar/festival_calendar.cpp src/game/game_state/game_stat_bank_get.cpp
// host-test: src/game/game_state/game_stat_limits.cpp src/lib/nitro/fx/fx_cp.c
/* schedule.cpp: a schedule's condition ids (ScheduleLoader::conditions_ok, docs/systems/npcs.md, Edges): every id
 * 0..35 both ways, on entries built here. Each check sets every stat a condition reads: the one the condition tests
 * one way, every other building stage, inhabitant, met flag, rival couple and the tower the other way, so a condition
 * that read another's stat would flip. Then an entry with no condition, one with two, and an id past the list. The
 * state lives in a zeroed block. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include "common/singleton.h"

#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/schedule.hpp"

template <class T> T *Singleton<T>::s_instance;

namespace {

alignas(8) unsigned char g_state_bytes[sizeof(GameState)];
/* The loader's one byte: conditions_ok reads none of it (its constructor opens the archive, which a host test has
 * no ROM for). */
alignas(8) unsigned char g_loader_bytes[sizeof(ScheduleLoader)];

ScheduleLoader *loader()
{
    return reinterpret_cast<ScheduleLoader *>(g_loader_bytes);
}

GameState *state_reset()
{
    std::memset(g_state_bytes, 0, sizeof(g_state_bytes));
    GameState *gs = reinterpret_cast<GameState *>(g_state_bytes);
    Singleton<GameState>::s_instance = gs;
    return gs;
}

/* The building stages the conditions read, in the order of their condition pairs. */
const int k_buildings[] = {STAT_CHURCH_STAGE,  STAT_CHEN_STORE_STAGE, STAT_DINER_STAGE, STAT_CAFE_STAGE,
                           STAT_MANSION_STAGE, STAT_INN_STAGE,        STAT_HOTEL_STAGE, STAT_MIRABELLE_SHOP_STAGE};
const int k_present[] = {NPC_PIERRE, NPC_CHARLIE, NPC_ELIZA};
const int k_met[] = {STAT_EARL_MET, STAT_NEIL_MET, STAT_BEN_MET, STAT_MANFRED_MET};
const int k_rivals[] = {STAT_RIVAL_EVENTS_ELLIOT_JULIA, STAT_RIVAL_EVENTS_VAUGHN_SABRINA,
                        STAT_RIVAL_EVENTS_DENNY_LANNA, STAT_RIVAL_EVENTS_PIERRE_NATALIE};

/* Every stat the conditions read set to one value of each kind: the building stages, the three inhabitants' presence,
 * the met flags, every couple's first rival event, the tower; a plain day (Spring 1, no festival). */
void world(GameState *gs, int stage, int presence, int met, int rival_seen, int tower)
{
    for (int stat : k_buildings)
        gs->stat_set(stat, stage);
    for (int npc : k_present)
        gs->inhabitant_state_set(npc, presence);
    for (int stat : k_met)
        gs->stat_set(stat, met);
    for (int stat : k_rivals)
        gs->stat_set(stat + RIVAL_EVENT_1_SEEN, rival_seen);
    gs->stat_set(STAT_WADA_TOWER, tower);
    gs->date.year = 1;
    gs->date.season = SEASON_SPRING;
    gs->date.day = 0;
}

bool holds(int slot, int id)
{
    int ids[1] = {id};
    Schedule e = {};
    e.cond_count = 1;
    e.cond_ids = ids;
    return loader()->conditions_ok(slot, &e);
}

/* Building condition `id` on building `b`'s stage `stage`, every other building at `others`. */
bool building(int id, int b, int stage, int others)
{
    GameState *gs = GameState::instance();
    world(gs, others, INHABITANT_PRESENT, 0, 0, 0);
    gs->stat_set(k_buildings[b], stage);
    return holds(NPC_MARK, id);
}

void test_buildings()
{
    // The built / not built pairs: the Church, Chen's store, the Diner, the Cafe; Mirabelle's shop.
    const int built[][2] = {{SCHEDULE_COND_CHURCH_BUILT, 0},     {SCHEDULE_COND_CHEN_STORE_BUILT, 1},
                            {SCHEDULE_COND_DINER_BUILT, 2},      {SCHEDULE_COND_CAFE_BUILT, 3},
                            {SCHEDULE_COND_MIRABELLE_SHOP_BUILT, 7}};
    for (const auto &c : built) {
        const int id = c[0], b = c[1];
        const int not_built = id + 1;
        CHECK(!building(id, b, DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED));
        CHECK(building(id, b, DEVELOPMENT_BUILT, DEVELOPMENT_NOT_BUILT));
        CHECK(building(id, b, DEVELOPMENT_REMODELED, DEVELOPMENT_NOT_BUILT));
        CHECK(building(not_built, b, DEVELOPMENT_NOT_BUILT, DEVELOPMENT_BUILT));
        CHECK(!building(not_built, b, DEVELOPMENT_BUILT, DEVELOPMENT_NOT_BUILT));
        CHECK(!building(not_built, b, DEVELOPMENT_REMODELED, DEVELOPMENT_NOT_BUILT));
    }
    // The remodeled pairs (not remodeled first): the Mansion, the Inn, the Hotel.
    const int remodel[][2] = {{SCHEDULE_COND_MANSION_NOT_REMODELED, 4},
                              {SCHEDULE_COND_INN_NOT_REMODELED, 5},
                              {SCHEDULE_COND_HOTEL_NOT_REMODELED, 6}};
    for (const auto &c : remodel) {
        const int id = c[0], b = c[1];
        const int remodeled = id + 1;
        CHECK(building(id, b, DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED));
        CHECK(building(id, b, DEVELOPMENT_BUILT, DEVELOPMENT_REMODELED));
        CHECK(!building(id, b, DEVELOPMENT_REMODELED, DEVELOPMENT_BUILT));
        CHECK(!building(remodeled, b, DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED));
        CHECK(!building(remodeled, b, DEVELOPMENT_BUILT, DEVELOPMENT_REMODELED));
        CHECK(building(remodeled, b, DEVELOPMENT_REMODELED, DEVELOPMENT_BUILT));
    }
}

/* Presence condition `id` on inhabitant `v`'s state `state`, the other two inhabitants at `others`. */
bool presence(int id, int v, int state, int others)
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_BUILT, others, 0, 0, 0);
    gs->inhabitant_state_set(k_present[v], state);
    return holds(NPC_MARK, id);
}

void test_presence()
{
    // Pierre, Charlie, Eliza: present holds only on INHABITANT_PRESENT (not before they come, nor while away).
    const int ids[] = {SCHEDULE_COND_PIERRE_PRESENT, SCHEDULE_COND_CHARLIE_PRESENT, SCHEDULE_COND_ELIZA_PRESENT};
    for (int v = 0; v < 3; v++) {
        const int id = ids[v];
        CHECK(presence(id, v, INHABITANT_PRESENT, INHABITANT_NOT_COME));
        CHECK(!presence(id, v, INHABITANT_NOT_COME, INHABITANT_PRESENT));
        CHECK(!presence(id, v, INHABITANT_AWAY, INHABITANT_PRESENT));
        CHECK(!presence(id + 1, v, INHABITANT_PRESENT, INHABITANT_NOT_COME));
        CHECK(presence(id + 1, v, INHABITANT_NOT_COME, INHABITANT_PRESENT));
        CHECK(presence(id + 1, v, INHABITANT_AWAY, INHABITANT_PRESENT));
    }
}

/* Met condition `id` on flag `m` at `value`, the other flags at `others`. */
bool met(int id, int m, int value, int others)
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_BUILT, INHABITANT_PRESENT, others, 0, 0);
    gs->stat_set(k_met[m], value);
    return holds(NPC_MARK, id);
}

void test_met()
{
    // Earl, Neil, Ben, Manfred: met is any value but 0.
    const int ids[] = {SCHEDULE_COND_EARL_MET, SCHEDULE_COND_NEIL_MET, SCHEDULE_COND_BEN_MET,
                       SCHEDULE_COND_MANFRED_MET};
    for (int m = 0; m < 4; m++) {
        const int id = ids[m];
        CHECK(met(id, m, 1, 0));
        CHECK(!met(id, m, 0, 1));
        CHECK(!met(id + 1, m, 1, 0));
        CHECK(met(id + 1, m, 0, 1));
    }
}

/* The first rival event of couple `c` at `seen`, the other couples' at `others`, asked for inhabitant `slot`. */
bool rival(int id, int slot, int c, int seen, int others)
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_BUILT, INHABITANT_PRESENT, 0, others, 0);
    gs->stat_set(k_rivals[c] + RIVAL_EVENT_1_SEEN, seen);
    return holds(slot, id);
}

void test_rivals()
{
    // The couple is the inhabitant's own: each of the eight reads its couple's flag and no other.
    const int couples[][2] = {{NPC_ELLIOT, NPC_JULIA}, {NPC_VAUGHN, NPC_SABRINA}, {NPC_DENNY, NPC_LANNA},
                              {NPC_PIERRE, NPC_NATALIE}};
    for (int c = 0; c < 4; c++) {
        for (int slot : couples[c]) {
            CHECK(rival(SCHEDULE_COND_RIVAL_EVENT_1_NOT_SEEN, slot, c, 0, 1));
            CHECK(!rival(SCHEDULE_COND_RIVAL_EVENT_1_NOT_SEEN, slot, c, 1, 0));
            CHECK(!rival(SCHEDULE_COND_RIVAL_EVENT_1_SEEN, slot, c, 0, 1));
            CHECK(rival(SCHEDULE_COND_RIVAL_EVENT_1_SEEN, slot, c, 1, 0));
        }
    }
    // Anyone outside the four couples passes both, whatever the flags.
    for (int seen = 0; seen <= 1; seen++) {
        CHECK(rival(SCHEDULE_COND_RIVAL_EVENT_1_NOT_SEEN, NPC_MARK, 0, seen, seen));
        CHECK(rival(SCHEDULE_COND_RIVAL_EVENT_1_SEEN, NPC_MARK, 0, seen, seen));
    }
}

/* Today the festival day (season, day), with its gates met (Kalen met; Pierre, Denny and Lanna come). */
bool festival_day(int id, int season, int day)
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_BUILT, INHABITANT_PRESENT, 0, 0, 0);
    gs->stat_set(STAT_KALEN_MET, 1);
    gs->inhabitant_state_set(NPC_DENNY, INHABITANT_PRESENT);
    gs->inhabitant_state_set(NPC_LANNA, INHABITANT_PRESENT);
    gs->date.season = (s8)season;
    gs->date.day = (s8)day;
    return holds(NPC_MARK, id);
}

void test_festivals()
{
    // The Cooking Festival (Spring 24) and the Fishing Contest (Winter 20), each held only on its own day.
    CHECK(festival_day(SCHEDULE_COND_COOKING_FESTIVAL, SEASON_SPRING, FESTIVAL_COOKING_DAY));
    CHECK(!festival_day(SCHEDULE_COND_COOKING_FESTIVAL, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY));
    CHECK(!festival_day(SCHEDULE_COND_COOKING_FESTIVAL, SEASON_SPRING, FESTIVAL_COOKING_DAY + 1));
    CHECK(festival_day(SCHEDULE_COND_FISHING_CONTEST, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY));
    CHECK(!festival_day(SCHEDULE_COND_FISHING_CONTEST, SEASON_SPRING, FESTIVAL_COOKING_DAY));
    CHECK(!festival_day(SCHEDULE_COND_FISHING_CONTEST, SEASON_WINTER, FESTIVAL_FISHING_CONTEST_DAY - 1));
    // A festival day whose gate fails is no festival: the Cooking Festival before Kalen is met.
    GameState *gs = GameState::instance();
    festival_day(SCHEDULE_COND_COOKING_FESTIVAL, SEASON_SPRING, FESTIVAL_COOKING_DAY);
    gs->stat_set(STAT_KALEN_MET, 0);
    CHECK(!holds(NPC_MARK, SCHEDULE_COND_COOKING_FESTIVAL));
}

bool tower(int id, int value)
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_BUILT, INHABITANT_PRESENT, 0, 0, value);
    return holds(NPC_MARK, id);
}

void test_tower()
{
    // The tower stat, a flag (it keeps 0 or 1): condition 34 holds while it is set, condition 35 while it is clear.
    CHECK(!tower(SCHEDULE_COND_WADA_TOWER, 0));
    CHECK(tower(SCHEDULE_COND_WADA_TOWER, 1));
    CHECK(tower(SCHEDULE_COND_NOT_FRIEND_OF_WADA, 0));
    CHECK(!tower(SCHEDULE_COND_NOT_FRIEND_OF_WADA, 1));
}

void test_lists()
{
    GameState *gs = GameState::instance();
    world(gs, DEVELOPMENT_NOT_BUILT, INHABITANT_PRESENT, 0, 0, 0);
    // No condition holds; every condition must hold, in any order; an id past the list (36 on) is no test.
    Schedule e = {};
    CHECK(loader()->conditions_ok(NPC_MARK, &e));
    int both[2] = {SCHEDULE_COND_CHURCH_NOT_BUILT, SCHEDULE_COND_PIERRE_PRESENT};
    e.cond_ids = both;
    e.cond_count = 2;
    CHECK(loader()->conditions_ok(NPC_MARK, &e));
    gs->inhabitant_state_set(NPC_PIERRE, INHABITANT_AWAY);
    CHECK(!loader()->conditions_ok(NPC_MARK, &e));
    both[0] = SCHEDULE_COND_PIERRE_PRESENT;
    both[1] = SCHEDULE_COND_CHURCH_NOT_BUILT;
    CHECK(!loader()->conditions_ok(NPC_MARK, &e));
    gs->inhabitant_state_set(NPC_PIERRE, INHABITANT_PRESENT);
    gs->stat_set(STAT_CHURCH_STAGE, DEVELOPMENT_BUILT);
    CHECK(!loader()->conditions_ok(NPC_MARK, &e));
    CHECK(holds(NPC_MARK, SCHEDULE_COND_NOT_FRIEND_OF_WADA + 1));
    CHECK(holds(NPC_MARK, -1));
}

} // namespace

int main()
{
    state_reset();
    test_buildings();
    test_presence();
    test_met();
    test_rivals();
    test_festivals();
    test_tower();
    test_lists();
    return host_check_report("schedule");
}
