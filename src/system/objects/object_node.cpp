/* object_node.cpp: the pool object base ObjectNode and the fixed-block pool ObjectPool its objects
 * live in. */
#include "system/objects/object_node.hpp"

// --------------------
// DATA
// --------------------

/* The pool operator new took a block from; the constructor links the node into it. The
 * destructor makes the node's own pool current again for operator delete. */
static ObjectPool *s_current_pool;

// --------------------
// FUNCTIONS
// --------------------

/* `new (pool) X`: a block off the pool's free list, or 0 when the pool is full. */
void *ObjectNode::operator new(size_t, ObjectPool *pool)
{
    ObjectNode *node;

    if (pool->blocks_free <= 0)
        return 0;
    node = pool->free_head->next;
    pool->free_head->next = node->next;
    pool->blocks_free--;
    s_current_pool = pool;
    return node;
}

/* Link the node in front of the current pool's live sentinel. */
ObjectNode::ObjectNode()
{
    release = 0;
    /* The pool the last operator new took a block from: an ObjectNode built any other way (on
     * the stack, as a member) joins that pool's live list. */
    pool = s_current_pool;
    prev = pool->live_head->prev;
    next = pool->live_head;
    next->prev = this;
    prev->next = next->prev;
}

/* Unlink the node; its pool becomes current. */
ObjectNode::~ObjectNode()
{
    prev->next = next;
    next->prev = prev;
    s_current_pool = pool;
}

/* The block goes back on the current pool's free list. */
void ObjectNode::operator delete(void *block)
{
    ObjectPool *pool = s_current_pool;
    ObjectNode *node = static_cast<ObjectNode *>(block);

    node->next = pool->free_head->next;
    pool->free_head->next = node;
    pool->blocks_free++;
}

/* Update every live node; delete the released ones, release those whose update returns 0. */
void ObjectPool::update()
{
    ObjectNode *node;

    /* A node whose update returns false goes on the next pass. Nodes created during the pass join
     * at the end and update in this same pass. */
    for (node = live_head->next; node != live_head; node = node->next) {
        if (node->release) {
            node = node->prev;
            delete node->next;
        } else if (!node->update()) {
            node->release = 1;
        }
    }
}

bool ObjectNode::update()
{
    return true;
}

void ObjectPool::render()
{
    ObjectNode *node;

    for (node = live_head->next; node != live_head; node = node->next)
        node->render();
}

void ObjectNode::render()
{
}

void ObjectPool::vblank()
{
    ObjectNode *node;

    for (node = live_head->next; node != live_head; node = node->next)
        node->vblank();
}

void ObjectNode::vblank()
{
}

/* The block, the two sentinels (the live list empty), every block on the free list. */
ObjectPool::ObjectPool(u32 block_size, u32 block_count)
{
    int i;

    this->block_size = block_size;
    this->block_count = block_count;
    blocks_free = block_count;
    base =
        new u8[this->block_size * this->block_count + OBJECT_POOL_SENTINELS * sizeof(ObjectNode)];
    live_head = element(0);
    live_head->next = live_head;
    live_head->prev = live_head->next;
    free_head = element(1);
    for (i = 1; i < this->block_count + 1; i++)
        element(i)->next = element(i + 1);
    element(this->block_count + 1)->next = free_head;
}

ObjectPool::~ObjectPool()
{
    delete[] base;
}

/* The next update pass deletes every live node. */
void ObjectPool::release_all()
{
    ObjectNode *node;

    for (node = live_head->next; node != live_head; node = node->next)
        node->release = 1;
}

/* The two sentinel nodes, then the blocks. */
ObjectNode *ObjectPool::element(int index)
{
    if (index <= OBJECT_POOL_SENTINELS)
        return reinterpret_cast<ObjectNode *>(base + index * sizeof(ObjectNode));
    return reinterpret_cast<ObjectNode *>(base + OBJECT_POOL_SENTINELS * sizeof(ObjectNode) +
                                          block_size * (index - OBJECT_POOL_SENTINELS));
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_021151d4;
