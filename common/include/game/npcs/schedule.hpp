/* schedule.hpp: the inhabitants' schedules as schedule.cpp loads them from
 * "rom/schedule/schedule.xbb", and the loader InhabitantManager runs on its stack to fill its
 * schedule slots. */
#ifndef IOH_SCHEDULE_HPP
#define IOH_SCHEDULE_HPP

#include "common/npc_ids.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"

struct XbbTable;

/* ScheduleStep::behavior: 0 or more stands behavior * 60 updates, then wanders near the point;
 * these two stand still; any other negative number walks an action pattern. */
#define NPC_BEHAVIOR_STILL -1
#define NPC_BEHAVIOR_NO_SHADOW -100 /* stand still with no shadow */
/* the action pattern of a behavior b: -b - NPC_BEHAVIOR_PATTERN_BASE */
#define NPC_BEHAVIOR_PATTERN_BASE 2

/* One step of an inhabitant's schedule: where and how the inhabitant spends the time from `time`
 * on. The word array makes a step copy as a block. */
union ScheduleStep {
    struct {
        Clock time; /* the hour and minute the step starts */
        s8 facing;
        s8 behavior; /* NPC_BEHAVIOR_* */
        int place;   /* NpcPlace; NPC_PLACE_PLAYER_HOUSE: in bed there, the spouse or a child */
        int x;       /* tenths of a world unit */
        int z;
    };
    s32 v[4];
};
IOH_CHECK_SIZE(ScheduleStep, 0x10);
IOH_CHECK_OFFSET(ScheduleStep, time, 0x00);
IOH_CHECK_OFFSET(ScheduleStep, facing, 0x02);
IOH_CHECK_OFFSET(ScheduleStep, behavior, 0x03);
IOH_CHECK_OFFSET(ScheduleStep, place, 0x04);
IOH_CHECK_OFFSET(ScheduleStep, x, 0x08);
IOH_CHECK_OFFSET(ScheduleStep, z, 0x0C);

/* Schedule::day_type: the day a schedule is for; any other value (the file has 10) is every day. */
enum ScheduleDayType {
    SCHEDULE_DAY_WEEKDAY_LAST = 6, /* 0..6: that weekday (GameDate::weekday) */
    SCHEDULE_DAY_FESTIVAL = 7,     /* a special festival day (festival_gathering_active) */
    SCHEDULE_DAY_NOT_COME = 8,     /* not come to the island yet (INHABITANT_NOT_COME) */
    SCHEDULE_DAY_AWAY = 9,         /* away (INHABITANT_AWAY) */
};

/* Schedule::weather: the kind of weather (npc_weather_class_get). */
enum ScheduleWeather {
    SCHEDULE_WEATHER_FAIR,
    SCHEDULE_WEATHER_WET, /* rain or snow */
    SCHEDULE_WEATHER_STORM,
    SCHEDULE_WEATHER_ANY
};

#define SCHEDULE_MARRIAGE_ANY 3 /* Schedule::marriage: any marriage state */

/* The schedule archive's indices past the inhabitants': load's "every inhabitant", and the two
 * children's three schedules each, by the child's growth stage (schedules_expand). */
#define SCHEDULE_ALL_INHABITANTS NPC_RECORD_COUNT
#define SCHEDULE_CHILD_A_FIRST (NPC_RECORD_COUNT + 1)
#define SCHEDULE_CHILD_B_FIRST (SCHEDULE_CHILD_A_FIRST + 3)

/* A schedule's condition ids (Schedule::cond_ids, ScheduleLoader::conditions_ok), by what each
 * tests: a building's stage (built: DEVELOPMENT_BUILT or more; remodeled: DEVELOPMENT_REMODELED),
 * an inhabitant present, an inhabitant met (STAT_<name>_MET), the rivals' first event (by the
 * inhabitant's couple; for anyone else both hold), today's festival, the Wada tower stat
 * (SCHEDULE_COND_WADA_TOWER: not 0; SCHEDULE_COND_NOT_FRIEND_OF_WADA: not 1). */
