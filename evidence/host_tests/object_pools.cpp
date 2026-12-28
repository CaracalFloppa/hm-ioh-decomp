// host-test: src/system/objects/object_node.cpp src/system/objects/object_pool_list.cpp
// host-test: src/system/objects/ManageList.cpp
/* object_pools.cpp: the pool objects, the pool lists and ManageList (docs/systems/object-pools.md). */
#include "game_heap.hpp"
#include "host_check.hpp"
#include "host_sdk.hpp"

#include "system/heap/Memory.hpp"
#include "system/objects/ManageList.hpp"
#include "system/objects/object_node.hpp"
#include "system/objects/object_pool_list.hpp"

namespace {

int g_updates, g_renders, g_vblanks, g_deleted;
int g_order[16], g_order_len;

/* A pool object that records its passes; it asks to be released after `lifetime` updates. */
struct Probe : ObjectNode {
    int id;
    int lifetime;
    ObjectPool *spawn_into; /* creates one more node in this pool on its first update */

    Probe(int id, int lifetime = 1000) : id(id), lifetime(lifetime), spawn_into(0) {}
    ~Probe() { g_deleted++; }
    bool update()
    {
        g_updates++;
        if (g_order_len < 16)
            g_order[g_order_len++] = id;
        if (spawn_into) {
            ObjectPool *pool = spawn_into;
            spawn_into = 0;
            new (pool) Probe(id + 100);
        }
        return --lifetime > 0;
    }
    void render() { g_renders++; }
    void vblank() { g_vblanks++; }
};

void reset_counts()
{
    g_updates = g_renders = g_vblanks = g_deleted = g_order_len = 0;
}

int live_count(ObjectPool *pool)
{
    int n = 0;
    for (ObjectNode *node = pool->live_head->next; node != pool->live_head; node = node->next)
        n++;
    return n;
}

int free_count(ObjectPool *pool)
{
    int n = 0;
    for (ObjectNode *node = pool->free_head->next; node != pool->free_head; node = node->next)
        n++;
    return n;
}

void test_pool_blocks()
{
    ObjectPool pool(sizeof(Probe), 3);

    // A new pool: the live list is empty, every block is on the free list.
    CHECK(pool.blocks_free == 3);
    CHECK(live_count(&pool) == 0);
    CHECK(free_count(&pool) == 3);
    CHECK(pool.element(0) == pool.live_head && pool.element(1) == pool.free_head);
    CHECK((u8 *)pool.element(3) - (u8 *)pool.element(2) == (int)sizeof(Probe));

    // Blocks are handed out in order; a node joins the end of the live list.
    Probe *a = new (&pool) Probe(1);
    Probe *b = new (&pool) Probe(2);
    Probe *c = new (&pool) Probe(3);
    CHECK((ObjectNode *)a == pool.element(2) && (ObjectNode *)c == pool.element(4));
    CHECK(pool.blocks_free == 0 && live_count(&pool) == 3);
    CHECK(pool.live_head->next == a && a->next == b && b->next == c && c->next == pool.live_head);
    CHECK(a->pool == &pool);

    // A full pool: operator new returns 0 and leaves the pool as it was.
    CHECK(ObjectNode::operator new(sizeof(Probe), &pool) == 0);
    CHECK(pool.blocks_free == 0);

    // A deleted node's block is the next one handed out (the free list is a stack).
    delete b;
    CHECK(pool.blocks_free == 1 && live_count(&pool) == 2);
    Probe *d = new (&pool) Probe(4);
    CHECK(d == b);
    CHECK(c->next == d); // at the end of the live list, not b's old place

    pool.release_all();
    pool.update();
    CHECK(live_count(&pool) == 0 && pool.blocks_free == 3 && free_count(&pool) == 3);
}

void test_pool_passes()
{
    ObjectPool pool(sizeof(Probe), 4);
    reset_counts();

    // Update returning false marks the node released; it is deleted on the next pass, not this one.
    Probe *once = new (&pool) Probe(1, 1);
    new (&pool) Probe(2);
    pool.update();
    CHECK(g_updates == 2 && g_deleted == 0);
    CHECK(once->release == 1 && live_count(&pool) == 2);
    pool.update();
    CHECK(g_deleted == 1 && g_updates == 3 && live_count(&pool) == 1);

    // A node created during the pass joins the end of the list and updates in the same pass.
    reset_counts();
    Probe *spawner = static_cast<Probe *>(pool.live_head->next);
    spawner->spawn_into = &pool;
    pool.update();
    CHECK(g_updates == 2 && g_order[0] == 2 && g_order[1] == 102);

    // render and vblank visit every live node, released or not.
    static_cast<Probe *>(pool.live_head->next)->release = 1;
    pool.render();
    pool.vblank();
    CHECK(g_renders == 2 && g_vblanks == 2);

    // release_all: the next update deletes every node without updating any.
    reset_counts();
    pool.release_all();
    pool.update();
    CHECK(g_updates == 0 && g_deleted == 2 && pool.blocks_free == 4);
}

void test_current_pool()
{
    // operator delete returns the block to the pool the destructor made current: the node's own pool, even when
    // another pool was used in between.
    ObjectPool a(sizeof(Probe), 2);
    ObjectPool b(sizeof(Probe), 2);
    Probe *in_a = new (&a) Probe(1);
    new (&b) Probe(2);
    delete in_a;
    CHECK(a.blocks_free == 2 && b.blocks_free == 1);
    b.release_all();
    b.update();
    CHECK(b.blocks_free == 2);
}

void test_pool_list()
{
    static const ObjectPoolShape shapes[] = {{sizeof(Probe), 2}, {sizeof(Probe), 3}};
    ObjectPoolList list;
    list.assign(shapes, 2);
    CHECK(list.pools.size() == 2);
    ObjectPoolEntry &first = list.pools[0];
    ObjectPoolEntry &second = list.pools[1];
    CHECK(first.pool->block_count == 2 && second.pool->block_count == 3);
    CHECK(first.update_enabled); // a new entry updates

    reset_counts();
    new (first.pool) Probe(1);
    new (second.pool) Probe(2);
    list.update();
    list.render();
    list.vblank();
    CHECK(g_updates == 2 && g_renders == 2 && g_vblanks == 2);

    // Updates off: the pool neither updates nor runs its V-blank pass; it still draws while render is on.
    reset_counts();
    second.update_enabled = false;
    second.render_enabled = 1;
    list.update();
    list.render();
    list.vblank();
    CHECK(g_updates == 1 && g_renders == 2 && g_vblanks == 1);
    second.render_enabled = 0;
    list.render();
    CHECK(g_renders == 3);

    // Assigning again releases the old pools: their objects are deleted first. HeapArray::clear frees the array
    // but keeps the pointer, so resize's own clear deletes it a second time; the heap rejects that free.
    reset_counts();
    g_rejected_frees = 0;
    list.assign(shapes, 1);
    CHECK(g_deleted == 2 && list.pools.size() == 1);
    CHECK(g_rejected_frees == 1);
    list.clear();
    CHECK(list.pools.size() == 0 && list.pools.data != 0); // freed, not forgotten
}

void test_pool_list_lifetime()
{
    // The destructor's clear, then HeapArray's own: the second delete[] is rejected too.
    static const ObjectPoolShape shape[] = {{sizeof(Probe), 1}};
    g_rejected_frees = 0;
    {
        ObjectPoolList list;
        list.assign(shape, 1); // a fresh list: nothing to free yet
        CHECK(g_rejected_frees == 0);
    }
    CHECK(g_rejected_frees == 1);
}

struct Entry : ManageListNode {
    int id;
    explicit Entry(u16 key, int id) : id(id) { key_set(key); }
    ~Entry() { g_deleted++; }
};

int list_ids(ManageList &list, int *ids)
{
    int n = 0;
    for (ManageListNode *node = list.head_get()->next_get(); node->key_get() < 0xffff; node = node->next_get())
        ids[n++] = static_cast<Entry *>(node)->id;
    return n;
}

void test_manage_list()
{
    reset_counts();
    ManageList *list = new ManageList;
    int ids[8];

    // Empty: the two sentinels, keys 0 and 0xFFFF.
    CHECK(list->head->key_get() == 0 && list->tail->key_get() == 0xffff && list->head->next_get() == list->tail);
    CHECK(list->count == 0);

    // Key order; among equal keys the newest comes first.
    list->insert(new Entry(5, 1));
    list->insert(new Entry(3, 2));
    list->insert(new Entry(5, 3));
    list->insert(new Entry(1, 4));
    CHECK(list->count == 4);
    CHECK(list_ids(*list, ids) == 4 && ids[0] == 4 && ids[1] == 2 && ids[2] == 3 && ids[3] == 1);

    // remove_inactive drops only the deactivated nodes.
    ids[0] = 0;
    for (ManageListNode *node = list->head_get()->next_get(); node->key_get() < 0xffff; node = node->next_get())
        if (static_cast<Entry *>(node)->id == 2)
            node->deactivate();
    list->remove_inactive();
    CHECK(g_deleted == 1 && list->count == 3);
    CHECK(list_ids(*list, ids) == 3 && ids[0] == 4 && ids[1] == 3 && ids[2] == 1);

    // A node with the tail's key lands just before the tail, where every walk stops: deactivate_all and reset
    // never reach it.
    Entry *last = new Entry(0xffff, 9);
    list->insert(last);
    CHECK(list->count == 4 && last->next_get() == list->tail);
    list->deactivate_all();
    CHECK(last->active_get() == 1);
    list->reset();
    CHECK(g_deleted == 4 && list->count == 1 && list->head->next_get() == last);

    // reset deletes every node and leaves the list empty and usable.
    last->prev_get()->next_set(list->tail);
    list->tail->prev_set(last->prev_get());
    delete last;
    list->count = 0;
    list->insert(new Entry(7, 5));
    list->reset();
    CHECK(list->count == 0 && list->head->next_get() == list->tail);

    // The destructor drops the remaining nodes and the two sentinels.
    reset_counts();
    list->insert(new Entry(2, 6));
    delete list;
    CHECK(g_deleted == 1);
}

} // namespace

int main()
{
    test_pool_blocks();
    test_pool_passes();
    test_current_pool();
    test_pool_list();
    test_pool_list_lifetime();
    test_manage_list();
    return host_check_report("object_pools");
}
