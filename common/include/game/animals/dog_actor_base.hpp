/* dog_actor_base.hpp: the chase base of DogActor and WildDogActor (their own files) and the pause
 * between its chase runs. */
#ifndef IOH_DOG_ACTOR_BASE_HPP
#define IOH_DOG_ACTOR_BASE_HPP

#include "common/animal_types.hpp"
#include "common/types.h"

#include "game/animals/animal_behavior.hpp"

class DogActorBase;
struct AnimalRecord;

/* The dog's BEHAVIOR_IDLE between chase runs: the approach behavior (BEHAVIOR_APPROACH) hands over
 * on arrival or when its countdown runs out; start() attacks a target in reach, else plays the
 * missed-chase pose; once that pose is done update() starts the next chase run. */
class DogChasePause : public AnimalBehavior
{
  public:
    DogChasePause(DogActorBase *owner);
    virtual ~DogChasePause();
    virtual void start();
    virtual void update();
    virtual void stop();

    DogActorBase *dog();
};
IOH_CHECK_SIZE(DogChasePause, 0x08);

/* The base of the two dogs, the player's DogActor and the night-time WildDogActor. Its selector
 * runs the chase pause in the idle slot and the approach behavior in the approach slot. A chase run
 * walks to chase_target (AnimalManager gives the wild dog an offered animal and the player's dog
 * the wild dog); in reach, attack_target() plays ANIMAL_POSE_ATTACK and calls the target's hit(0,
 * 0): the wild dog's bite (AnimalRecord::bite_penalty) or the dog's bark (WILD_DOG_BARK_HIT).
 * `hunting` is set while the dog wants a target (AnimalManager only picks one for a hunting dog).
 * One constructor takes an AnimalRecord, the other a type and a place (x, z). */
class DogActorBase : public AnimalActorBase
{
  public:
    DogActorBase(AnimalRecord *animal);
    DogActorBase(AnimalType type, int x, int z);
    virtual ~DogActorBase();
    virtual void chase_start(); /* BEHAVIOR_APPROACH */
    virtual void attack_target();
    virtual void chase_missed();
    virtual bool target_reached();

    void chase_target_set(AnimalActorBase *target);
    void hunting_set();
    void hunting_clear();

    DogChasePause chase_pause;
    AnimalApproachBehavior approach; /* walks to chase_target, else to its destination */
    AnimalActorBase *chase_target;   /* the animal it runs at (animal_manager.cpp) */
    bool hunting;
};
IOH_CHECK_OFFSET(DogActorBase, chase_pause, 0xD8);
IOH_CHECK_OFFSET(DogActorBase, approach, 0xE0);
IOH_CHECK_OFFSET(DogActorBase, chase_target, 0xFC);
IOH_CHECK_OFFSET(DogActorBase, hunting, 0x100);
IOH_CHECK_SIZE(DogActorBase, 0x104);

#endif /* IOH_DOG_ACTOR_BASE_HPP */
