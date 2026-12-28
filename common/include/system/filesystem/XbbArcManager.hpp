/* XbbArcManager: a cache of the segments of one resource bank file, kept as a ManageList of entries
 * keyed by segment index + 1. */
#ifndef IOH_XBBARCMANAGER_HPP
#define IOH_XBBARCMANAGER_HPP

#include "common/types.h"

#include "system/filesystem/resource_bank.hpp"
#include "system/objects/ManageList.hpp"

struct XbbArcEntry;

/* The manager. The shop screens, the storage consoles and the assets book each build one over the
 * item pictures' bank (rom/pics/item/item.bin). */

struct XbbArcManager : ManageList {
    XbbArcManager(const char *name);
    virtual ~XbbArcManager();

    void *segment(u16 index);        /* segment `index`'s data, loaded once */
    XbbArcEntry *entry(u16 index);   /* segment `index`'s entry, retained */
    XbbArcEntry *load(int index);    /* load segment `index` into a new entry */
    ManageListNode *find(int index); /* the first entry at or after segment `index`'s key */

    ResourceBank *bank;
    char *path; /* heap copy of the file path */
};
IOH_CHECK_OFFSET(XbbArcManager, head, 0x04);
IOH_CHECK_OFFSET(XbbArcManager, count, 0x0C);
IOH_CHECK_OFFSET(XbbArcManager, bank, 0x10);
IOH_CHECK_OFFSET(XbbArcManager, path, 0x14);
IOH_CHECK_SIZE(XbbArcManager, 0x18);

#endif
