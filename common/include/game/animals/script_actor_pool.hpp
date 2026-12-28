/* script_actor_pool.hpp: ScriptActorPool (script_actor_pool.cpp), the 16 animal actors a
 * field script places and drives, and its slot list. */
#ifndef IOH_SCRIPT_ACTOR_POOL_HPP
#define IOH_SCRIPT_ACTOR_POOL_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

#include "game/animals/slot_pool.hpp"

#define SCRIPT_ACTORS 16

class AnimalActorBase;
struct FieldObject;

/* Makes the actors ScriptActorPool::create puts in the pool: a new T, moving. */
template <class T> class ActorMaker
{
  public:
    T *make(int type, int x, int z) const; /* for ScriptIdleActor and ScriptActor */
};

/* The slots of the animal actors a field script is moving. */
class ScriptActorSlots : public FixedArray<ActorSlot>
{
  public:
    virtual bool empty() const
    {
        return false;
    }
    virtual ActorSlot *end()
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual const ActorSlot *end() const
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual ActorSlot *begin()
    {
        return entries;
    }
    virtual const ActorSlot *begin() const
    {
        return entries;
    }
    virtual u32 size() const
    {
        return ARRAY_COUNT(entries);
    }
    virtual ActorSlot &operator[](u32 i)
    {
        return entries[i];
    }
    virtual const ActorSlot &operator[](u32 i) const
    {
        return entries[i];
    }

    ActorSlot entries[SCRIPT_ACTORS];
};
IOH_CHECK_SIZE(ScriptActorSlots, 0x84);

/* The 16 animal actors a field script is moving (AnimalManager::script_actors). */
class ScriptActorPool : public PoolBase
{
  public:
    ScriptActorPool();
    virtual ~ScriptActorPool();
    int create_actor(int type, int x, int z);      /* a ScriptActor; its slot or -1 */
    int create_idle_actor(int type, int x, int z); /* a ScriptIdleActor */
    int adopt(AnimalActorBase *actor);             /* into the first free slot, moving */
    void despawn(int index);                       /* release slot `index`'s actor */
    void release_all();
    void release(int index); /* empty slot `index` */
    /* The script's commands on slot `index`'s actor (none when the slot is empty). */
    void set_type(int index, int type);
    void set_position(int index, int x, int z);
    void set_target_x(int index, int x, int step);
    void set_target_z(int index, int z, int step);
    void set_pose(int index, unsigned int pose);
    void set_facing(int index, unsigned int facing);
    void face_point(int index, FieldObject *target);
    void icon_show(int index, int icon, unsigned char endless);
    void icon_clear(int index);
    bool effect_alive(int index) const;
    bool step_pending(int index) const;
    int position_x(int index) const;
    int position_z(int index) const;
    int record_serial_get(int index) const;
    bool insert(AnimalActorBase *actor); /* into the first free slot */
    bool remove(AnimalActorBase *actor); /* stop its move, empty its slot */
    void clear();                        /* unused */
    template <class T> int create(ActorMaker<T> maker, int type, int x, int z);

    ScriptActorSlots slots;
};
IOH_CHECK_OFFSET(ScriptActorPool, slots, 0x04);
IOH_CHECK_SIZE(ScriptActorPool, 0x88);

#endif /* IOH_SCRIPT_ACTOR_POOL_HPP */
