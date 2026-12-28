/* wild_dog_target_pool.hpp: WildDogTargetPool (wild_dog_target_pool.cpp), up to 24 animals the wild
 * dog may go for; AnimalManager embeds it. */
#ifndef IOH_WILD_DOG_TARGET_POOL_HPP
#define IOH_WILD_DOG_TARGET_POOL_HPP

#include "common/types.h"

#include "game/animals/slot_pool.hpp"

class AnimalActorBase;

#define WILD_DOG_TARGETS 24

/* The pool's slots. */
class WildDogTargetSlots : public FixedArray<ActorSlot>
{
  public:
    virtual ActorSlot *begin()
    {
        return entries;
    }
    virtual const ActorSlot *begin() const
    {
        return entries;
    }
    virtual ActorSlot *end()
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual const ActorSlot *end() const
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual bool empty() const
    {
        return false;
    }
    virtual ActorSlot &operator[](u32 i)
    {
        return entries[i];
    }
    virtual const ActorSlot &operator[](u32 i) const
    {
        return entries[i];
    }
    virtual u32 size() const
    {
        return ARRAY_COUNT(entries);
    }

    ActorSlot entries[WILD_DOG_TARGETS];
};
IOH_CHECK_SIZE(WildDogTargetSlots, 0xC4);

/* The animals the wild dog may go for: the healthy barn and coop animals on the map. */
class WildDogTargetPool : public PoolBase
{
  public:
    WildDogTargetPool();
    virtual ~WildDogTargetPool();
    bool insert(AnimalActorBase *actor); /* into the first free slot */
    bool remove(AnimalActorBase *actor);
    void clear();
    AnimalActorBase *random_actor(); /* one whose record is in good condition */
    bool contains(AnimalActorBase *actor) const;
    /* A target that is no longer in the pool (a null target is never dropped). */
    bool dropped(AnimalActorBase *actor) const
    {
        return actor != 0 && !contains(actor);
    }
    int count() const;

    WildDogTargetSlots slots;
};
IOH_CHECK_SIZE(WildDogTargetPool, 0xC8);

#endif /* IOH_WILD_DOG_TARGET_POOL_HPP */
