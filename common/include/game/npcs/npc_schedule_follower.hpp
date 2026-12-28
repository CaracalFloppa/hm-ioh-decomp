/* npc_schedule_follower.hpp: an inhabitant's walk behavior at its schedule point, the
 * NpcWalkBehavior NpcScheduleFollower (src/game/npcs/npc_schedule_follower.cpp). */
#ifndef IOH_NPC_SCHEDULE_FOLLOWER_HPP
#define IOH_NPC_SCHEDULE_FOLLOWER_HPP

#include "game/npcs/Inhabitant.hpp"
#include "game/npcs/npc_walk_behavior.hpp"

/* The schedule point as a word array, so it copies as a block (PoseStep's case,
 * game/animals/animal_behavior.hpp). ScheduleStep is the same kind of union
 * (game/npcs/schedule.hpp). */
union NpcSchedulePoint {
    s32 v[3];
    VecFx32 vec;
};

/* NpcScheduleFollower::state. */
enum NpcFollowerState {
    NPC_SCHEDULE_STANDING,  /* waiting at its point, turned to the step's facing */
    NPC_SCHEDULE_WANDERING, /* walking to the point wander_start picked */
};

/* The behavior the inhabitant makes from a schedule step that stands (its behavior 0 or more,
 * NPC_BEHAVIOR_STILL or NPC_BEHAVIOR_NO_SHADOW). It stands at the step's point, turns back to the
 * step's facing, and when its wait runs out walks to a random point within wander_radius() of
 * home. */
struct NpcScheduleFollower : NpcWalkBehavior {
    NpcScheduleFollower(Inhabitant *owner, ScheduleStep *step, NpcSchedulePoint *home, int wait);
    virtual ~NpcScheduleFollower();
    virtual void
    update(); /* standing: wait, then wander_start, and facing_restore_tick; walking: walk */
    virtual bool at_target();      /* 0 */
    virtual bool can_be_touched(); /* unless the owner is asleep */

    void wander_start(); /* pick a random reachable point near home and walk to it */
    void walk();         /* one step toward the target; wander_start again on arrival or a block */
    int wander_radius(); /* how far from home it walks (by the map's type) */
    bool is_in_wander_range(VecFx32 *pos); /* pos (x, z) within wander_radius() of home */
    void facing_restore_tick();            /* count down, then turn the owner to schedule.facing */

    static const s32 wait_never; /* -1: a wait that never runs out */
    /* 20 world units: the outdoor maps (up to MAP_AREA_LAST) */
    static const s32 wander_radius_outdoor;
    static const s32 face_delay;           /* 60: facing_restore_tick's countdown, two seconds */
    static const s32 wander_radius_indoor; /* 10 world units: the other maps */

    NpcSchedulePoint home; /* the schedule point (the inhabitant's start) */
    s32 wait;              /* frames before wander_start (-1: never) */
    s32 state;             /* an NpcFollowerState: update's dispatch */
    s16 timer;             /* facing_restore_tick's countdown, 60 updates = two seconds */
    ScheduleStep schedule; /* the schedule step it was made from */
};
IOH_CHECK_OFFSET(NpcScheduleFollower, home, 0x1C);
IOH_CHECK_OFFSET(NpcScheduleFollower, wait, 0x28);
IOH_CHECK_OFFSET(NpcScheduleFollower, state, 0x2C);
IOH_CHECK_OFFSET(NpcScheduleFollower, timer, 0x30);
IOH_CHECK_OFFSET(NpcScheduleFollower, schedule, 0x34);
IOH_CHECK_SIZE(NpcScheduleFollower, 0x44);

#endif
