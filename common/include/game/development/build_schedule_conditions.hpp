/* build_schedule_conditions.hpp: the building schedule's condition lists. Its BuildSchedule
 * members (the three list tests and one item's test) are declared in
 * game/development/BuildSchedule.hpp; this declares the comparison AppearData.cpp shares. */
#ifndef IOH_BUILD_SCHEDULE_CONDITIONS_HPP
#define IOH_BUILD_SCHEDULE_CONDITIONS_HPP

#include "game/development/BuildSchedule.hpp"

/* condition_compare's operators (BuildCondition::op, AppearData's conditions): `value` op
 * `compare_value`, unsigned. */
enum ConditionOp {
    CONDITION_EQ,
    CONDITION_NE,
    CONDITION_LT,
    CONDITION_LE,
    CONDITION_GT,
    CONDITION_GE,
};

bool condition_compare(int condition_op, unsigned int value, unsigned int compare_value);

#endif
