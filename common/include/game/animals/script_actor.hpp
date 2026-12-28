/* script_actor.hpp: the animal actors a field script creates (ScriptActorPool::create_actor /
 * create_idle_actor, script_actor_pool.cpp): AnimalActorBase with their own virtuals.
 * ScriptActor's file is script_actor.cpp; ScriptIdleActor has its own file and header
 * (script_idle_actor.cpp, game/animals/script_idle_actor.hpp). */
#ifndef IOH_SCRIPT_ACTOR_HPP
#define IOH_SCRIPT_ACTOR_HPP

#include "common/types.h"

#include "game/animals/animal_actor.hpp"

/* A script-placed actor: starts its scripted move when built. */
class ScriptActor : public AnimalActorBase
{
  public:
    ScriptActor(int type, int x, int z);
    virtual ~ScriptActor();
};
IOH_CHECK_SIZE(ScriptActor, 0xD8);

#endif /* IOH_SCRIPT_ACTOR_HPP */
