/* AppearData.hpp: the appearance-schedule manager of src/game/npcs/AppearData.cpp.
 *
 * 102 AppearInfo records are allocated by load and filled from rom/schedule/appear/appear.xbb.
 * Each record owns three condition lists (arrive, leave, return); condition_eval evaluates one
 * condition and arrive_conds_hold / leave_conds_hold / return_conds_hold walk them. A real
 * (non-polymorphic) class: a stack object of InhabitantManager::presence_update_all, asked by
 * InhabitantManager::appear_process. */
#ifndef IOH_APPEARDATA_HPP
#define IOH_APPEARDATA_HPP

#include "common/types.h"

struct XbbTable;

/* APPEAR_COND_MIRABELLE_STAYED_5_DAYS: Mirabelle's days on the island. */
#define MIRABELLE_STAYED_DAYS 5

/* What an AppearCond tests (AppearData::condition_eval): a value compared with the condition's
 * operand by its operator, or a fixed test. Named by what condition_eval reads: a game stat, an
 * inhabitant's state or points (INHABITANT_STATE / DAYS_SINCE_CONTACT / AWAY_DAYS_LEFT read the
 * record's own inhabitant), a shipping or catch total. The totals by season or water go by the
 * crop, fruit or fish, not by when or where it was shipped or caught: FISH_CAUGHT_SPRING is every
 * catch so far of the species that live in spring, and TOWN_WATERS those of the towns, the jungle
 * and the Ranch. ENGAGED: a fiance is set; INHABITANTS_COME: the inhabitant records 31..100 not
 * INHABITANT_NOT_COME; the DAYS_1_TO_25 kinds: the season's days 1..25; SIX_SPRITES_MET: Ben,
 * Kalen, Manfred, Neil, Earl and Rock; the RETURNED kinds: the rival couple left for the birth and
 * came back. 110 and 111 are always false. */
enum AppearCondKind {
    APPEAR_COND_DAY,
    APPEAR_COND_WEEKDAY,
    APPEAR_COND_SEASON,
    APPEAR_COND_PLAYER_IS_GIRL,
    APPEAR_COND_DAYS_SINCE_CONTACT,
    APPEAR_COND_AWAY_DAYS_LEFT,
    APPEAR_COND_INHABITANT_STATE,
    APPEAR_COND_ENGAGED,
    APPEAR_COND_RESIDENTS_MET,
    APPEAR_COND_RESIDENTS_COMPLETE,
    APPEAR_COND_CHARLIE_ARRIVAL_DAY,
    APPEAR_COND_GANNON_ARRIVAL_DAYS,
    APPEAR_COND_MARK_ENGAGED,
    APPEAR_COND_CHELSEA_ENGAGED,
    APPEAR_COND_DENNY_ENGAGED,
    APPEAR_COND_PIERRE_ENGAGED,
    APPEAR_COND_LANNA_ENGAGED,
    APPEAR_COND_SABRINA_ENGAGED,
    APPEAR_COND_REGIS_STATE,
    APPEAR_COND_PIERRE_STATE,
    APPEAR_COND_NATHAN_STATE,
    APPEAR_COND_LANNA_STATE,
    APPEAR_COND_GANNON_STATE,
    APPEAR_COND_MIRABELLE_STATE,
    APPEAR_COND_VANESSA_STATE,
    APPEAR_COND_ROBIN_STATE,
    APPEAR_COND_LUKE_STATE,
    APPEAR_COND_SEAN_STATE,
    APPEAR_COND_MADELYNN_STATE,
    APPEAR_COND_THELMA_STATE,
    APPEAR_COND_INHABITANTS_COME,
    APPEAR_COND_LANCE_FRIENDSHIP,
    APPEAR_COND_GERALD_FRIENDSHIP,
    APPEAR_COND_JON_FRIENDSHIP,
    APPEAR_COND_KNOX_FRIENDSHIP,
    APPEAR_COND_NICOLE_FRIENDSHIP,
    APPEAR_COND_MOIRA_FRIENDSHIP,
    APPEAR_COND_ANABELLE_FRIENDSHIP,
    APPEAR_COND_WINONA_FRIENDSHIP,
    APPEAR_COND_INN_STAGE,
    APPEAR_COND_HOTEL_STAGE,
    APPEAR_COND_ROAD_FROM_RANCH_STAGE,
    APPEAR_COND_ROAD_WEST_TOWN_MAIN_STAGE,
    APPEAR_COND_ROAD_TO_BEACH_STAGE,
    APPEAR_COND_ROAD_AT_REGIS_STAGE,
    APPEAR_COND_ROAD_PIERRE_INN_STAGE,
    APPEAR_COND_ROAD_AT_INN_STAGE,
    APPEAR_COND_ROAD_CAFE_DINER_STAGE,
    APPEAR_COND_ROAD_TO_MEADOW_STAGE,
    APPEAR_COND_OFFERING_LIKED,
    APPEAR_COND_OFFERINGS_LIKED_SEASON,
    APPEAR_COND_DISHES_COOKED_SEASON,
    APPEAR_COND_ITEMS_SHIPPED_SEASON,
    APPEAR_COND_FISH_SHIPPED_SEASON,
    APPEAR_COND_VEGETABLES_SHIPPED_SEASON,
    APPEAR_COND_FRUIT_SHIPPED_SEASON,
    APPEAR_COND_ORE_SHIPPED_SEASON,
    APPEAR_COND_MAYONNAISE_SHIPPED_SEASON,
    APPEAR_COND_CHEESE_SHIPPED_SEASON,
    APPEAR_COND_YOGURT_SHIPPED_SEASON,
    APPEAR_COND_BUTTER_SHIPPED_SEASON,
    APPEAR_COND_YARN_SHIPPED_SEASON,
    APPEAR_COND_RICE_SHIPPED_SEASON,
    APPEAR_COND_CROPS_SHIPPED_SPRING,
    APPEAR_COND_CROPS_SHIPPED_SUMMER,
    APPEAR_COND_CROPS_SHIPPED_FALL,
    APPEAR_COND_FRUIT_SHIPPED_SUMMER,
    APPEAR_COND_FRUIT_SHIPPED_FALL,
    APPEAR_COND_RICE_SHIPPED,
    APPEAR_COND_ORES_SHIPPED,
    APPEAR_COND_FISH_CAUGHT,
    APPEAR_COND_FISH_CAUGHT_SPRING,
    APPEAR_COND_FISH_CAUGHT_SUMMER,
    APPEAR_COND_FISH_CAUGHT_FALL,
    APPEAR_COND_FISH_CAUGHT_WINTER,
    APPEAR_COND_FISH_CAUGHT_TOWN_WATERS,
    APPEAR_COND_FISH_CAUGHT_FOREST,
    APPEAR_COND_FISH_CAUGHT_BEACH,
    APPEAR_COND_MINERALS_DUG,
    APPEAR_COND_RECIPES_KNOWN,
    APPEAR_COND_MAYONNAISE_MADE,
    APPEAR_COND_CHEESE_MADE,
    APPEAR_COND_YOGURT_MADE,
    APPEAR_COND_BUTTER_MADE,
    APPEAR_COND_YARN_MADE,
    APPEAR_COND_GOLD_SPENT,
    APPEAR_COND_CHICKENS,
    APPEAR_COND_COWS_AND_SHEEP,
    APPEAR_COND_SPRING_DAYS_1_TO_25,
    APPEAR_COND_SUMMER_DAYS_1_TO_25,
    APPEAR_COND_FALL_DAYS_1_TO_25,
    APPEAR_COND_WINTER_DAYS_1_TO_25,
    APPEAR_COND_HOUSE_SIZE,
    APPEAR_COND_BEN_MET,
    APPEAR_COND_NEIL_MET,
    APPEAR_COND_MANFRED_MET,
    APPEAR_COND_KALEN_MET,
    APPEAR_COND_SIX_SPRITES_MET,
    APPEAR_COND_MINE_LOWEST_FLOOR,
    APPEAR_COND_FESTIVALS_ENTERED,
    APPEAR_COND_FESTIVALS_ENTERED_YEAR,
    APPEAR_COND_FESTIVALS_WON,
    APPEAR_COND_FESTIVALS_WON_YEAR,
    APPEAR_COND_COOKING_FESTIVAL_WINS,
    APPEAR_COND_VAUGHN_SABRINA_RETURNED,
    APPEAR_COND_ELLIOT_JULIA_RETURNED,
    APPEAR_COND_DENNY_LANNA_RETURNED,
    APPEAR_COND_PIERRE_NATALIE_RETURNED,
    APPEAR_COND_ANY_ENGAGEMENT,
    APPEAR_COND_MIRABELLE_STAYED_5_DAYS,
    APPEAR_COND_NEVER_1, /* these two never hold */
    APPEAR_COND_NEVER_2,
};

