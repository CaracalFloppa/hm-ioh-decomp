/* xbb_table.cpp: the handle over a loaded XBB file (XbbTable,
 * system/filesystem/xbb_table.hpp): its constructor and table setter and the lookups into the
 * handle's table by index, name or key. */
#include "system/filesystem/xbb_table.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_name_hash.hpp"

// --------------------
// FUNCTIONS
// --------------------

XbbTable::XbbTable(const void *bin) : table(0)
{
    set_table((XbbFile *)bin);
}

void XbbTable::set_table(XbbFile *file)
{
    table = file;
}

/* Entry i's data (table-relative offset). */
void *XbbTable::data_at(int index)
{
    XbbFileEntry *entry = entry_at(index);

    if (entry == 0)
        return 0;
    return (char *)table_get() + entry->data_offset;
}

/* A resource's data by name. */
void *XbbTable::data_by_name(const char *name)
{
    return data_at(index_by_name(name));
}

/* Entry i's data size. */
int XbbTable::size_at(int index)
{
    XbbFileEntry *entry = entry_at(index);

    return entry ? entry->data_size : 0;
}

/* A resource's data size by name. */
int XbbTable::size_by_name(const char *name)
{
    return size_at(index_by_name(name));
}

/* The entry index of a resource name. */
int XbbTable::index_by_name(const char *name)
{
    XbbFile *file = table_get();

    return index_by_key(xbb_name_hash(name, file->hash_seed));
}

/* Entry i's file name ("cook01_00.NCBR"; table-relative offset, 0 = none). */
const char *XbbTable::name_at(int index)
{
    XbbFileEntry *entry = entry_at(index);

    if (entry == 0)
        return 0;
    if (entry->name_offset == 0)
        return 0;
    return (const char *)table_get() + entry->name_offset;
}

/* The handle's table. */
XbbFile *XbbTable::table_get()
{
    return table;
}

/* Entry i of the table; out of range yields NULL. */
XbbFileEntry *XbbTable::entry_at(u32 i)
{
    XbbFile *file = table_get();

    if (i >= file->count) {
        return 0;
    }
    return &file->entries[i];
}

/* The {key, index} pairs after the entries, only in type 0/1 tables. */
XbbFilePair *XbbTable::pair_array()
{
    XbbFile *file = table_get();
    u32 type = file->type;

    if (type != XBB_FILE_SORTED_PAIRS && type != XBB_FILE_SORTED_PAIRS_1) {
        return 0;
    }
    return (XbbFilePair *)&file->entries[file->count];
}

/* The entry index of `key`, or -1: types 0/1 binary-search the sorted {key, index} pairs after
 * the entries, types 2/3 scan the entries' keys. */
int XbbTable::index_by_key(u32 key)
{
    XbbFile *file = table_get();

    switch (file->type) {
    case XBB_FILE_SORTED_PAIRS:
    case XBB_FILE_SORTED_PAIRS_1: {
        int low = 0;
        int high = file->Count() - 1;
        XbbFilePair *base = pair_array();
        for (;;) {
            int mid = (low + high) / 2;
            if (base[mid].key == key) {
                return base[mid].index;
            }
            if (low == high) {
                break;
            }
            if (base[mid].key > key) {
                high = mid;
            } else if (low == mid) {
                low = high;
            } else {
                low = mid;
            }
        }
        break;
    }
    case XBB_FILE_KEYED_ENTRIES_2:
    case XBB_FILE_KEYED_ENTRIES_3: {
        XbbFileEntry *base = entry_at(0);
        int i;
        for (i = 0; i < file->Count(); i++) {
            if (base[i].key == key) {
                return i;
            }
        }
        break;
    }
    }
    return -1;
}
