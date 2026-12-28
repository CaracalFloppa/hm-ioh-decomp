/* npc_goto.hpp: NpcGoto, an inhabitant's walk to a point (src/game/npcs/npc_goto.cpp). */
#ifndef IOH_NPC_GOTO_HPP
#define IOH_NPC_GOTO_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/npcs/npc_walk_behavior.hpp"

struct Inhabitant;

/* NpcGoto::state: update's dispatch. */
enum NpcGotoState {
    NPC_GOTO_IDLE,    /* not walking (reset) */
    NPC_GOTO_WALKING, /* start: a step a frame toward the target */
    NPC_GOTO_ARRIVED, /* arrive: the timer turns the owner to `facing` */
};

/* An actor's walk to a point (npc_goto.cpp). The inhabitant makes one and walks it with
 * start; arrive and reset end the walk. */
struct NpcGoto : NpcWalkBehavior {
    NpcGoto(Inhabitant *owner);
    virtual ~NpcGoto();
    virtual void update();         /* step while walking, timer once arrived */
    virtual bool at_target();      /* true when not walking, or standing on the target */
    virtual bool can_be_touched(); /* idle or walking: no; arrived: unless the owner is asleep */

    void start(VecFx32 *pos, s8 pace); /* walk to pos at the pace (NpcWalkBehavior::pace) */
    void reset();                      /* stop: idle */
    /* end the walk; keep the owner's present facing as the one to turn back to, and return it */
    int arrive();
    void step();                /* one step toward the target */
    void facing_restore_tick(); /* count down, then turn the owner to `facing` */

    s32 state;      /* an NpcGotoState */
    s16 timer;      /* facing_restore_tick's countdown, 60 updates (two seconds) */
    u8 kept_facing; /* written by Inhabitant::walk_to; never read */
    s8 facing;      /* the facing arrive kept, turned back to */
};
IOH_CHECK_OFFSET(NpcGoto, state, 0x1C);
IOH_CHECK_OFFSET(NpcGoto, timer, 0x20);
IOH_CHECK_OFFSET(NpcGoto, kept_facing, 0x22);
IOH_CHECK_OFFSET(NpcGoto, facing, 0x23);
IOH_CHECK_SIZE(NpcGoto, 0x24);

#endif
