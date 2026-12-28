/* wild_dog_actor.cpp: the wild dog WildDogActor (game/animals/wild_dog_actor.hpp). */
#include "game/animals/wild_dog_actor.hpp"

#include "common/animal_types.hpp"
#include "common/facing.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/game_state/records_object.hpp"

#include "system/math/random.hpp"

// --------------------
// FUNCTIONS
// --------------------

WildDogActor::WildDogActor(int x, int z, int patience)
    : DogActorBase(ANIMAL_WILD_DOG, x, z), hit_behavior(this), patience(patience), leaving(0)
{
    selector.assign(BEHAVIOR_IDLE, &chase_pause);
    selector.assign(BEHAVIOR_HIT, &hit_behavior);
    selector.assign(BEHAVIOR_APPROACH, &approach);
    selector.select(BEHAVIOR_IDLE, 0);
    if (z < FX32_CONST(-110))
        set_facing(FACING_DOWN);
    else if (z > FX32_CONST(160))
        set_facing(FACING_UP);
}

WildDogActor::~WildDogActor()
{
    AnimalManager::instance()->wild_dog = 0;
}

void WildDogActor::approach_arrived()
{
    if (is_leaving()) {
        release = 1;
        return;
    }
    selector.select(BEHAVIOR_IDLE, 0);
}

bool WildDogActor::hit(int charged, bool by_tool)
{
    bool result = false;

    if (!is_leaving()) {
        selector.select(BEHAVIOR_HIT, 1);
        hunting_clear();
        ignore_doors = 0;
        patience_lose(by_tool ? WILD_DOG_TOOL_HIT : WILD_DOG_BARK_HIT);
        if (by_tool)
            RecordsObject::instance()->worker_of_the_week_add(1);
    }
    return result;
}

void WildDogActor::leave()
{
    patience = 0;
    leaving = true;
    approach.set_destination(AnimalManager::wild_dog_entrance_random());
    hunting_clear();
    chase_target_set(0);
}

void WildDogActor::chase_start()
{
    int frames;

    DogActorBase::chase_start();
    if (!is_leaving()) {
        frames = rand_range(3, 5) * FRAMES_PER_SECOND;
        hunting_set();
    } else {
        frames = POSE_FRAMES_ENDLESS;
        hunting_clear();
        chase_target_set(0);
    }
    approach.set_countdown(frames);
    ignore_doors = 1;
}

void WildDogActor::attack_target()
{
    DogActorBase::attack_target();
    patience_lose(WILD_DOG_BITE);
}

void WildDogActor::chase_missed()
{
    int frames = rand_range(1, 2) * FRAMES_PER_SECOND;

    pose.request(ANIMAL_POSE_STAND, facing, frames, 0);
}

void WildDogActor::patience_lose(int amount)
{
    int left = patience - amount;

    patience = left;
    if (left <= 0)
        leave();
}

bool WildDogActor::is_leaving()
{
    return leaving;
}

bool WildDogActor::target_reached()
{
    bool result = false;

    if (chase_target != 0 && target_in_range(this, chase_target, 1))
        result = true;
    return result;
}