#define APPEAR_COND_FILE_SIZE 6 /* a condition in appear.xbb: kind, op, operand (4) */

/* 8 bytes in memory (the file form is 6 bytes: kind, op, value). */
struct AppearCond {
    s8 kind;     /* an AppearCondKind */
    s8 op;       /* a ConditionOp (condition_compare) */
    s8 unk_02;   /* not in the file's form; nothing uses it */
    s32 operand; /* what the kind's value is compared with */
};
IOH_CHECK_SIZE(AppearCond, 8);
IOH_CHECK_OFFSET(AppearCond, kind, 0x00);
IOH_CHECK_OFFSET(AppearCond, op, 0x01);
IOH_CHECK_OFFSET(AppearCond, unk_02, 0x02);
IOH_CHECK_OFFSET(AppearCond, operand, 0x04);

/* One inhabitant's three condition lists, each asked by InhabitantManager::appear_process in one
 * inhabitant state: not come yet (the inhabitant arrives when all hold), on the island (it leaves),
 * away (it comes back). */
struct AppearInfo {
    s8 arrive_count;
    s8 leave_count;
    s8 return_count;
    AppearCond *arrive_conds;
    AppearCond *leave_conds;
    AppearCond *return_conds;
};
IOH_CHECK_OFFSET(AppearInfo, arrive_count, 0x0);
IOH_CHECK_OFFSET(AppearInfo, return_count, 0x2);
IOH_CHECK_OFFSET(AppearInfo, arrive_conds, 0x4);
IOH_CHECK_OFFSET(AppearInfo, return_conds, 0xC);
IOH_CHECK_SIZE(AppearInfo, 16);

/* Manager: first word points at the 102-entry AppearInfo array. */
struct AppearData {
    AppearData();
    ~AppearData();
    void load();
    void free();
    bool arrive_conds_hold(int idx);
    bool leave_conds_hold(int idx);
    bool return_conds_hold(int idx);
    void table_load(XbbTable *table, int residents);
    bool condition_eval(int idx, AppearCond *cond);

    AppearInfo *records; /* NPC_RECORD_COUNT of them, one per inhabitant id */
};

#endif
