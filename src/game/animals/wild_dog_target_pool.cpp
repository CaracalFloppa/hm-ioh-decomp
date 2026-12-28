/* wild_dog_target_pool.cpp: WildDogTargetPool, the animals the wild dog may go for
 * (AnimalManager::wild_dog_targets). */
#include "game/animals/wild_dog_target_pool.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/slot_functors.hpp"

#include "system/math/random.hpp"

// --------------------
// FUNCTIONS
// --------------------

WildDogTargetPool::WildDogTargetPool()
{
}

WildDogTargetPool::~WildDogTargetPool()
{
}

bool WildDogTargetPool::insert(AnimalActorBase *actor)
{
    SlotPresent present;
    ActorSlot *slot = find_if_not(slots.begin(), slots.end(), present);

    if (slot == slots.end())
        return false;
    slot->set(actor);
    return true;
}

bool WildDogTargetPool::remove(AnimalActorBase *actor)
{
    ActorSlot *slot;
    ActorSlot *last = slots.end();

    slot = slots.begin();
    while (slot != last && slot->object != actor)
        ++slot;
    if (slot == slots.end())
        return false;
    slot->clear();
    return true;
}

void WildDogTargetPool::clear()
{
    for_each(slots.begin(), slots.end(), SlotClear());
}

AnimalActorBase *WildDogTargetPool::random_actor()
{
    AnimalActorBase *healthy[WILD_DOG_TARGETS];
    AnimalActorBase *result = 0;
    ActorSlot *slot;
    int healthy_count = 0;

    for (slot = slots.begin(); slot != slots.end(); ++slot) {
        if (!slot->has_value())
            continue;
        AnimalActorBase *actor = slot->object;
        AnimalRecord *record = actor->record;
        if (record != 0 && record->condition == ANIMAL_HEALTHY) {
            healthy[healthy_count] = actor;
            healthy_count++;
        }
    }
    if (healthy_count != 0)
        result = healthy[rand_range(0, healthy_count - 1)];
    return result;
}

bool WildDogTargetPool::contains(AnimalActorBase *actor) const
{
    const ActorSlot *slot;
    const ActorSlot *last = slots.end();

    slot = slots.begin();
    while (slot != last && slot->object != actor)
        ++slot;
    return slot != slots.end();
}

int WildDogTargetPool::count() const
{
    return count_if(slots.begin(), slots.end(), SlotPresent());
}
