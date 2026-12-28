/* ManageList.cpp: the key-ordered intrusive list with two sentinel nodes. */
#include "system/objects/ManageList.hpp"

#include "common/heap.h"

// --------------------
// FUNCTIONS
// --------------------

/* The head and tail sentinels, linked to each other; the list is empty. */
ManageList::ManageList()
{
    head = new ("ManageList.cpp(18)") ManageListNode;
    tail = new ("ManageList.cpp(19)") ManageListNode;
    head->link_set(0, 0, tail);
    tail->link_set(MANAGE_LIST_TAIL_KEY, head, 0);
    count = 0;
}

/* Dispose of the nodes. */
ManageList::~ManageList()
{
    dispose();
}

/* Deactivate every node between the sentinels. */
void ManageList::deactivate_all()
{
    ManageListNode *node = head->next_get();
    while (node->key_get() < MANAGE_LIST_TAIL_KEY) {
        node->deactivate();
        node = node->next_get();
    }
}

/* Drop every node, then delete the two sentinels. */
void ManageList::dispose()
{
    deactivate_all();
    remove_inactive();
    delete head;
    delete tail;
}

/* Unlink and delete every inactive node. */
void ManageList::remove_inactive()
{
    ManageListNode *node = head->next_get();
    ManageListNode *removed;
    while (node->key_get() < MANAGE_LIST_TAIL_KEY) {
        if (!node->active_get()) {
            removed = node;
            removed->prev_get()->next_set(removed->next_get());
            removed->next_get()->prev_set(removed->prev_get());
            node = removed->prev_get();
            delete removed;
            count--;
        }
        node = node->next_get();
    }
}

/* Link `entry` before the first node whose key is not lower than its own. */
void ManageList::insert(ManageListNode *entry)
{
    ManageListNode *node = head->next_get();
    while (node->key_get() <= MANAGE_LIST_TAIL_KEY) {
        /* Ahead of equal keys: within a key the newest node comes first. A node with the tail's key
         * lands before the tail, where every walk stops, so it is never visited. */
        if (node->key_get() >= entry->key_get()) {
            entry->next_set(node);
            entry->prev_set(node->prev_get());
            node->prev_set(entry);
            entry->prev_get()->next_set(entry);
            break;
        }
        node = node->next_get();
    }
    count++;
}

/* Unlink and delete every node between the sentinels. */
void ManageList::reset()
{
    ManageListNode *node = head->next_get();
    while (node->key_get() < MANAGE_LIST_TAIL_KEY) {
        node->prev_get()->next_set(node->next_get());
        node->next_get()->prev_set(node->prev_get());
        ManageListNode *prev = node->prev_get();
        delete node;
        count--;
        node = prev->next_get();
    }
}

/* The key-0 sentinel. */
ManageListNode *ManageList::head_get()
{
    return head;
}

/* An active, unlinked node. */
ManageListNode::ManageListNode()
{
    prev = 0;
    next = 0;
    active = true;
}

ManageListNode::~ManageListNode()
{
}

/* The next remove_inactive pass drops the node. */
void ManageListNode::deactivate()
{
    active = false;
}

void ManageListNode::link_set(u16 key, ManageListNode *prev, ManageListNode *next)
{
    this->key = key;
    this->prev = prev;
    this->next = next;
}

bool ManageListNode::update()
{
    return true;
}

void ManageListNode::draw()
{
}

u16 ManageListNode::key_get()
{
    return key;
}

void ManageListNode::key_set(u16 key)
{
    this->key = key;
}

ManageListNode *ManageListNode::prev_get()
{
    return prev;
}

void ManageListNode::prev_set(ManageListNode *node)
{
    prev = node;
}

ManageListNode *ManageListNode::next_get()
{
    return next;
}

void ManageListNode::next_set(ManageListNode *node)
{
    next = node;
}

bool ManageListNode::active_get()
{
    return active;
}

void ManageListNode::active_set(bool active)
{
    this->active = active;
}
