/* xbb_arc_entry.hpp: the header of xbb_arc_entry.cpp: XbbArcEntry, a loaded segment of an
 * XbbArcManager's archive. */
#ifndef IOH_XBB_ARC_ENTRY_HPP
#define IOH_XBB_ARC_ENTRY_HPP

#include "common/types.h"

#include "system/objects/ManageList.hpp"

/* A loaded segment of the archive, one XbbArcManager list entry: a ManageListNode keyed by
 * segment index + 1, holding one heap buffer. XbbArcManager::load makes it with (index + 1, size,
 * data); segment_get returns the buffer; retain and release count its users. */
struct XbbArcEntry : ManageListNode {
    XbbArcEntry(u16 key, u32 size, void *segment);
    virtual ~XbbArcEntry();
    void *segment_get();
    void release();
    void retain();

    u8 refcount;   /* retain/release */
    void *segment; /* a heap copy of the segment, `size` bytes */
    u32 size;
};
IOH_CHECK_OFFSET(XbbArcEntry, refcount, 0x10);
IOH_CHECK_OFFSET(XbbArcEntry, segment, 0x14);
IOH_CHECK_OFFSET(XbbArcEntry, size, 0x18);
IOH_CHECK_SIZE(XbbArcEntry, 0x1C);

#endif
