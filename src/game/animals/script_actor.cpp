/* script_actor.cpp: the script-placed animal actor ScriptActor: an AnimalActorBase that starts its
 * scripted move at once (game/animals/script_actor.hpp). */
#include "game/animals/script_actor.hpp"

// --------------------
// FUNCTIONS
// --------------------

ScriptActor::ScriptActor(int type, int x, int z) : AnimalActorBase((AnimalType)type, x, z)
{
    move.activate();
}

ScriptActor::~ScriptActor()
{
}
