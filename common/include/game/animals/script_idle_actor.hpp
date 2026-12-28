/* script_idle_actor.hpp: ScriptIdleActor of src/game/animals/script_idle_actor.cpp. */
#ifndef IOH_SCRIPT_IDLE_ACTOR_HPP
#define IOH_SCRIPT_IDLE_ACTOR_HPP

#include "common/types.h"

#include "game/animals/animal_actor.hpp"

/* An animal actor a field script places (ScriptActorPool::create_idle_actor), and the Forest's dog,
 * which AnimalManager places; once released (SCRIPT_CMD_ACTOR_RELEASE) it idles by itself. Its
 * action handler only plays the happy call. */
class ScriptIdleActor : public AnimalActorBase
{
  public:
    ScriptIdleActor(int type, int x, int z);
    virtual ~ScriptIdleActor();
    virtual bool action_handler(); /* the happy call; false */

    AnimalIdleBehavior idle; /* BEHAVIOR_IDLE */
};
IOH_CHECK_SIZE(ScriptIdleActor, 0xE4);

#endif
