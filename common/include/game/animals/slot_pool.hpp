/* slot_pool.hpp: what the game's slot pools share (ScriptActorPool in script_actor_pool.hpp,
 * WildDogTargetPool in wild_dog_target_pool.hpp): the slot and the pools' common base. The
 * functors run over the slots are in slot_functors.hpp. */
#ifndef IOH_SLOT_POOL_HPP
#define IOH_SLOT_POOL_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

#include "game/animals/pool_base.hpp"

class AnimalActorBase;

/* One slot of a pool's fixed array: the object it holds, or none. */
template <class T> class Slot
{
  public:
    Slot() : object(0)
    {
    }
    virtual ~Slot()
    {
    }
    virtual void set(T *value)
    {
        object = value;
    }
    virtual void clear()
    {
        object = 0;
    }
    virtual bool has_value() const
    {
        return object != 0;
    }

    T *object;
};

/* The pools' slot. */
typedef Slot<AnimalActorBase> ActorSlot;

#endif /* IOH_SLOT_POOL_HPP */
