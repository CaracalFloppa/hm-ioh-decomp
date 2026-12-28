/* ManageList.hpp: ManageList (ManageList.cpp), an intrusive doubly-linked list with two sentinel
 * nodes, keyed by a u16 and kept in key order (insert). */
#ifndef IOH_MANAGELIST_HPP
#define IOH_MANAGELIST_HPP

#include "common/types.h"

/* The key of the tail sentinel; every walk over a list stops at it. */
#define MANAGE_LIST_TAIL_KEY 0xFFFF

/* A list entry. */
struct ManageListNode {
    virtual ~ManageListNode();
    virtual void deactivate(); /* active = 0 */
    virtual bool update();     /* returns 1 */
    virtual void draw();       /* empty (FontNode draws its glyphs) */

    ManageListNode(); /* ManageList's sentinels */
    void link_set(u16 key, ManageListNode *prev, ManageListNode *next);
    u16 key_get();
    void key_set(u16 key);
    ManageListNode *prev_get();
    void prev_set(ManageListNode *node);
    ManageListNode *next_get();
    void next_set(ManageListNode *node);
    bool active_get();
    void active_set(bool active);

    u16 key;     /* 0 and MANAGE_LIST_TAIL_KEY for the sentinels */
    bool active; /* 0 = remove on the list's next sweep */
    ManageListNode *prev;
    ManageListNode *next;
};
IOH_CHECK_OFFSET(ManageListNode, key, 0x04);
IOH_CHECK_OFFSET(ManageListNode, active, 0x06);
IOH_CHECK_OFFSET(ManageListNode, prev, 0x08);
IOH_CHECK_OFFSET(ManageListNode, next, 0x0C);
IOH_CHECK_SIZE(ManageListNode, 0x10);

/* The list. */
struct ManageList {
    ManageList();
    virtual ~ManageList();
    void deactivate_all();              /* every live node's deactivate() */
    void dispose();                     /* drop every node and the two sentinels */
    void remove_inactive();             /* unlink and delete the inactive nodes */
    void insert(ManageListNode *entry); /* before the first node whose key is not lower */
    virtual void reset();               /* delete every node between the sentinels */
    ManageListNode *head_get();         /* the key-0 sentinel */

    ManageListNode *head; /* sentinel, key 0 */
    ManageListNode *tail; /* sentinel, key MANAGE_LIST_TAIL_KEY */
    s32 count;            /* ++ in insert, -- in remove */
};
IOH_CHECK_OFFSET(ManageList, head, 0x04);
IOH_CHECK_OFFSET(ManageList, tail, 0x08);
IOH_CHECK_OFFSET(ManageList, count, 0x0C);
IOH_CHECK_SIZE(ManageList, 0x10);

#endif
