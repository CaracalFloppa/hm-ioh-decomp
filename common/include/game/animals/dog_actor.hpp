/* dog_actor.hpp: The dog's actor. */
#ifndef IOH_DOG_ACTOR_HPP
#define IOH_DOG_ACTOR_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/animals/animal_behavior.hpp"
#include "game/animals/dog_actor_base.hpp"

struct AnimalRecord;

/* DogActor::selector_mode_set's modes: which behavior runs as BEHAVIOR_IDLE. */
enum DogSelectorMode {
    DOG_SELECTOR_IDLE,  /* the idle behavior */
    DOG_SELECTOR_CHASE, /* the chase pause (chase_pause, chase_start) */
};

/* The dog's actor: AnimalManager::spawn_actor builds it for the ANIMAL_DOG record (every other type
 * gets an AnimalActor) and keeps it in AnimalManager::dog; the destructor clears that. It registers
 * four behaviors with its selector: idle, hit, follow, and the base's approach (bell_answer aims it
 * at the player). AnimalActorBase names the virtuals. */
class DogActor : public DogActorBase
{
  public:
    DogActor(AnimalRecord *animal);
    virtual ~DogActor();
    virtual bool action_handler();
    virtual bool medicine();    /* action EVENT_ANIMAL_MEDICINE */
    virtual bool bell_answer(); /* the bell: approach the player */
    virtual void approach_arrived();
    virtual bool hit(int charged,
                     bool by_tool); /* costs friendship points: a tool hit 10, a bite 2 */
    virtual bool can_be_pushed();
    virtual bool is_not_held();
    virtual int walk_step(const VecFx32 *step, AnimalPoseId new_pose); /* follow along `step` */
    virtual void let_go(bool canceled);
    virtual void chase_start();  /* a 3-5 s chase run */
    virtual void chase_missed(); /* ANIMAL_POSE_EAT, the bark, for 2-3 s */
    virtual bool target_reached();

    void selector_mode_set(DogSelectorMode mode); /* BEHAVIOR_IDLE = a DogSelectorMode's behavior */

    AnimalIdleBehavior idle;        /* BEHAVIOR_IDLE */
    AnimalHitBehavior hit_behavior; /* BEHAVIOR_HIT */
    AnimalFollowBehavior follow;    /* BEHAVIOR_FOLLOW */
    u8 answering_bell;              /* the bell called it: it is on its way to the player */
};
IOH_CHECK_OFFSET(DogActor, idle, 0x104);
IOH_CHECK_OFFSET(DogActor, hit_behavior, 0x110);
IOH_CHECK_OFFSET(DogActor, follow, 0x120);
IOH_CHECK_OFFSET(DogActor, answering_bell, 0x12C);
IOH_CHECK_SIZE(DogActor, 0x130);

#endif /* IOH_DOG_ACTOR_HPP */
