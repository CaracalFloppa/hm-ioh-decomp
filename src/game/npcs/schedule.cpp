/* schedule.cpp: the inhabitants' schedules: ScheduleLoader opens "rom/schedule/schedule.xbb",
 * expands each inhabitant's packed schedules, picks the one whose day, weather, marriage and
 * conditions hold today and installs it in the inhabitant's InhabitantManager slot. */
#include "game/npcs/schedule.hpp"

#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/npc_ids.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/npcs/npc_places.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A schedule entry's packed head in the schedule file (day type, weather, marriage, condition
 * count), and one packed step (hour, minute, place, x, z, facing, behavior). */
#define SCHEDULE_ENTRY_HEAD_BYTES 4
#define SCHEDULE_STEP_BYTES 16

// --------------------
// DATA
// --------------------

static const char npc_schedule_archive_path[] = "rom/schedule/schedule.xbb";

// --------------------
// FUNCTIONS
// --------------------

ScheduleLoader::ScheduleLoader()
{
    from_saved = 0;
}

ScheduleLoader::~ScheduleLoader()
{
}

/* Every inhabitant, today's schedule. */
void ScheduleLoader::load_all_today()
{
    from_saved = 0;
    schedules_load(SCHEDULE_ALL_INHABITANTS, 0);
}

/* Inhabitant `index`, today's schedule. */
void ScheduleLoader::load_one_today(NpcId index)
{
    from_saved = 0;
    schedules_load(index, 0);
}

/* Every inhabitant, the schedule its inhabitant record saved. */
void ScheduleLoader::load_all_saved()
{
    from_saved = 1;
    schedules_load(SCHEDULE_ALL_INHABITANTS, 1);
}

/* Open the archive and load inhabitant `index`'s schedule (SCHEDULE_ALL_INHABITANTS: all). */
void ScheduleLoader::schedules_load(NpcId index, int unused)
{
    ScheduleList list;
    const XbbFile *bin;
    int i;

    MI_CpuFill8(&list, 0, sizeof(list));
    File file;
    bin = static_cast<const XbbFile *>(file.load_all(npc_schedule_archive_path));
    XbbTable archive(bin);

    if (index == SCHEDULE_ALL_INHABITANTS) {
        for (i = 0; i < NPC_RECORD_COUNT; i++)
            inhabitant_load(&archive, i, &list);
    } else {
        inhabitant_load(&archive, index, &list);
    }

    delete[] reinterpret_cast<const u8 *>(bin);
}

/* Expand inhabitant `index`'s schedules, select one and install it. */
void ScheduleLoader::inhabitant_load(XbbTable *archive, int index, ScheduleList *list)
{
    int sel;

    if (!InhabitantManager::instance()->has_schedule(index)) {
        list->count = 0;
        list->entries = 0;
        return;
    }

    if (schedules_expand(archive, index, list)) {
        if (from_saved != 0) {
            /* The saved index is not checked against list->count: a save made before
             * schedule.xbb changed can install past the list. */
            sel = GameState::instance()->inhabitant_schedule_get(index);
            if (sel == -1)
                schedule_select(index, &sel, list);
        } else {
            schedule_select(index, &sel, list);
        }
        /* BUG: schedule_select writes sel only on a match; when no schedule of the inhabitant holds
         * today, sel keeps an unset stack value (or the save's -1) and schedule_install copies
         * list->entries at that index. A schedule.xbb list must end in a schedule that always
         * holds. */
        schedule_install(index, list, sel);
    }
    schedules_free(list);
}

/* Expand inhabitant `index`'s packed schedules into `out`. A child has a schedule for each
 * growth stage (SCHEDULE_CHILD_A_FIRST, SCHEDULE_CHILD_B_FIRST). */
