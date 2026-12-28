/* xbb_arc_entry.cpp: XbbArcEntry, one segment an XbbArcManager has loaded, with its count of
 * holders. */
#include "system/filesystem/xbb_arc_entry.hpp"

#include "common/heap.h"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: own `segment` (`size` bytes) under `key`, retained once. */
XbbArcEntry::XbbArcEntry(u16 key, u32 size, void *segment)
{
    this->segment = segment;
    refcount = 1;
    this->size = size;
    key_set(key);
}

/* Destructor: free the segment. */
XbbArcEntry::~XbbArcEntry()
{
    delete[] static_cast<u8 *>(segment);
}

/* The loaded segment's bytes. */
void *XbbArcEntry::segment_get()
{
    return segment;
}

/* One user fewer; the last one marks the entry for removal. */
void XbbArcEntry::release()
{

    if (refcount == 0)
        return;
    if (--refcount == 0)
        active_set(0);
}

/* One user more; an entry marked for removal is kept. */
void XbbArcEntry::retain()
{
    if (!active_get())
        active_set(1);
    refcount++;
}
