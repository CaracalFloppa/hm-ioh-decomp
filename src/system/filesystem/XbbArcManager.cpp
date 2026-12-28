/* XbbArcManager.cpp: a cache of a resource bank file's segments, each loaded once into a list entry
 * keyed by segment index + 1.
 *
 * The class is in system/filesystem/XbbArcManager.hpp.
 */
#include "system/filesystem/XbbArcManager.hpp"

#include <string.h>

#include "common/heap.h"

#include "system/filesystem/xbb_arc_entry.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* A copy of the path, and the bank file opened on it. */
XbbArcManager::XbbArcManager(const char *name)
{

    path = new ("XbbArcManager.cpp(21)") char[strlen(name) + 1];
    strcpy(path, name);
    path[strlen(name)] = 0;
    bank = new ("XbbArcManager.cpp(25)") ResourceBank(path);
}

/* Deletes one of the manager's objects. */
template <class T> inline void delete_object(T *object)
{
    delete object;
}

/* The bank file closed, the path copy freed. */
XbbArcManager::~XbbArcManager()
{
    delete_object(bank);
    delete[] path;
}

/* The first entry whose key is at least segment `index`'s (the tail sentinel's key is 0xFFFF). */
inline ManageListNode *XbbArcManager::find(int index)
{
    ManageListNode *node = head_get()->next_get();

    while (node->key_get() < index + 1) {
        node = node->next_get();
    }
    return node;
}

/* Segment `index`'s data, loaded on the first request. */
void *XbbArcManager::segment(u16 index)
{
    ManageListNode *node = find(index);

    if (index + 1 == node->key_get()) {
        return static_cast<XbbArcEntry *>(node)->segment_get();
    }
    return load(index)->segment_get();
}

/* Segment `index`'s entry, retained when it was loaded already. */
XbbArcEntry *XbbArcManager::entry(u16 index)
{
    ManageListNode *node = find(index);

    if (index + 1 == node->key_get()) {
        static_cast<XbbArcEntry *>(node)->retain();
        return static_cast<XbbArcEntry *>(node);
    }
    return load(index);
}

/* Load segment `index` into a new entry and add it to the list. */
XbbArcEntry *XbbArcManager::load(int index)
{
    int size = bank->size(index);
    u8 *data = new ("XbbArcManager.cpp(111)") u8[size];
    XbbArcEntry *entry;

    bank->read(index, size, data);
    entry = new ("XbbArcManager.cpp(115)") XbbArcEntry(index + 1, size, data);
    insert(entry);
    return entry;
}
