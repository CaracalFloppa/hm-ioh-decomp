/* object_pool_list.cpp: ObjectPoolList, the object pools a scene owns, and its entries. */
#include "system/objects/object_pool_list.hpp"

// --------------------
// FUNCTIONS
// --------------------

ObjectPoolList::ObjectPoolList()
{
}

ObjectPoolList::~ObjectPoolList()
{
    clear();
}

void ObjectPoolList::assign(const ObjectPoolShape *shapes, int count)
{
    ObjectPoolEntry *entry;

    clear();
    pools.resize(count);
    for (entry = pools.begin(); entry != pools.end(); entry++) {
        entry->assign(shapes);
        shapes++;
    }
}

void ObjectPoolList::clear()
{
    for (ObjectPoolEntry *entry = pools.begin(); entry != pools.end(); entry++)
        entry->release();
    pools.clear();
}

void ObjectPoolList::update()
{
    for (ObjectPoolEntry *entry = pools.begin(); entry != pools.end(); entry++)
        entry->update();
}

void ObjectPoolList::render()
{
    for (ObjectPoolEntry *entry = pools.begin(); entry != pools.end(); entry++)
        entry->render();
}

void ObjectPoolList::vblank()
{
    for (ObjectPoolEntry *entry = pools.begin(); entry != pools.end(); entry++)
        entry->vblank();
}

ObjectPoolEntry::ObjectPoolEntry()
{
    pool = 0;
    update_enabled = true;
}

ObjectPoolEntry::~ObjectPoolEntry()
{
    release();
}

void ObjectPoolEntry::assign(const ObjectPoolShape *shape)
{
    release();
    pool = new ObjectPool(shape->block_size, shape->block_count);
}

void ObjectPoolEntry::release()
{
    if (!pool)
        return;
    pool->release_all();
    pool->update();
    delete pool;
    pool = 0;
}

void ObjectPoolEntry::update()
{
    check();
    if (update_enabled)
        pool->update();
}

void ObjectPoolEntry::render()
{
    check();
    if (!update_enabled && !render_enabled)
        return;
    pool->render();
}

void ObjectPoolEntry::vblank()
{
    check();
    if (update_enabled)
        pool->vblank();
}

void ObjectPoolEntry::check() const
{
}
