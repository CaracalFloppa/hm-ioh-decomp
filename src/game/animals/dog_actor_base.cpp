/* dog_actor_base.cpp: the chase base DogActorBase of the two dogs and its chase pause
 * (game/animals/dog_actor_base.hpp). */
#include "game/animals/dog_actor_base.hpp"

#include "game/animals/animal_actor.hpp"

// --------------------
// FUNCTIONS
// --------------------

DogActorBase::DogActorBase(AnimalRecord *animal)
    : AnimalActorBase(animal), chase_pause(this), approach(this), chase_target(0), hunting(0)
{
}

DogActorBase::DogActorBase(AnimalType type, int x, int z)
    : AnimalActorBase(type, x, z), chase_pause(this), approach(this), chase_target(0), hunting(0)
{
}

DogActorBase::~DogActorBase()
{
}

void DogActorBase::chase_target_set(AnimalActorBase *target)
{
    chase_target = target;
    approach.set_target(target);
    if (target == 0)
        return;
    chase_start();
}

void DogActorBase::chase_start()
{
    selector.select(BEHAVIOR_APPROACH, 0);
    hunting_set();
}

void DogActorBase::attack_target()
{
    pose.request(ANIMAL_POSE_ATTACK, facing, 60, 0);
    face_point(approach.destination_get());
    if (chase_target != 0)
        chase_target->hit(0, false);
    hunting_clear();
}

void DogActorBase::chase_missed()
{
    pose.request(ANIMAL_POSE_STAND, facing, 60, 0);
}

bool DogActorBase::target_reached()
{
    bool result = false;

    if (chase_target != 0) {
        if (target_in_range(this, chase_target, 1))
            result = true;
    }
    return result;
}

void DogActorBase::hunting_set()
{
    hunting = true;
}

void DogActorBase::hunting_clear()
{
    hunting = false;
}

DogChasePause::DogChasePause(DogActorBase *owner) : AnimalBehavior(owner)
{
}

DogChasePause::~DogChasePause()
{
}

void DogChasePause::start()
{
    if (dog()->target_reached())
        dog()->attack_target();
    else
        dog()->chase_missed();
}

void DogChasePause::update()
{
    if (!owner->pose.is_done())
        return;
    dog()->chase_start();
}

void DogChasePause::stop()
{
}

DogActorBase *DogChasePause::dog()
{
    return static_cast<DogActorBase *>(owner);
}
