/* script_idle_actor.cpp: ScriptIdleActor, the animal actor a script places that runs the idle
 * behavior (game/animals/script_idle_actor.hpp). */
#include "game/animals/script_idle_actor.hpp"

#include "game/animals/animal_behavior.hpp"

// --------------------
// FUNCTIONS
// --------------------

ScriptIdleActor::ScriptIdleActor(int type, int x, int z)
    : AnimalActorBase((AnimalType)type, x, z), idle(this)
{
    selector.assign(BEHAVIOR_IDLE, &idle);
    selector.select(BEHAVIOR_IDLE, 0);
}

ScriptIdleActor::~ScriptIdleActor()
{
}

bool ScriptIdleActor::action_handler()
{
    call_play();
    return false;
}
