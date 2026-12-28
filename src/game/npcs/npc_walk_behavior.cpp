/* npc_walk_behavior.cpp: the walk behaviors' abstract base NpcWalkBehavior. */
#include "game/npcs/npc_walk_behavior.hpp"

#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/npcs/Inhabitant.hpp"

// --------------------
// FUNCTIONS
// --------------------

NpcWalkBehavior::NpcWalkBehavior(Inhabitant *owner)
    : owner(owner), kind(NPC_WALK_BASE), step_facing(0), pace(0), target_x(0), target_y(0),
      target_z(0)
{
}

NpcWalkBehavior::~NpcWalkBehavior()
{
}

/* The step length for the pace, three quarters for the children while toddlers, four fifths for the
 * old folk (NPC_SEAN..NPC_BEA) and the babies (NPC_EMMA..NPC_BROOK). */
int NpcWalkBehavior::speed()
{
    int pace;
    int step;
    int id;

    pace = this->pace;
    id = this->owner->id;
    switch (pace) {
    case NPC_PACE_NORMAL:
        step = FX32_CONST(0.25);
        break;
    case NPC_PACE_FAST:
        step = FX32_CONST(0.5);
        break;
    case NPC_PACE_SLOW:
        step = FX32_CONST(0.125);
        break;
    default:
        step = 0;
        break;
    }
    if (id == NPC_CHILD_A || id == NPC_CHILD_B) {
        if (GameState::instance()->stat_get(STAT_CHILD_STAGE) == CHILD_STAGE_TODDLER)
            step = step * 3 / 4;
    } else if (id >= NPC_SEAN && id <= NPC_BEA) {
        step = step * 4 / 5;
    } else if (id >= NPC_EMMA && id <= NPC_BROOK) {
        step = step * 4 / 5;
    }
    return step;
}

/* Whether a step to `pos` has reached the target along the step direction (a straight Facing); any
 * other direction counts as reached. */
bool NpcWalkBehavior::target_reached(VecFx32 *pos)
{
    switch (step_facing) {
    case FACING_DOWN:
        return target_z <= pos->z;
    case FACING_RIGHT:
        return target_x <= pos->x;
    case FACING_UP:
        return target_z >= pos->z;
    case FACING_LEFT:
        return target_x >= pos->x;
    }
    return true;
}

void NpcWalkBehavior::idle_pose()
{
    owner->set_action_anim(NPC_ACTION_ANIM_STOP);
    owner->anim_speed_set(NPC_ANIM_NORMAL);
}
