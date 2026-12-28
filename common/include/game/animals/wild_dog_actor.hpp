/* wild_dog_actor.hpp: The wild dog that visits the Ranch at night. */
#ifndef IOH_WILD_DOG_ACTOR_HPP
#define IOH_WILD_DOG_ACTOR_HPP

#include "common/types.h"

#include "game/animals/animal_behavior.hpp"
#include "game/animals/dog_actor_base.hpp"

/* The wild dog's night (AnimalManager::wild_dog_night_update): rolled once at WILD_DOG_HOUR_COME (a
 * WILD_DOG_PERCENT chance in fair weather); from midnight to WILD_DOG_HOUR_GONE a hunting dog is
 * sent away. */
#define WILD_DOG_HOUR_COME 20
#define WILD_DOG_HOUR_GONE 6
#define WILD_DOG_PERCENT 25
/* WildDogActor::patience: full when the dog comes, less for each hit (a tool's, the player's dog's
 * bark) and for each bite; the dog leaves at 0. */
#define WILD_DOG_PATIENCE_FULL 100
#define WILD_DOG_TOOL_HIT 25
#define WILD_DOG_BARK_HIT 20
#define WILD_DOG_BITE 5

/* The wild dog. It comes to the Ranch at night (AnimalManager::wild_dog_night_update), bites the
 * animals it reaches, and leaves when its patience runs out: a tool hit, the dog's bark and each
 * bite cost it some. */
class WildDogActor : public DogActorBase
{
  public:
    WildDogActor(int x, int z, int patience);
    virtual ~WildDogActor();
    virtual void approach_arrived();
    virtual bool hit(int charged, bool by_tool);
    virtual void chase_start();
    virtual void attack_target(); /* the bite */
    virtual void chase_missed();
    virtual bool target_reached();

    void leave();                   /* off to one of the entrances, out of patience */
    void patience_lose(int amount); /* WILD_DOG_TOOL_HIT, _BARK_HIT, _BITE */
    bool is_leaving();

    AnimalHitBehavior hit_behavior; /* BEHAVIOR_HIT */
    s32 patience;                   /* WILD_DOG_PATIENCE_FULL; at 0 it leaves */
    bool leaving;                   /* it is on its way out */
};
IOH_CHECK_OFFSET(WildDogActor, hit_behavior, 0x104);
IOH_CHECK_OFFSET(WildDogActor, patience, 0x114);
IOH_CHECK_OFFSET(WildDogActor, leaving, 0x118);
IOH_CHECK_SIZE(WildDogActor, 0x11C);

#endif /* IOH_WILD_DOG_ACTOR_HPP */
