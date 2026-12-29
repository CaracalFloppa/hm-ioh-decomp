/* BuildSchedule.hpp: when the town's buildings are built and remodeled
 * (rom/schedule/build/build.xbb): read each night (FieldScene::cmd_night). */
#ifndef IOH_BUILDSCHEDULE_HPP
#define IOH_BUILDSCHEDULE_HPP

#include "common/types.h"

/* The schedule's entries (slots), by the game stat each sets (build_schedule_stats.cpp's
 * entry_stat_ids). */
enum BuildScheduleSlot {
    BUILD_SLOT_CHURCH,
    BUILD_SLOT_UNUSED_1, /* no stat */
    BUILD_SLOT_INN,
    BUILD_SLOT_CHEN_STORE,
    BUILD_SLOT_TARO_HOUSE,
    BUILD_SLOT_GANNON_SHOP,
    BUILD_SLOT_MIRABELLE_SHOP,
    BUILD_SLOT_MANSION,
    BUILD_SLOT_PIERRE_HOUSE,
    BUILD_SLOT_LANNA_HOUSE,
    BUILD_SLOT_DINER,
    BUILD_SLOT_CAFE,
    BUILD_SLOT_HOTEL,
    BUILD_SLOT_DENNY_HOUSE,
    BUILD_SLOT_UNUSED_14, /* no stat */
    BUILD_SLOT_COUNT,
};

/* An entry's condition lists, by the building's stage (BuildSchedule::list_for_stage; -1 is none):
 * the build list while the building is not there (Pierre's and Lanna's houses, the mansion), and
 * two remodel lists: the third for the Inn, the Hotel and the mansion, the second for every other
 * remodel. */
enum BuildScheduleList {
    BUILD_LIST_NONE = -1,
    BUILD_LIST_BUILD,
    BUILD_LIST_REMODEL,
    BUILD_LIST_REMODEL_2,
    BUILD_LIST_COUNT,
};

/* BUILD_COND_MARISA_SETTLED: the days on the island from which Marisa counts as settled. */
#define MARISA_SETTLED_DAYS 2

/* BuildCondition::type: what condition_holds tests, each by the code that reads it. */
enum BuildConditionType {
    BUILD_COND_NATHAN_FRIENDSHIP, /* Nathan's friendship points */
    BUILD_COND_PIERRE_STATE,      /* an inhabitant's state (InhabitantState) */
    BUILD_COND_REGIS_STATE,
    BUILD_COND_LANNA_STATE,
    BUILD_COND_GANNON_STATE,
    BUILD_COND_NATHAN_STATE,
    BUILD_COND_LUKE_STATE,
    BUILD_COND_ELIZA_STAYED,    /* Eliza has come and spent a day on the island (fixed test) */
    BUILD_COND_MARISA_SETTLED,  /* Marisa is present, for MARISA_SETTLED_DAYS days (fixed test) */
    BUILD_COND_CHEN_GOLD_SPENT, /* STAT_CHEN_GOLD_SPENT */
    BUILD_COND_SHIPPING_TOTAL,  /* GameState::shipping_total */
    BUILD_COND_KITCHEN_OWNED,   /* STAT_KITCHEN_OWNED */
    /* how many inhabitants NPC_NOE .. NPC_BROOK have come, the Harvest Sprites too */
    BUILD_COND_INHABITANTS_COME,
    /* every MINE inhabitant (NPC_BRENT .. NPC_JAMES) has come (fixed test) */
    BUILD_COND_MINERS_ALL_COME,
    BUILD_COND_ANIMAL_TOOLS,  /* the bell, brush, milker and clippers all bought (fixed test) */
    BUILD_COND_DINER_ENTERED, /* STAT_DINER_ENTERED */
    BUILD_COND_CAFE_ENTERED,  /* STAT_CAFE_ENTERED */
    BUILD_COND_NEVER, /* no test: always false; the file gives it to a list that must never pass */
};

/* One condition of a list. */
struct BuildCondition {
    u8 type;           /* condition_holds's switch: which statistic */
    s8 op;             /* condition_compare's operator */
    s32 compare_value; /* condition_compare's right side */
};
IOH_CHECK_SIZE(BuildCondition, 0x08);
IOH_CHECK_OFFSET(BuildCondition, type, 0x00);
IOH_CHECK_OFFSET(BuildCondition, op, 0x01);
IOH_CHECK_OFFSET(BuildCondition, compare_value, 0x04);

/* One entry: the three lists' lengths and the lists. */
struct BuildScheduleEntry {
    s8 count[BUILD_LIST_COUNT];
    BuildCondition *list[BUILD_LIST_COUNT];
};
IOH_CHECK_SIZE(BuildScheduleEntry, 0x10);
IOH_CHECK_OFFSET(BuildScheduleEntry, list, 0x04);

class BuildSchedule
{
  public:
    BuildSchedule();
    ~BuildSchedule(); /* free() */
    void load();
    void free();
    void update_stats();
    BuildScheduleList list_for_stage(int slot);
    /* build_schedule_conditions.cpp */
    bool build_conditions_hold(int slot);     /* every condition of the entry's build list holds */
    bool remodel_conditions_hold(int slot);   /* ... of its first remodel list */
    bool remodel_2_conditions_hold(int slot); /* ... of its second remodel list */
    bool condition_holds(int unused, BuildCondition *condition);

    BuildScheduleEntry *entries; /* BUILD_SLOT_COUNT of them */
};
IOH_CHECK_SIZE(BuildSchedule, 0x04);

#endif
