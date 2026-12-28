/* An XBB file: named entries, the data behind an XbbTable (system/filesystem/xbb_table.hpp),
 * which finds one by the hash of its name (xbb_name_hash). */

#ifndef IOH_XBB_FILE_HPP
#define IOH_XBB_FILE_HPP

#include "common/types.h"

#include "system/filesystem/xbb_table.hpp"

/* One entry. The offsets are from the table's start: XbbTable::data_at and name_at add them to its
 * address. */
struct XbbFileEntry {
    u32 data_offset; /* XbbTable::data_at */
    u32 data_size;   /* XbbTable::size_at */
    u32 name_offset; /* the entry's file name */
    u32 key;         /* the type 2/3 linear scan's key */
};

IOH_CHECK_OFFSET(XbbFileEntry, data_offset, 0x00);
IOH_CHECK_OFFSET(XbbFileEntry, data_size, 0x04);
IOH_CHECK_OFFSET(XbbFileEntry, name_offset, 0x08);
IOH_CHECK_OFFSET(XbbFileEntry, key, 0x0C);
IOH_CHECK_SIZE(XbbFileEntry, 0x10);

/* {key, index} pair, only for type 0/1 tables (sorted by key: index_by_key's binary search). */
struct XbbFilePair {
    u32 key;
    u32 index; /* the entry's index, returned by XbbTable::index_by_key */
};

IOH_CHECK_OFFSET(XbbFilePair, key, 0x00);
IOH_CHECK_OFFSET(XbbFilePair, index, 0x04);
IOH_CHECK_SIZE(XbbFilePair, 0x08);

/* An XBB file's lookup layout (XbbFile::type): types 0 and 1 keep a {key, index} pair array
 * sorted by key after the entries (XbbTable::pair_array, a binary search), types 2 and 3 keep
 * each key in its entry (a linear scan). The game's files are all type 0; what tells 0 from 1,
 * or 2 from 3, is unknown (the code treats each pair alike). */
enum XbbFileType {
    XBB_FILE_SORTED_PAIRS = 0,
    XBB_FILE_SORTED_PAIRS_1 = 1,
    XBB_FILE_KEYED_ENTRIES_2 = 2,
    XBB_FILE_KEYED_ENTRIES_3 = 3,
};

struct XbbFile {
    /* "XBB\1" in every archive of the game (docs/formats/xbb.md); no code reads it. */
    char magic[4];
    u32 count;     /* the bounds test in XbbTable::entry_at */
    u32 type;      /* XbbFileType */
    u32 hash_seed; /* the seed for xbb_name_hash */
    u8 unk_10[0x10];
    XbbFileEntry entries[]; /* `count` of them */
    /* after the entries, type 0/1 only: XbbFilePair pairs[count] */

    /* for XbbTable's members, whose code keeps the call */
    u32 Count() const
    {
        return count;
    }
};

IOH_CHECK_OFFSET(XbbFile, count, 0x04);
IOH_CHECK_OFFSET(XbbFile, type, 0x08);
IOH_CHECK_OFFSET(XbbFile, hash_seed, 0x0C);
IOH_CHECK_OFFSET(XbbFile, entries, 0x20);

IOH_CHECK_OFFSET(XbbTable, table, 0x04);
IOH_CHECK_SIZE(XbbTable, 0x08);

#endif
