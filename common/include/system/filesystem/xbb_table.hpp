/* xbb_table.hpp: XbbTable, the handle over a loaded XBB file (a console's or screen's .bin; the
 * file's structs are in system/filesystem/xbb_file.hpp). The menus, screens and sprite code
 * build one on the stack or with `new (tag) XbbTable(bin)`. */
#ifndef IOH_XBB_TABLE_HPP
#define IOH_XBB_TABLE_HPP

#include "common/types.h"

struct XbbFile;
struct XbbFileEntry;
struct XbbFilePair;

struct XbbTable {
    XbbTable(const void *bin);
    virtual ~XbbTable()
    {
    }

    void set_table(XbbFile *file);

    /* The lookups into the table by index, name or key. An index out of range gives 0. */
    void *data_at(int index);             /* entry `index`'s raw file bytes */
    void *data_by_name(const char *name); /* a file's raw bytes by name ("cook01_00.NCBR") */
    int size_at(int index);               /* entry `index`'s data size */
    int size_by_name(const char *name);
    int index_by_name(const char *name); /* -1 = absent */
    const char *name_at(int index);      /* entry `index`'s file name, 0 = none */
    XbbFile *table_get();
    XbbFileEntry *entry_at(u32 i);
    XbbFilePair *pair_array(); /* the {key, index} pairs after the entries; 0 for type 2/3 */
    int index_by_key(u32 key); /* -1 = absent */

    XbbFile *table;
};

#endif