bool ScheduleLoader::schedules_expand(XbbTable *container, int index, ScheduleList *out)
{
    int size;
    int off;
    int i;
    int j;
    unsigned char *buffer;
    unsigned char *packed;
    Schedule *schedule;
    int k;
    ScheduleStep *step;

    if (index == NPC_CHILD_A) {
        index = GameState::instance()->child_growth_stage_get() + SCHEDULE_CHILD_A_FIRST;
    } else if (index == NPC_CHILD_B) {
        index = GameState::instance()->child_growth_stage_get() + SCHEDULE_CHILD_B_FIRST;
    }

    packed = (unsigned char *)container->data_at(index);
    size = container->size_at(index);
    buffer = new ("schedule.cpp(144)") unsigned char[size];
    MI_CpuCopy8(packed, buffer, size);

    off = 0;
    MI_CpuCopy8(&buffer[off], out, 1);
    off += 1;

    out->entries = new ("schedule.cpp(156)") Schedule[out->count];
    for (i = 0; i < out->count; i++) {
        schedule = &out->entries[i];

        MI_CpuCopy8(&buffer[off], &schedule->day_type, 1);
        MI_CpuCopy8(&buffer[off + 1], &schedule->weather, 1);
        MI_CpuCopy8(&buffer[off + 2], &schedule->marriage, 1);
        MI_CpuCopy8(&buffer[off + 3], &schedule->cond_count, 1);
        off += SCHEDULE_ENTRY_HEAD_BYTES;

        if (schedule->cond_count > 0) {
            schedule->cond_ids = new ("schedule.cpp(166)") int[schedule->cond_count];
            for (j = 0; j < schedule->cond_count; j++) {
                MI_CpuCopy8(&buffer[off], &schedule->cond_ids[j], sizeof(schedule->cond_ids[j]));
                off += sizeof(schedule->cond_ids[j]);
            }
        } else {
            schedule->cond_ids = 0;
        }

        MI_CpuCopy8(&buffer[off], &schedule->step_count, 1);
        off += 1;

        schedule->steps = new ("schedule.cpp(176)") ScheduleStep[schedule->step_count];
        for (k = 0; k < schedule->step_count; k++) {
            step = &schedule->steps[k];
            MI_CpuCopy8(&buffer[off + 0], &step->time.hour, 1);
            MI_CpuCopy8(&buffer[off + 1], &step->time.minute, 1);
            MI_CpuCopy8(&buffer[off + 2], &step->place, 4);
            MI_CpuCopy8(&buffer[off + 6], &step->x, 4);
            MI_CpuCopy8(&buffer[off + 10], &step->z, 4);
            MI_CpuCopy8(&buffer[off + 14], &step->facing, 1);
            MI_CpuCopy8(&buffer[off + 15], &step->behavior, 1);
            off += SCHEDULE_STEP_BYTES;
        }
    }

    delete[] buffer;
    return true;
}

/* Install schedule `sel` in the inhabitant's slot and save the choice. */
void ScheduleLoader::schedule_install(int index, ScheduleList *list, int sel)
{
    InhabitantManager::instance()->slot_install(index, &list->entries[sel]);
    GameState::instance()->inhabitant_schedule_set(index, sel);
}

/* The first schedule whose day type, weather, marriage state and conditions hold
 * today; its index goes to *out. */
Schedule *ScheduleLoader::schedule_select(int id, int *out, ScheduleList *list)
{
    Schedule *schedule;
    int presence;
    CoupleState marriage;
    int i;
    GameState *game_state;

    game_state = GameState::instance();
    presence = game_state->inhabitant_state_get(id);
    marriage = game_state->marriage_state(id);

    for (i = 0; i < list->count; i++) {
        schedule = &list->entries[i];

        if (schedule->day_type == SCHEDULE_DAY_NOT_COME) {
            if (presence != INHABITANT_NOT_COME)
                continue;
        } else if (schedule->day_type == SCHEDULE_DAY_AWAY) {
            if (presence != INHABITANT_AWAY)
                continue;
        } else if (schedule->day_type == SCHEDULE_DAY_FESTIVAL) {
            if (!festival_gathering_active())
                continue;
        } else {
            if (schedule->day_type >= 0 && schedule->day_type <= SCHEDULE_DAY_WEEKDAY_LAST) {
                GameDate key;
                game_date_get(&key);
                if (schedule->day_type != key.weekday)
                    continue;
            }
        }

        if (schedule->weather != SCHEDULE_WEATHER_ANY) {
            if (schedule->weather != npc_weather_class_get(weather_get(0)))
                continue;
        }
        if (schedule->marriage != SCHEDULE_MARRIAGE_ANY) {
            if (schedule->marriage != npc_marriage_class_get(marriage))
                continue;
        }
        if (!conditions_ok(id, schedule))
            continue;

        if (out != 0)
            *out = i;
        return schedule;
    }
    return 0;
}

