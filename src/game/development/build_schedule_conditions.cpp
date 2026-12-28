/* build_schedule_conditions.cpp: the building schedule's condition lists. The BuildSchedule
 * (game/development/BuildSchedule.hpp, build.xbb) has 15 entries, each moving one building's stage
 * (0 none, 1 built, 2 remodeled; Gannon does every remodel). An entry has three lists of
 * conditions: the build list (a building not there yet) and two remodel lists, the third for the
 * Inn, the Hotel and the mansion, the second for every other remodel; build_conditions_hold,
 * remodel_conditions_hold and remodel_2_conditions_hold hold when every item of the list holds,
 * and condition_holds tests one item: a statistic chosen by its type, compared with
 * condition_compare by its operator against its value. */
#include "game/development/build_schedule_conditions.hpp"

#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/development/BuildSchedule.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Every item of the entry's build list holds. */
bool BuildSchedule::build_conditions_hold(int slot)
{
    BuildCondition *condition = entries[slot].list[BUILD_LIST_BUILD];
    int i = 0;

    for (; i < entries[slot].count[BUILD_LIST_BUILD]; i++) {
        if (!condition_holds(slot, condition))
            return false;
        condition++;
    }
    return true;
}

/* Every item of the entry's remodel list holds. */
bool BuildSchedule::remodel_conditions_hold(int slot)
{
    BuildCondition *condition;
    int i;

    condition = entries[slot].list[BUILD_LIST_REMODEL];

    for (i = 0; i < entries[slot].count[BUILD_LIST_REMODEL]; i++) {
        if (!condition_holds(slot, condition))
            return false;
        condition++;
    }
    return true;
}

/* Whether every condition of the entry's second remodel list holds. */
bool BuildSchedule::remodel_2_conditions_hold(int slot)
{
    BuildCondition *condition;
    int i;

    condition = entries[slot].list[BUILD_LIST_REMODEL_2];

    for (i = 0; i < entries[slot].count[BUILD_LIST_REMODEL_2]; i++) {
        if (!condition_holds(slot, condition))
            return false;
        condition++;
    }
    return true;
}

/* One condition (BuildConditionType). Four are fixed tests; the rest compare a statistic. `unused`
 * (the callers' slot) is not read. */
bool BuildSchedule::condition_holds(int unused, BuildCondition *condition)
{
    int i;
    GameState *game_state = GameState::s_instance;
    int count;

    switch (condition->type) {
    case BUILD_COND_NATHAN_FRIENDSHIP:
        return condition_compare(condition->op, game_state->inhabitant_friendship_get(NPC_NATHAN),
                                 condition->compare_value);
    case BUILD_COND_PIERRE_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_PIERRE),
                                 condition->compare_value);
    case BUILD_COND_REGIS_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_REGIS),
                                 condition->compare_value);
    case BUILD_COND_LANNA_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_LANNA),
                                 condition->compare_value);
    case BUILD_COND_GANNON_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_GANNON),
                                 condition->compare_value);
    case BUILD_COND_NATHAN_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_NATHAN),
                                 condition->compare_value);
    case BUILD_COND_LUKE_STATE:
        return condition_compare(condition->op, game_state->inhabitant_state_get(NPC_LUKE),
                                 condition->compare_value);
    case BUILD_COND_ELIZA_STAYED:
        return game_state->inhabitant_state_get(NPC_ELIZA) != INHABITANT_NOT_COME &&
               game_state->inhabitant_days_on_island_get(NPC_ELIZA) >= 1;
    case BUILD_COND_MARISA_SETTLED:
        return game_state->inhabitant_state_get(NPC_MARISA) == INHABITANT_PRESENT &&
               game_state->inhabitant_days_on_island_get(NPC_MARISA) >= MARISA_SETTLED_DAYS;
    case BUILD_COND_CHEN_GOLD_SPENT:
        return condition_compare(condition->op, game_state->stat_get(STAT_CHEN_GOLD_SPENT),
                                 condition->compare_value);
    case BUILD_COND_SHIPPING_TOTAL:
        return condition_compare(condition->op, game_state->shipping_total(),
                                 condition->compare_value);
    case BUILD_COND_KITCHEN_OWNED:
        return condition_compare(condition->op, game_state->stat_get(STAT_KITCHEN_OWNED),
                                 condition->compare_value);
    case BUILD_COND_INHABITANTS_COME:
        count = 0;
        /* Counts every record past INHABITANT_NOT_COME: the Harvest Sprites once met (NPC_NOE ..
         * NPC_MANFRED) and visitors who are away (INHABITANT_AWAY) count too. */
        for (i = NPC_NOE; i < NPC_HORSE; i++) {
            if (game_state->inhabitant_state_get(i) != INHABITANT_NOT_COME)
                count++;
        }
        return condition_compare(condition->op, count, condition->compare_value);
    case BUILD_COND_MINERS_ALL_COME:
        for (i = NPC_BRENT; i <= NPC_JAMES; i++) {
            if (game_state->inhabitant_state_get(i) == INHABITANT_NOT_COME)
                return false;
        }
        return true;
    case BUILD_COND_ANIMAL_TOOLS:
        return game_state->stat_get(STAT_BELL_BOUGHT) != 0 &&
               game_state->stat_get(STAT_BRUSH_BOUGHT) != 0 &&
               game_state->stat_get(STAT_MILKER_BOUGHT) != 0 &&
               game_state->stat_get(STAT_CLIPPER_BOUGHT) != 0;
    case BUILD_COND_DINER_ENTERED:
        return condition_compare(condition->op, game_state->stat_get(STAT_DINER_ENTERED),
                                 condition->compare_value);
    case BUILD_COND_CAFE_ENTERED:
        return condition_compare(condition->op, game_state->stat_get(STAT_CAFE_ENTERED),
                                 condition->compare_value);
    }
    /* BUILD_COND_NEVER: build.xbb gives it to every list that must never pass, since an empty list
     * passes. */
    return false;
}

/* Compare `value` with `compare_value` by `condition_op` (ConditionOp, unsigned); false for any
 * other operator. */
bool condition_compare(int condition_op, unsigned int value, unsigned int compare_value)
{
    switch (condition_op) {
    case CONDITION_EQ:
        return value == compare_value;
    case CONDITION_NE:
        return value != compare_value;
    case CONDITION_LT:
        return value < compare_value;
    case CONDITION_LE:
        return value <= compare_value;
    case CONDITION_GT:
        return value > compare_value;
    case CONDITION_GE:
        return value >= compare_value;
    default:
        return false;
    }
}
