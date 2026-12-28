/* npc_action_pattern_walker.cpp: an inhabitant's walk through an action pattern, the
 * NpcWalkBehavior NpcActionPatternWalker. */
#include "game/npcs/npc_action_pattern_walker.hpp"

#include "game/npcs/ActionPattern.hpp"
#include "game/npcs/Inhabitant.hpp"

// --------------------
// FUNCTIONS
// --------------------

NpcActionPatternWalker::NpcActionPatternWalker(Inhabitant *owner, int index)
    : NpcWalkBehavior(owner)
{
    step_index = 0;
    step_pending = true;
    wait_frames = 0;
    kind = NPC_WALK_PATTERN;
    {
        ActionPattern loader;
        loader.load(index, &pattern);
    }
}

NpcActionPatternWalker::~NpcActionPatternWalker()
{
    delete[] pattern.steps;
}

void NpcActionPatternWalker::update()
{
    if (step_pending)
        apply_step();
    advance();
}

bool NpcActionPatternWalker::at_target()
{
    return false;
}

bool NpcActionPatternWalker::can_be_touched()
{
    return !(owner->actor_flags & INHABITANT_ASLEEP);
}

void NpcActionPatternWalker::apply_step()
{
    ActionPatternStep *current = &pattern.steps[step_index];

    switch (current->kind) {
    case ACTION_STEP_WALK: {
        int z;
        int x;

        /* Integer divisions, as in the schedule: a pattern step's target drops its tenths
         * (toward zero). */
        z = FX_F32_TO_FX32(current->z / 10);
        x = FX_F32_TO_FX32(current->x / 10);
        target_x = x;
        target_y = 0;
        target_z = z;
        step_facing = current->facing;
        owner->set_action_anim(NPC_ACTION_ANIM_WALK);
        break;
    }
    case ACTION_STEP_WAIT:
        wait_frames = current->param;
        idle_pose();
        break;
    case ACTION_STEP_PACE:
        pace = current->param;
        break;
    }
    owner->change_facing(current->facing);
    step_pending = false;
}

void NpcActionPatternWalker::advance()
{
    ActionPatternStep *current = &pattern.steps[step_index];

    owner->change_facing(current->facing);
    switch (current->kind) {
    case ACTION_STEP_WALK:
        owner->set_action_anim(NPC_ACTION_ANIM_WALK);
        step();
        break;
    case ACTION_STEP_WAIT:
        if (--wait_frames < 0)
            next();
        break;
    case ACTION_STEP_PACE:
        next();
        break;
    }
}

void NpcActionPatternWalker::next()
{
    step_index = (step_index + 1) % pattern.count;
    step_pending = true;
}

void NpcActionPatternWalker::step()
{
    VecFx32 next_pos;
    VecFx32 step;
    int distance;

    distance = speed();
    owner->step_vector(step_facing, distance, &next_pos, &step);
    if (!owner->path_clear(&next_pos, &step))
        return;
    if (target_reached(&next_pos)) {
        next_pos.x = target_x;
        next_pos.y = target_y;
        next_pos.z = target_z;
        idle_pose();
        next();
    }
    owner->set_pos(&next_pos);
}
