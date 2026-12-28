/* npc_walk_behavior.hpp: an inhabitant's walk behaviors: the abstract base NpcWalkBehavior
 * (src/game/npcs/npc_walk_behavior.cpp). The inhabitant owns one through Inhabitant::walk. */
#ifndef IOH_NPC_WALK_BEHAVIOR_HPP
#define IOH_NPC_WALK_BEHAVIOR_HPP

#include "common/fx.hpp"
#include "common/types.h"

struct Inhabitant;

/* A walk's pace (NpcWalkBehavior::pace, the pace NpcGoto::start takes): speed()'s step per pace. */
enum NpcPace {
    NPC_PACE_SLOW = -1,  /* an eighth of a world unit a step */
    NPC_PACE_NORMAL = 0, /* a quarter */
    NPC_PACE_FAST = 1,   /* half a unit */
};

/* NpcWalkBehavior::kind: which walk it is (each subclass's constructor sets it; nothing reads it
 * back). */
enum NpcWalkKind {
    NPC_WALK_BASE = -1,    /* NpcWalkBehavior's own constructor */
    NPC_WALK_SCHEDULE = 0, /* NpcScheduleFollower */
    NPC_WALK_PATTERN = 1,  /* NpcActionPatternWalker */
    NPC_WALK_GOTO = 2,     /* NpcGoto */
};

/* The abstract base of the walk to a point (NpcGoto), the schedule follower
 * (NpcScheduleFollower, game/npcs/npc_schedule_follower.hpp) and the action pattern walker
 * (NpcActionPatternWalker, game/npcs/npc_action_pattern_walker.hpp). The destructor is pure, as
 * are update, at_target and can_be_touched. */
struct NpcWalkBehavior {
    NpcWalkBehavior(Inhabitant *owner);
    virtual ~NpcWalkBehavior() = 0;
    virtual void update() = 0;
    /* standing on the target, or not walking (NpcGoto; the other two always answer false) */
    virtual bool at_target() = 0;
    virtual bool can_be_touched() = 0; /* whether a touch may start a talk with the owner */

    int speed();                       /* the step length for the pace */
    bool target_reached(VecFx32 *pos); /* whether a step to pos passes the target */
    void idle_pose();                  /* put the owner back in its idle pose */

    Inhabitant *owner; /* the inhabitant the behavior moves */
    s32 kind;          /* an NpcWalkKind */
    s8 step_facing;    /* the step direction: a straight Facing (Inhabitant::step_vector) */
    s8 pace;           /* an NpcPace: speed()'s step */
    s32 target_x;      /* the target point the step walks to */
    s32 target_y;
    s32 target_z;
};
IOH_CHECK_OFFSET(NpcWalkBehavior, owner, 0x04);
IOH_CHECK_OFFSET(NpcWalkBehavior, kind, 0x08);
IOH_CHECK_OFFSET(NpcWalkBehavior, step_facing, 0x0C);
IOH_CHECK_OFFSET(NpcWalkBehavior, pace, 0x0D);
IOH_CHECK_OFFSET(NpcWalkBehavior, target_x, 0x10);
IOH_CHECK_OFFSET(NpcWalkBehavior, target_y, 0x14);
IOH_CHECK_OFFSET(NpcWalkBehavior, target_z, 0x18);
IOH_CHECK_SIZE(NpcWalkBehavior, 0x1C);

#endif
