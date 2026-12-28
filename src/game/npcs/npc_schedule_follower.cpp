/* npc_schedule_follower.cpp: an inhabitant's walk behavior at its schedule point, the
 * NpcWalkBehavior NpcScheduleFollower. */
#include "game/npcs/npc_schedule_follower.hpp"

#include "common/facing.hpp"
#include "common/map_ids.hpp"
#include "common/msl_algorithm.hpp"

#include "game/field/Game.hpp"
#include "game/field/map3d.hpp"
#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/InhabitantManager.hpp"

#include "system/math/random.hpp"

// --------------------
// DATA
// --------------------

const s32 NpcScheduleFollower::wait_never = -1;
const s32 NpcScheduleFollower::wander_radius_outdoor = FX32_CONST(20);
const s32 NpcScheduleFollower::face_delay = 60;
const s32 NpcScheduleFollower::wander_radius_indoor = FX32_CONST(10);

// --------------------
// FUNCTIONS
// --------------------

NpcScheduleFollower::NpcScheduleFollower(Inhabitant *owner, ScheduleStep *step,
                                         NpcSchedulePoint *home, int wait)
    : NpcWalkBehavior(owner)
{
    this->home = *home;
    this->wait = wait;
    state = NPC_SCHEDULE_STANDING;
    timer = face_delay;
    schedule = *step;
    kind = NPC_WALK_SCHEDULE;
}

NpcScheduleFollower::~NpcScheduleFollower()
{
}

void NpcScheduleFollower::update()
{
    int frames_left;

    switch (state) {
    /* Once the wait runs out the inhabitant wanders for the rest of the step: wander_start() leaves
     * NPC_SCHEDULE_STANDING for good and picks a new step within wander_radius() of home on every
     * arrival. */
    case NPC_SCHEDULE_STANDING:
        frames_left = wait;
        if (frames_left != wait_never) {
            frames_left -= 1;
            wait = frames_left;
            if (frames_left <= 0)
                wander_start();
        }
        facing_restore_tick();
        break;
    case NPC_SCHEDULE_WANDERING:
        walk();
        break;
    }
}

bool NpcScheduleFollower::at_target()
{
    return false;
}

bool NpcScheduleFollower::can_be_touched()
{
    return !(owner->actor_flags & INHABITANT_ASLEEP);
}

/* wander_start's tries for a walk: the walker's facing, then the direction beside it (a random way
 * round). */
#define FOLLOWER_STEP_TRIES 2

void NpcScheduleFollower::wander_start()
{
    VecFx32 step;
    VecFx32 pos;
    bool counterclockwise;
    bool found;
    int distance;
    int frame_step;
    int max_step;
    int i;

    found = false;
    counterclockwise = rand_percent(50);
    state = NPC_SCHEDULE_WANDERING;
    for (i = 0; i < FOLLOWER_STEP_TRIES; i++) {
        frame_step = speed();
        max_step = speed();
        /* 5 to 10 steps long */
        distance = rand_range(frame_step * 5, max_step * 10);
        owner->step_vector(step_facing, distance, &pos, &step);
        if (is_in_wander_range(&pos)) {
            if (owner->path_clear(&pos, &step)) {
                if (!owner->step_blocked(&step)) {
                    found = true;
                    break;
                }
            }
        }
        if (counterclockwise) { /* down, right, up, left: counterclockwise on the screen */
            step_facing = (step_facing + FACINGS_PER_DIRECTION) % FACING_COUNT;
        } else {
            step_facing -= FACINGS_PER_DIRECTION;
            if (step_facing < 0)
                step_facing += FACING_COUNT;
        }
    }
    if (found) {
        distance = wander_radius();
        pos.x = std::min<s32>(pos.x, home.vec.x + distance);
        pos.x = std::max<s32>(pos.x, home.vec.x - distance);
        pos.z = std::min<s32>(pos.z, home.vec.z + distance);
        pos.z = std::max<s32>(pos.z, home.vec.z - distance);
        target_x = pos.x;
        target_y = pos.y;
        target_z = pos.z;
        owner->set_action_anim(NPC_ACTION_ANIM_WALK);
        owner->change_facing(step_facing);
    } else {
        VecFx32 *here = owner->pos();
        target_x = here->x;
        target_y = here->y;
        target_z = here->z;
    }
}

void NpcScheduleFollower::walk()
{
    VecFx32 pos;
    VecFx32 step;

    owner->step_vector(step_facing, speed(), &pos, &step);
    if (target_reached(&pos)) {
        owner->set_pos((VecFx32 *)&target_x);
        wander_start();
    } else if (owner->path_clear(&pos, &step)) {
        owner->set_pos(&pos);
        owner->change_facing(step_facing);
    } else {
        wander_start();
    }
}

int NpcScheduleFollower::wander_radius()
{
    if (InhabitantManager::instance()->field_scene()->map3d != 0) {
        return InhabitantManager::instance()->field_scene()->map3d->type <= MAP_AREA_LAST
                   ? wander_radius_outdoor
                   : wander_radius_indoor;
    }
    return 0;
}

bool NpcScheduleFollower::is_in_wander_range(VecFx32 *pos)
{
    int radius;
    bool hit;
    bool in_z;
    bool in_x;

    radius = wander_radius();
    hit = false;
    in_x = false;
    in_z = false;
    if (home.vec.x - radius <= pos->x && pos->x <= home.vec.x + radius)
        in_x = true;
    if (in_x && home.vec.z - radius <= pos->z)
        in_z = true;
    if (in_z && pos->z <= home.vec.z + radius)
        hit = true;
    return hit;
}

void NpcScheduleFollower::facing_restore_tick()
{
    if (schedule.facing == (s8)owner->facing)
        return;
    timer -= 1;
    if (timer > 0)
        return;
    owner->change_facing(schedule.facing);
    timer = face_delay;
}
