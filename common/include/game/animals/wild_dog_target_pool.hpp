/* wild_dog_target_pool.hpp: WildDogTargetPool (wild_dog_target_pool.cpp), up to 24 animals the wild
 * dog may go for; AnimalManager embeds it. */
#ifndef IOH_WILD_DOG_TARGET_POOL_HPP
#define IOH_WILD_DOG_TARGET_POOL_HPP

#include "common/fixed_list.hpp"
#include "common/types.h"

#include "game/animals/slot_pool.hpp"

class AnimalActorBase;

#define WILD_DOG_TARGETS 24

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

    FixedList<ActorSlot, WILD_DOG_TARGETS> slots;
};
IOH_CHECK_SIZE(WildDogTargetPool, 0xC8);

#endif /* IOH_WILD_DOG_TARGET_POOL_HPP */
