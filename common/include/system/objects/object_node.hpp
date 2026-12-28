/* object_node.hpp: ObjectNode, the polymorphic base of every pool object (the actors, the screens),
 * and ObjectPool, the fixed-block pool they live in. */
#ifndef IOH_OBJECT_NODE_H
#define IOH_OBJECT_NODE_H

#include <stddef.h>

#include "common/types.h"

struct ObjectPool;

/* Every actor starts with this node. The constructor links the node into the pool that operator
 * new made current (s_current_pool); the destructor unlinks it and makes its pool current again
 * for operator delete, which returns the block to that pool. Derived classes override
 * update/render/vblank; the pool's update pass deletes a released node. */
struct ObjectNode {
    ObjectNode();
    virtual ~ObjectNode();
    virtual bool update(); /* returns 1 (0 marks the node released) */
    virtual void render();
    virtual void vblank();
    static void *operator new(size_t size, ObjectPool *pool); /* a block of `pool` */
    static void operator delete(void *block); /* back on the current pool's free list */

    ObjectPool *pool; /* owner pool; s_current_pool at init */
    ObjectNode *prev;
    ObjectNode *next; /* a free block's link on the free list too */
    u8 release;       /* 1 = delete on the next update pass */
}; /* a derived class's first member goes in the tail padding (FieldObject) */

/* The live list's head and the free list's (ObjectPool::element 0 and 1). */
#define OBJECT_POOL_SENTINELS 2

/* A pool of blocks of one size. One new[] block: two sentinel nodes (the live and the free list's),
 * then the blocks. */
struct ObjectPool {
    ObjectPool(u32 block_size, u32 block_count);
    virtual ~ObjectPool();

    /* Passes over the live nodes. */
    void update();                  /* each node's update; deletes the released ones */
    void render();                  /* each node's render */
    void vblank();                  /* each node's vblank */
    void release_all();             /* marks every live node released */
    ObjectNode *element(int index); /* 0, 1 the sentinels, 2.. the blocks */

    ObjectNode *live_head; /* sentinel of the live list (element 0) */
    ObjectNode *free_head; /* sentinel of the free list (element 1) */
    u32 block_size;
    s32 block_count;
    s32 blocks_free;
    u8 *base; /* new u8[block_size * block_count + 0x28] */
};

IOH_CHECK_OFFSET(ObjectNode, pool, 0x04);
IOH_CHECK_OFFSET(ObjectNode, prev, 0x08);
IOH_CHECK_OFFSET(ObjectNode, next, 0x0C);
IOH_CHECK_OFFSET(ObjectNode, release, 0x10);
IOH_CHECK_SIZE(ObjectNode, 0x14);

IOH_CHECK_OFFSET(ObjectPool, live_head, 0x04);
IOH_CHECK_OFFSET(ObjectPool, free_head, 0x08);
IOH_CHECK_OFFSET(ObjectPool, block_size, 0x0C);
IOH_CHECK_OFFSET(ObjectPool, block_count, 0x10);
IOH_CHECK_OFFSET(ObjectPool, blocks_free, 0x14);
IOH_CHECK_OFFSET(ObjectPool, base, 0x18);
IOH_CHECK_SIZE(ObjectPool, 0x1C);

#endif /* IOH_OBJECT_NODE_H */
