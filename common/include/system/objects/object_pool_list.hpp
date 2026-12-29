/* object_pool_list.hpp: ObjectPoolList (object_pool_list.cpp), the object pools a scene owns and
 * drives each frame, with its ObjectPoolEntry. */
#ifndef IOH_OBJECT_POOL_LIST_HPP
#define IOH_OBJECT_POOL_LIST_HPP

#include "common/heap_array.hpp"
#include "common/types.h"

#include "system/objects/object_node.hpp"

/* One pool's shape, a row of ObjectPoolList::assign's table. */
struct ObjectPoolShape {
    int block_size; /* the largest object the pool holds, in bytes */
    int block_count;
};

/* One pool of the list and its two per-frame enable bytes. */
class ObjectPoolEntry
{
  public:
    ObjectPoolEntry(); /* no pool, updates enabled */
    ~ObjectPoolEntry();
    void assign(const ObjectPoolShape *shape); /* a new pool */
    void release();                            /* frees the pool's objects, then the pool */
    void update();
    void render();      /* when update or render is enabled */
    void vblank();      /* the pool's vblank pass */
    void check() const; /* empty; run before every use of the pool */

    ObjectPool *pool;
    bool update_enabled;
    bool render_enabled;
};
IOH_CHECK_OFFSET(ObjectPoolEntry, update_enabled, 0x04);
IOH_CHECK_OFFSET(ObjectPoolEntry, render_enabled, 0x05);
IOH_CHECK_SIZE(ObjectPoolEntry, 0x08);

/* The scene's object pools: built from a table of pool shapes, run per frame. */
class ObjectPoolList
{
  public:
    ObjectPoolList();
    ~ObjectPoolList();
    void assign(const ObjectPoolShape *shapes, int count);
    void clear();
    void update();
    void render();
    void vblank();

    ObjectPoolEntry &entry(int index)
    {
        return pools[index];
    }
    const ObjectPoolEntry &entry(int index) const
    {
        return pools[index];
    }

    HeapArray<ObjectPoolEntry> pools;
};
IOH_CHECK_SIZE(ObjectPoolList, 0x0C);

#endif /* IOH_OBJECT_POOL_LIST_HPP */
