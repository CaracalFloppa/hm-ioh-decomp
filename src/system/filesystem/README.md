# system/filesystem

ROM files, archives, the reader of XBB files, the resource caches and banks, the file cache

Notes: docs/systems/files-and-archives.md.

Files ([how to read the list](../../README.md#original-files)):

- [`File.cpp`](File.cpp) — File reader: the archive table and file contexts
- [`file_cache.cpp`](file_cache.cpp) \* — The file cache, g_file_cache's file buffers keyed by path
- [`loader.cpp`](loader.cpp) — Resource loading and the resource caches
- [`resource_bank.cpp`](resource_bank.cpp) \* — The resource bank family (system/filesystem/resource_bank.hpp) and the u8 / u32 HeapArray instances its banks hold
- [`xbb_arc_entry.cpp`](xbb_arc_entry.cpp) \* — XbbArcEntry, one segment an XbbArcManager has loaded, with its count of holders
- [`xbb_name_hash.cpp`](xbb_name_hash.cpp) \* — The hash an XBB archive finds its files by name with (XbbTable::index_by_name)
- [`xbb_table.cpp`](xbb_table.cpp) \* — The handle over a loaded XBB file (XbbTable, system/filesystem/xbb_table.hpp): its constructor and table setter and the lookups into the handle's table by index, name or key
- [`XbbArcManager.cpp`](XbbArcManager.cpp) — Resource bank archives: each segment loaded once and cached

\* our name for it: the original file's is unknown.