/* Free the expanded schedules. */
void ScheduleLoader::schedules_free(ScheduleList *list)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->entries[i].steps != 0) {
            delete[] list->entries[i].steps;
            list->entries[i].steps = 0;
        }
        if (list->entries[i].cond_ids != 0) {
            delete[] list->entries[i].cond_ids;
            list->entries[i].cond_ids = 0;
        }
    }
    if (list->entries != 0) {
        delete[] list->entries;
        list->entries = 0;
    }
}

/* Whether every condition of `schedule` holds for inhabitant `slot`. */
bool ScheduleLoader::conditions_ok(int id, Schedule *schedule)
{
    GameDate date;
    GameDate key;
    int i;
    GameState *game_state;

    game_state = GameState::instance();
    game_date_get(&key);
    date = key;
    for (i = 0; i < schedule->cond_count; i++) {
        switch (schedule->cond_ids[i]) {
        case SCHEDULE_COND_CHURCH_BUILT:
            if (game_state->stat_get(STAT_CHURCH_STAGE) >= DEVELOPMENT_BUILT)
                break;
            return false;
        case SCHEDULE_COND_CHURCH_NOT_BUILT:
            if (game_state->stat_get(STAT_CHURCH_STAGE) != 0)
                return false;
            break;
        case SCHEDULE_COND_CHEN_STORE_BUILT:
            if (game_state->stat_get(STAT_CHEN_STORE_STAGE) >= DEVELOPMENT_BUILT)
                break;
            return false;
        case SCHEDULE_COND_CHEN_STORE_NOT_BUILT:
            if (game_state->stat_get(STAT_CHEN_STORE_STAGE) != 0)
                return false;
            break;
        case SCHEDULE_COND_DINER_BUILT:
            if (game_state->stat_get(STAT_DINER_STAGE) >= DEVELOPMENT_BUILT)
                break;
            return false;
        case SCHEDULE_COND_DINER_NOT_BUILT:
            if (game_state->stat_get(STAT_DINER_STAGE) != 0)
                return false;
            break;
        case SCHEDULE_COND_CAFE_BUILT:
            if (game_state->stat_get(STAT_CAFE_STAGE) >= DEVELOPMENT_BUILT)
                break;
            return false;
        case SCHEDULE_COND_CAFE_NOT_BUILT:
            if (game_state->stat_get(STAT_CAFE_STAGE) != 0)
                return false;
            break;
        case SCHEDULE_COND_MANSION_NOT_REMODELED:
            if (game_state->stat_get(STAT_MANSION_STAGE) > DEVELOPMENT_BUILT)
                return false;
            break;
        case SCHEDULE_COND_MANSION_REMODELED:
            if (game_state->stat_get(STAT_MANSION_STAGE) == DEVELOPMENT_REMODELED)
                break;
            return false;
        case SCHEDULE_COND_INN_NOT_REMODELED:
            if (game_state->stat_get(STAT_INN_STAGE) > DEVELOPMENT_BUILT)
                return false;
            break;
        case SCHEDULE_COND_INN_REMODELED:
            if (game_state->stat_get(STAT_INN_STAGE) == DEVELOPMENT_REMODELED)
                break;
            return false;
        case SCHEDULE_COND_HOTEL_NOT_REMODELED:
            if (game_state->stat_get(STAT_HOTEL_STAGE) > DEVELOPMENT_BUILT)
                return false;
            break;
        case SCHEDULE_COND_HOTEL_REMODELED:
            if (game_state->stat_get(STAT_HOTEL_STAGE) == DEVELOPMENT_REMODELED)
                break;
            return false;
        case SCHEDULE_COND_PIERRE_PRESENT:
            if (game_state->inhabitant_state_get(NPC_PIERRE) == INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_PIERRE_NOT_PRESENT:
            if (game_state->inhabitant_state_get(NPC_PIERRE) != INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_CHARLIE_PRESENT:
            if (game_state->inhabitant_state_get(NPC_CHARLIE) == INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_CHARLIE_NOT_PRESENT:
            if (game_state->inhabitant_state_get(NPC_CHARLIE) != INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_ELIZA_PRESENT:
            if (game_state->inhabitant_state_get(NPC_ELIZA) == INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_ELIZA_NOT_PRESENT:
            if (game_state->inhabitant_state_get(NPC_ELIZA) != INHABITANT_PRESENT)
                break;
            return false;
        case SCHEDULE_COND_EARL_MET:
            if (game_state->stat_get(STAT_EARL_MET) != 0)
                break;
            return false;
        case SCHEDULE_COND_EARL_NOT_MET:
            if (game_state->stat_get(STAT_EARL_MET) != 0)
                return false;
            break;
        case SCHEDULE_COND_NEIL_MET:
            if (game_state->stat_get(STAT_NEIL_MET) != 0)
                break;
            return false;
        case SCHEDULE_COND_NEIL_NOT_MET:
            if (game_state->stat_get(STAT_NEIL_MET) != 0)
                return false;
            break;
        case SCHEDULE_COND_BEN_MET:
            if (game_state->stat_get(STAT_BEN_MET) != 0)
                break;
            return false;
        case SCHEDULE_COND_BEN_NOT_MET:
            if (game_state->stat_get(STAT_BEN_MET) != 0)
                return false;
            break;
        case SCHEDULE_COND_MANFRED_MET:
            if (game_state->stat_get(STAT_MANFRED_MET) != 0)
                break;
            return false;
        case SCHEDULE_COND_MANFRED_NOT_MET:
            if (game_state->stat_get(STAT_MANFRED_MET) != 0)
                return false;
            break;
        case SCHEDULE_COND_MIRABELLE_SHOP_BUILT:
            if (game_state->stat_get(STAT_MIRABELLE_SHOP_STAGE) >= DEVELOPMENT_BUILT)
                break;
            return false;
        case SCHEDULE_COND_MIRABELLE_SHOP_NOT_BUILT:
            if (game_state->stat_get(STAT_MIRABELLE_SHOP_STAGE) != 0)
                return false;
            break;
        case SCHEDULE_COND_RIVAL_EVENT_1_NOT_SEEN:
            switch (id) {
            case NPC_ELLIOT:
            case NPC_JULIA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EVENT_1_SEEN) != 0)
                    return false;
                break;
            case NPC_VAUGHN:
            case NPC_SABRINA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EVENT_1_SEEN) !=
                    0)
                    return false;
                break;
            case NPC_DENNY:
            case NPC_LANNA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EVENT_1_SEEN) != 0)
                    return false;
                break;
            case NPC_PIERRE:
            case NPC_NATALIE:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EVENT_1_SEEN) !=
                    0)
                    return false;
                break;
            }
            break;
        case SCHEDULE_COND_RIVAL_EVENT_1_SEEN:
            switch (id) {
            case NPC_ELLIOT:
            case NPC_JULIA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EVENT_1_SEEN) == 0)
                    return false;
                break;
            case NPC_VAUGHN:
            case NPC_SABRINA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EVENT_1_SEEN) ==
                    0)
                    return false;
                break;
            case NPC_DENNY:
            case NPC_LANNA:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EVENT_1_SEEN) == 0)
                    return false;
                break;
            case NPC_PIERRE:
            case NPC_NATALIE:
                if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EVENT_1_SEEN) ==
                    0)
                    return false;
                break;
            }
            break;
        case SCHEDULE_COND_COOKING_FESTIVAL:
            if (festival_resolve(&date) == FESTIVAL_COOKING)
                break;
            return false;
        case SCHEDULE_COND_FISHING_CONTEST:
            if (festival_resolve(&date) == FESTIVAL_FISHING_CONTEST)
                break;
            return false;
        case SCHEDULE_COND_WADA_TOWER:
            if (game_state->stat_get(STAT_WADA_TOWER) != 0)
                break;
            return false;
        case SCHEDULE_COND_NOT_FRIEND_OF_WADA:
            if (game_state->stat_get(STAT_WADA_TOWER) == 1)
                return false;
            break;
        }
    }
    return true;
}
