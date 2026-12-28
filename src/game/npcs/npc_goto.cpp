/* npc_goto.cpp: an inhabitant's walk to a point, the NpcWalkBehavior NpcGoto. */
#include "game/npcs/npc_goto.hpp"

#include "common/facing.hpp"

#include "game/npcs/Inhabitant.hpp"

// --------------------
// CONSTANTS
// --------------------

#define GOTO_FACE_DELAY 60 /* updates before the owner turns back: two seconds */

// --------------------
// FUNCTIONS
// --------------------

NpcGoto::NpcGoto(Inhabitant *owner) : NpcWalkBehavior(owner)
{
    state = NPC_GOTO_IDLE;
    timer = GOTO_FACE_DELAY;
    kept_facing = 0;
    facing = 0;
    kind = NPC_WALK_GOTO;
}

NpcGoto::~NpcGoto()
{
}

void NpcGoto::update()
{
    switch (state) {
    case NPC_GOTO_IDLE:
        break;
    case NPC_GOTO_WALKING:
        step();
        break;
    case NPC_GOTO_ARRIVED:
        facing_restore_tick();
        break;
    }
}

bool NpcGoto::at_target()
{
    if (state == NPC_GOTO_WALKING)
        return target_x == owner->pos()->x && target_y == owner->pos()->y &&
               target_z == owner->pos()->z;
    return true;
}

bool NpcGoto::can_be_touched()
{
    if (state == NPC_GOTO_IDLE)
        return false;
    if (state == NPC_GOTO_WALKING)
        return false;
    return !(owner->actor_flags & INHABITANT_ASLEEP);
}

void NpcGoto::start(VecFx32 *pos, s8 pace)
{
    VecFx32 *here;

    state = NPC_GOTO_WALKING;
    target_x = pos->x;
    target_y = pos->y;
    target_z = pos->z;
    this->pace = pace;
    if (owner->pos()->x < pos->x) {
        step_facing = FACING_RIGHT;
    } else if (owner->pos()->x > pos->x) {
        step_facing = FACING_LEFT;
    } else if (owner->pos()->z < pos->z) {
        step_facing = FACING_DOWN;
    } else if (owner->pos()->z > pos->z) {
        step_facing = FACING_UP;
    } else {
        reset();
        return;
    }
    owner->set_action_anim(NPC_ACTION_ANIM_WALK);
    owner->anim_speed_set(this->pace);
}

void NpcGoto::reset()
{
    state = NPC_GOTO_IDLE;
    idle_pose();
}

int NpcGoto::arrive()
{
    int final_facing;

    state = NPC_GOTO_ARRIVED;
    idle_pose();
    final_facing = owner->facing;
    facing = final_facing;
    return final_facing;
}

void NpcGoto::step()
{
    VecFx32 next_pos;
    VecFx32 step;
    int distance;

    if (at_target())
        return;
    distance = speed();
    owner->step_vector(step_facing, distance, &next_pos, &step);
    if (target_reached(&next_pos)) {
        next_pos.x = target_x;
        next_pos.y = target_y;
        next_pos.z = target_z;
        idle_pose();
    }
    owner->set_pos(&next_pos);
}

void NpcGoto::facing_restore_tick()
{
    if (facing != (s8)owner->facing) {
        if (--timer <= 0) {
            owner->change_facing(facing);
            timer = GOTO_FACE_DELAY;
        }
    }
}