enum ScheduleCondition {
    SCHEDULE_COND_CHURCH_BUILT,
    SCHEDULE_COND_CHURCH_NOT_BUILT,
    SCHEDULE_COND_CHEN_STORE_BUILT,
    SCHEDULE_COND_CHEN_STORE_NOT_BUILT,
    SCHEDULE_COND_DINER_BUILT,
    SCHEDULE_COND_DINER_NOT_BUILT,
    SCHEDULE_COND_CAFE_BUILT,
    SCHEDULE_COND_CAFE_NOT_BUILT,
    SCHEDULE_COND_MANSION_NOT_REMODELED,
    SCHEDULE_COND_MANSION_REMODELED,
    SCHEDULE_COND_INN_NOT_REMODELED,
    SCHEDULE_COND_INN_REMODELED,
    SCHEDULE_COND_HOTEL_NOT_REMODELED,
    SCHEDULE_COND_HOTEL_REMODELED,
    SCHEDULE_COND_PIERRE_PRESENT,
    SCHEDULE_COND_PIERRE_NOT_PRESENT,
    SCHEDULE_COND_CHARLIE_PRESENT,
    SCHEDULE_COND_CHARLIE_NOT_PRESENT,
    SCHEDULE_COND_ELIZA_PRESENT,
    SCHEDULE_COND_ELIZA_NOT_PRESENT,
    SCHEDULE_COND_EARL_MET,
    SCHEDULE_COND_EARL_NOT_MET,
    SCHEDULE_COND_NEIL_MET,
    SCHEDULE_COND_NEIL_NOT_MET,
    SCHEDULE_COND_BEN_MET,
    SCHEDULE_COND_BEN_NOT_MET,
    SCHEDULE_COND_MANFRED_MET,
    SCHEDULE_COND_MANFRED_NOT_MET,
    SCHEDULE_COND_MIRABELLE_SHOP_BUILT,
    SCHEDULE_COND_MIRABELLE_SHOP_NOT_BUILT,
    SCHEDULE_COND_RIVAL_EVENT_1_NOT_SEEN,
    SCHEDULE_COND_RIVAL_EVENT_1_SEEN,
    SCHEDULE_COND_COOKING_FESTIVAL,
    SCHEDULE_COND_FISHING_CONTEST,
    SCHEDULE_COND_WADA_TOWER,
    SCHEDULE_COND_NOT_FRIEND_OF_WADA,
};

/* One schedule of an inhabitant: when it applies (day type, weather, marriage state and the
 * condition ids) and its steps; InhabitantManager copies the selected one into the
 * inhabitant's slot (InhabitantManager::slot_install). */
struct Schedule {
    s8 day_type; /* ScheduleDayType */
    s8 weather;  /* ScheduleWeather */
    /* GameState::marriage_state: 0 single, 1 married to the player, 2 to the rival;
     * SCHEDULE_MARRIAGE_ANY */
    s8 marriage;
    s8 cond_count;
    s8 step_count;
    int *cond_ids;       /* cond_count condition ids (conditions_ok) */
    ScheduleStep *steps; /* step_count of them, in time order */
};

IOH_CHECK_SIZE(Schedule, 0x10);
IOH_CHECK_OFFSET(Schedule, day_type, 0x00);
IOH_CHECK_OFFSET(Schedule, weather, 0x01);
IOH_CHECK_OFFSET(Schedule, marriage, 0x02);
IOH_CHECK_OFFSET(Schedule, cond_count, 0x03);
IOH_CHECK_OFFSET(Schedule, step_count, 0x04);
IOH_CHECK_OFFSET(Schedule, cond_ids, 0x08);
IOH_CHECK_OFFSET(Schedule, steps, 0x0C);

/* An inhabitant's schedules as expanded from the archive. */
struct ScheduleList {
    s8 count;
    Schedule *entries;
};

IOH_CHECK_OFFSET(ScheduleList, entries, 0x04);
IOH_CHECK_SIZE(ScheduleList, 0x08);

/* The one-byte object InhabitantManager's reloads build on the stack (constructor, one load,
 * destructor): it opens the archive, expands each inhabitant's schedules, picks the one for today
 * and installs it in the inhabitant's slot. */
struct ScheduleLoader {
    ScheduleLoader();
    ~ScheduleLoader();
    void load_all_today();
    void load_one_today(NpcId index);
    void load_all_saved();
    void schedules_load(NpcId index, int unused); /* or SCHEDULE_ALL_INHABITANTS */
    /* `index` and `id` are NpcIds. */
    void inhabitant_load(XbbTable *archive, int index, ScheduleList *list);
    bool schedules_expand(XbbTable *container, int index, ScheduleList *out);
    void schedule_install(int index, ScheduleList *list, int sel);
    Schedule *schedule_select(int id, int *out, ScheduleList *list);
    void schedules_free(ScheduleList *list);
    bool conditions_ok(int id, Schedule *schedule);

    u8 from_saved; /* 1: an inhabitant keeps the schedule its inhabitant record saved */
};

#endif
