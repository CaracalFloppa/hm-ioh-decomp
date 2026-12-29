/* script_actor_pool.cpp: ScriptActorPool, the animal actors a field script places and drives
 * (AnimalManager::script_actors), and its slot list. */
#include "game/animals/script_actor_pool.hpp"

#include "common/object_manager.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/script_actor.hpp"
#include "game/animals/script_idle_actor.hpp"
#include "game/animals/slot_functors.hpp"

// --------------------
// FUNCTIONS
// --------------------

ScriptActorPool::ScriptActorPool()
{
}

ScriptActorPool::~ScriptActorPool()
{
}

int ScriptActorPool::create_actor(int type, int x, int z)
{
    return create(ActorMaker<ScriptActor>(), type, x, z);
}

int ScriptActorPool::create_idle_actor(int type, int x, int z)
{
    return create(ActorMaker<ScriptIdleActor>(), type, x, z);
}

int ScriptActorPool::adopt(AnimalActorBase *actor)
{
    const FixedList<ActorSlot, SCRIPT_ACTORS> &taken = slots;
    const Predicate<ActorSlot> &present = SlotPresent();
    if ((u32)count_if(taken.begin(), taken.end(), present) < slots.size()) {
        int i = 0;
        ActorSlot *slot = slots.begin();
        while (slot != slots.end() && slot->has_value()) {
            slot++;
            i++;
        }
        insert(actor);
        actor->move.activate();
        return i;
    }
    return -1;
}

void ScriptActorPool::despawn(int index)
{
    ObjectPool *pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    ObjectNode *head = (ObjectNode *)pool->live_head;
    AnimalActorBase *actor = slots[index].object;
    ObjectNode *node;

    for (node = head->next; node != (ObjectNode *)pool->live_head; node = node->next) {
        if (node == (ObjectNode *)actor) {
            remove(static_cast<AnimalActorBase *>(node));
            node->release = 1;
            return;
        }
    }
}

void ScriptActorPool::release_all()
{
    for (u32 i = 0; i < slots.size(); ++i)
        release(i);
}

void ScriptActorPool::release(int index)
{
    ActorSlot &slot = slots[index];
    if (slot.object == 0)
        return;
    remove(slot.object);
}

void ScriptActorPool::set_type(int index, int type)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor == 0)
        return;
    actor->move.set_type(type);
}

void ScriptActorPool::set_position(int index, int x, int z)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor == 0)
        return;
    actor->move.set_position(x, z);
}

void ScriptActorPool::set_target_x(int index, int x, int step)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor == 0)
        return;
    actor->move.set_target_x(x, step);
}

void ScriptActorPool::set_target_z(int index, int z, int step)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.set_target_z(z, step);
}

void ScriptActorPool::set_pose(int index, unsigned int pose)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.set_pose(pose);
}

void ScriptActorPool::set_facing(int index, unsigned int facing)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.set_facing(facing);
}

void ScriptActorPool::face_point(int index, FieldObject *target)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.face_point(target);
}

void ScriptActorPool::icon_show(int index, int icon, unsigned char endless)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.icon_show(icon, endless);
}

void ScriptActorPool::icon_clear(int index)
{
    AnimalActorBase *actor = slots[index].object;
    if (actor != 0)
        actor->move.icon_clear();
}

bool ScriptActorPool::effect_alive(int index) const
{
    AnimalActorBase *actor = slots[index].object;
    bool alive = false;
    if (actor != 0)
        alive = actor->move.effect_alive();
    return alive;
}

bool ScriptActorPool::step_pending(int index) const
{
    AnimalActorBase *actor = slots[index].object;
    bool pending = false;
    if (actor != 0)
        pending = actor->move.step_pending();
    return pending;
}

int ScriptActorPool::position_x(int index) const
{
    AnimalActorBase *actor = slots[index].object;
    int x = 0;
    if (actor != 0)
        x = actor->move.position_x();
    return x;
}

int ScriptActorPool::position_z(int index) const
{
    AnimalActorBase *actor = slots[index].object;
    int z = 0;
    if (actor != 0)
        z = actor->move.position_z();
    return z;
}

int ScriptActorPool::record_serial_get(int index) const
{
    AnimalActorBase *actor = slots[index].object;
    int serial = 0;
    if (actor != 0)
        serial = actor->move.record_serial_get();
    return serial;
}

bool ScriptActorPool::insert(AnimalActorBase *actor)
{
    SlotPresent present;
    ActorSlot *slot = find_if_not(slots.begin(), slots.end(), present);

    if (slot == slots.end())
        return false;
    slot->set(actor);
    return true;
}

bool ScriptActorPool::remove(AnimalActorBase *actor)
{
    ActorSlot *slot;
    ActorSlot *last;

    actor->move.deactivate();
    last = slots.end();
    slot = slots.begin();
    while (slot != last && slot->object != actor)
        ++slot;
    if (slot == slots.end())
        return false;
    slot->clear();
    return true;
}

void ScriptActorPool::clear()
{
    for_each(slots.begin(), slots.end(), SlotClear());
}

template <class T> T *ActorMaker<T>::make(int type, int x, int z) const
{
    T *actor = new T(type, x, z);
    actor->move.activate();
    return actor;
}

template <class T> int ScriptActorPool::create(ActorMaker<T> maker, int type, int x, int z)
{
    const FixedList<ActorSlot, SCRIPT_ACTORS> &taken = slots;
    const Predicate<ActorSlot> &present = SlotPresent();
    if ((u32)count_if(taken.begin(), taken.end(), present) < slots.size()) {
        int i = 0;
        ActorSlot *slot = slots.begin();
        while (slot != slots.end() && slot->has_value()) {
            slot++;
            i++;
        }
        insert(maker.make(type, x, z));
        return i;
    }
    return -1;
}
