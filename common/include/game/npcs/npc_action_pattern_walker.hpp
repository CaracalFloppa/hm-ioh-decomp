/* npc_action_pattern_walker.hpp: an inhabitant's walk through an action pattern, the
 * NpcWalkBehavior NpcActionPatternWalker (src/game/npcs/npc_action_pattern_walker.cpp). */
#ifndef IOH_NPC_ACTION_PATTERN_WALKER_HPP
#define IOH_NPC_ACTION_PATTERN_WALKER_HPP

#include "game/npcs/ActionPattern.hpp"
#include "game/npcs/npc_walk_behavior.hpp"

/* The behavior the inhabitant makes for a schedule step whose behavior names an action pattern
 * (NPC_BEHAVIOR_PATTERN_BASE). It runs the pattern's steps in a loop: walk to a point, wait, or
 * change pace (ActionPatternStep::kind). */
struct NpcActionPatternWalker : NpcWalkBehavior {
    NpcActionPatternWalker(Inhabitant *owner, int index);
    virtual ~NpcActionPatternWalker(); /* frees the steps */
    virtual void update();             /* apply_step when the step changed, then advance */
    virtual bool at_target();          /* 0 */
    virtual bool can_be_touched();     /* unless the owner is asleep */

    void apply_step(); /* start the current step: its target, wait or pace, and the facing */
    void advance();    /* one frame of the current step */
    void next();       /* the next step (wrapping) */
    void step();       /* one walking step toward the target; next on arrival */

    ActionPatternTable pattern; /* ActionPattern::load's table */
    s8 step_index;              /* the current step */
    bool step_pending;          /* the step needs applying */
    s32 wait_frames;            /* a wait step's frame countdown */
};
IOH_CHECK_OFFSET(NpcActionPatternWalker, pattern, 0x1C);
IOH_CHECK_OFFSET(NpcActionPatternWalker, step_index, 0x24);
IOH_CHECK_OFFSET(NpcActionPatternWalker, step_pending, 0x25);
IOH_CHECK_OFFSET(NpcActionPatternWalker, wait_frames, 0x28);
IOH_CHECK_SIZE(NpcActionPatternWalker, 0x2C);

#endif
