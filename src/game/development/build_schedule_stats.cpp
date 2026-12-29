/* build_schedule_stats.cpp: the building schedule's game stats: BuildSchedule::update_stats and
 * list_for_stage (game/development/BuildSchedule.hpp declares them). */
#include "common/game_stat_ids.hpp"

#include "game/development/BuildSchedule.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// DATA
// --------------------

/* Per slot, the value update_stats stores when the list list_for_stage picks holds (a
 * DevelopmentStage, or 1 for a *_BUILT stat; -1: none). Only the mansion's and Pierre's and Lanna's
 * houses' build-list values are ever read: list_for_stage gives no list to the other buildings
 * before stage 1. */
static const s8 entry_stat_values[BUILD_SLOT_COUNT][BUILD_LIST_COUNT] = {
    /* BUILD_SLOT_CHURCH */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_UNUSED_1 */ {-1, -1, -1},
    /* BUILD_SLOT_INN */ {DEVELOPMENT_BUILT, -1, DEVELOPMENT_REMODELED},
    /* BUILD_SLOT_CHEN_STORE */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_TARO_HOUSE */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_GANNON_SHOP */ {DEVELOPMENT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_MIRABELLE_SHOP */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_MANSION */ {DEVELOPMENT_BUILT, -1, DEVELOPMENT_REMODELED},
    /* BUILD_SLOT_PIERRE_HOUSE */ {DEVELOPMENT_BUILT, -1, -1},
    /* BUILD_SLOT_LANNA_HOUSE */ {DEVELOPMENT_BUILT, -1, -1},
    /* BUILD_SLOT_DINER */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_CAFE */ {DEVELOPMENT_NOT_BUILT, DEVELOPMENT_REMODELED, -1},
    /* BUILD_SLOT_HOTEL */ {DEVELOPMENT_BUILT, -1, DEVELOPMENT_REMODELED},
    /* BUILD_SLOT_DENNY_HOUSE */ {DEVELOPMENT_BUILT, -1, -1},
    /* BUILD_SLOT_UNUSED_14 */ {-1, -1, -1},
};

/* Per slot, the game stat update_stats sets (-1: none). */
static const s32 entry_stat_ids[BUILD_SLOT_COUNT] = {
    /* BUILD_SLOT_CHURCH */ STAT_CHURCH_STAGE,
    /* BUILD_SLOT_UNUSED_1 */ -1,
    /* BUILD_SLOT_INN */ STAT_INN_STAGE,
    /* BUILD_SLOT_CHEN_STORE */ STAT_CHEN_STORE_STAGE,
    /* BUILD_SLOT_TARO_HOUSE */ STAT_TARO_HOUSE_STAGE,
    /* BUILD_SLOT_GANNON_SHOP */ STAT_GANNON_SHOP_STAGE,
    /* BUILD_SLOT_MIRABELLE_SHOP */ STAT_MIRABELLE_SHOP_STAGE,
    /* BUILD_SLOT_MANSION */ STAT_MANSION_STAGE,
    /* BUILD_SLOT_PIERRE_HOUSE */ STAT_PIERRE_HOUSE_BUILT,
    /* BUILD_SLOT_LANNA_HOUSE */ STAT_LANNA_HOUSE_BUILT,
    /* BUILD_SLOT_DINER */ STAT_DINER_STAGE,
    /* BUILD_SLOT_CAFE */ STAT_CAFE_STAGE,
    /* BUILD_SLOT_HOTEL */ STAT_HOTEL_STAGE,
    /* BUILD_SLOT_DENNY_HOUSE */ STAT_DENNY_HOUSE_BUILT,
    /* BUILD_SLOT_UNUSED_14 */ -1,
};

// --------------------
// FUNCTIONS
// --------------------

/* Set the game stat of each of the 15 entries whose condition list for its stage holds. */
void BuildSchedule::update_stats()
{
    int i;

    for (i = 0; i < BUILD_SLOT_COUNT; i++) {
        switch (list_for_stage(i)) {
        case BUILD_LIST_NONE:
            break;
        case BUILD_LIST_BUILD:
            if (build_conditions_hold(i))
                GameState::instance()->stat_set(entry_stat_ids[i],
                                                entry_stat_values[i][BUILD_LIST_BUILD]);
            break;
        case BUILD_LIST_REMODEL:
            if (remodel_conditions_hold(i))
                GameState::instance()->stat_set(entry_stat_ids[i],
                                                entry_stat_values[i][BUILD_LIST_REMODEL]);
            break;
        case BUILD_LIST_REMODEL_2:
            if (remodel_2_conditions_hold(i))
                GameState::instance()->stat_set(entry_stat_ids[i],
                                                entry_stat_values[i][BUILD_LIST_REMODEL_2]);
            break;
        }
    }
}

/* Which condition list decides an entry at the building's DevelopmentStage, BUILD_LIST_NONE for
 * none (an entry without a stat, or a stage with nothing to do). The cases are nearly equal: the
 * buildings differ only in which stages have a list. */
BuildScheduleList BuildSchedule::list_for_stage(int slot)
{
    s32 stage;

    if (entry_stat_ids[slot] == -1)
        return BUILD_LIST_NONE;
    stage = GameState::instance()->stat_get(entry_stat_ids[slot]);
    switch (slot) {
    case BUILD_SLOT_CHURCH:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_UNUSED_1:
        return BUILD_LIST_NONE;
    case BUILD_SLOT_INN:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL_2;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_CHEN_STORE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_TARO_HOUSE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_GANNON_SHOP:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_MIRABELLE_SHOP:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_MANSION:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_BUILD;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL_2;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_PIERRE_HOUSE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_BUILD;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_LANNA_HOUSE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_BUILD;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_DINER:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_CAFE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_HOTEL:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_REMODEL_2;
        case DEVELOPMENT_REMODELED:
            return BUILD_LIST_NONE;
        }
        break;
    /* No list in either stage: this entry never sets STAT_DENNY_HOUSE_BUILT, and its build.xbb
     * lists are never read. */
    case BUILD_SLOT_DENNY_HOUSE:
        switch (stage) {
        case DEVELOPMENT_NOT_BUILT:
            return BUILD_LIST_NONE;
        case DEVELOPMENT_BUILT:
            return BUILD_LIST_NONE;
        }
        break;
    case BUILD_SLOT_UNUSED_14:
        return BUILD_LIST_NONE;
    }
    return BUILD_LIST_NONE;
}
