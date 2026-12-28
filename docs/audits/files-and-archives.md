# Boundary audit: files-and-archives

The checklist of the known bug classes for the files of [files-and-archives](../systems/files-and-archives.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/system/filesystem/File.cpp`

No sites.

## `src/system/filesystem/XbbArcManager.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `XbbArcManager::XbbArcManager` | table-index | `path[strlen(name)] = 0` | path[strlen ( name )]: strlen, name unchecked | safe: guarded: `path` was allocated two lines above with strlen(name) + 1 chars, so index strlen(name) is its last |

## `src/system/filesystem/file_cache.cpp`

No sites.

## `src/system/filesystem/loader.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `cell_cache_acquire` | small-counter | `g_cell_cache.current->refcount++` | refcount is u16/u8 | safe: data: refcount is at most the entry's live holders: each reference is taken for one holder (a load or acquire that finds the entry cached, or the insert that makes it with 1), which keeps the key and releases by it once (CellSprite::destroy, Cell::release, the player's motion cells, actor_shadow, font_free); a copied holder (ToolRangeGrid's sprite copy) takes none. 65,536 live holders of one entry would need more than 4 MiB of them (a CellSprite is 0x94 B, a Cell 0x17C B; the eleven FontPalettes, 0x1C B, each hold a different palette), past main RAM; emulator session cook-screen reads a palette's count going up by a load and back down by a release |
| `anim_cache_acquire` | small-counter | `g_anim_cache.current->refcount++` | refcount is u16/u8 | safe: data: refcount is at most the entry's live holders: each reference is taken for one holder (a load or acquire that finds the entry cached, or the insert that makes it with 1), which keeps the key and releases by it once (CellSprite::destroy, Cell::release, the player's motion cells, actor_shadow, font_free); a copied holder (ToolRangeGrid's sprite copy) takes none. 65,536 live holders of one entry would need more than 4 MiB of them (a CellSprite is 0x94 B, a Cell 0x17C B; the eleven FontPalettes, 0x1C B, each hold a different palette), past main RAM; emulator session cook-screen reads a palette's count going up by a load and back down by a release |
| `ImageCache::image_proxy_set` | small-counter | `current->refcount++` | refcount is u16/u8 | safe: data: refcount is at most the entry's live holders: each reference is taken for one holder (a load or acquire that finds the entry cached, or the insert that makes it with 1), which keeps the key and releases by it once (CellSprite::destroy, Cell::release, the player's motion cells, actor_shadow, font_free); a copied holder (ToolRangeGrid's sprite copy) takes none. 65,536 live holders of one entry would need more than 4 MiB of them (a CellSprite is 0x94 B, a Cell 0x17C B; the eleven FontPalettes, 0x1C B, each hold a different palette), past main RAM; emulator session cook-screen reads a palette's count going up by a load and back down by a release |
| `ImageCache::release_current` | zero-wrap | `entry->refcount--` | entry->refcount is u16: taken down from 0 it wraps to 65535 and the test for 0 misses it | safe: guarded: its only callers, the release wrappers in this file, call it right after find_by_key returned true, which sets current only to an entry whose refcount is not 0 (a release that frees it clears current) |
| `PaletteCache::palette_proxy_set` | small-counter | `current->refcount++` | refcount is u16/u8 | safe: data: refcount is at most the entry's live holders: each reference is taken for one holder (a load or acquire that finds the entry cached, or the insert that makes it with 1), which keeps the key and releases by it once (CellSprite::destroy, Cell::release, the player's motion cells, actor_shadow, font_free); a copied holder (ToolRangeGrid's sprite copy) takes none. 65,536 live holders of one entry would need more than 4 MiB of them (a CellSprite is 0x94 B, a Cell 0x17C B; the eleven FontPalettes, 0x1C B, each hold a different palette), past main RAM; emulator session cook-screen reads a palette's count going up by a load and back down by a release |
| `PaletteCache::release_current` | zero-wrap | `entry->refcount--` | entry->refcount is u16: taken down from 0 it wraps to 65535 and the test for 0 misses it | safe: guarded: its only caller, palette_cache_release_by_vram_key, calls it right after find_by_vram_key returned true, which sets current only to an entry whose refcount is not 0 (a release that frees it clears current) |
| `CellCache::release_current` | zero-wrap | `entry->refcount--` | entry->refcount is u16: taken down from 0 it wraps to 65535 and the test for 0 misses it | safe: guarded: its only caller, cell_cache_release_by_key, calls it right after find_by_key returned true, which sets current only to an entry whose refcount is not 0 (a release that frees it clears current) |
| `AnimCache::release_current` | zero-wrap | `entry->refcount--` | entry->refcount is u16: taken down from 0 it wraps to 65535 and the test for 0 misses it | safe: guarded: its only caller, anim_cache_release_by_key, calls it right after find_by_key returned true, which sets current only to an entry whose refcount is not 0 (a release that frees it clears current) |

## `src/system/filesystem/resource_bank.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ResourceBankInMemory::offset` | table-index | `return *(const u32 *)&buffer[(seg + 1) * sizeof(u32)]` | buffer[( seg + 1 ) * sizeof ( u32 )]: seg unchecked | safe: callers: nothing in the game makes a ResourceBankInMemory (no constructor call in any source; the class is only compiled), so the method never runs |
| `ResourceBankCached::size` | table-index | `return offsets[seg + 1] - offsets[seg]` | offsets[seg + 1]: seg unchecked; offsets[seg]: seg unchecked | safe: callers: nothing in the game makes a ResourceBankCached (no constructor call in any source; its offset table is never filled), so the method never runs |
| `ResourceBankCached::offset` | table-index | `return offsets[seg]` | offsets[seg]: seg unchecked | safe: callers: nothing in the game makes a ResourceBankCached (no constructor call in any source), so the method never runs |

## `src/system/filesystem/xbb_arc_entry.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `XbbArcEntry::retain` | small-counter | `refcount++` | refcount is u16/u8 | safe: callers: an 8-bit count of holders; the holders are item cells and assets-book labels, each holding two parts of its own item's picture and releasing them when it changes item or goes, so one picture has far fewer than 256 holders at once |

## `src/system/filesystem/xbb_name_hash.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `xbb_name_hash` | table-index | `while (name[i] != 0)` | name[i]: i counted up in a loop that only the data ends | safe: callers: s is a resource name (XbbTable::index_by_name's), a terminated string; i walks to its 0 |
| `xbb_name_hash` | table-index | `character = name[i]` | name[i]: i counted up in a loop that only the data ends | safe: callers: s is a resource name (XbbTable::index_by_name's), a terminated string; i walks to its 0 |

## `src/system/filesystem/xbb_table.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `XbbTable::pair_array` | table-index | `return (XbbFilePair *)&file->entries[file->count]` | entries[file -> count]: count unchecked | safe: guarded: the address one past the table's last entry, where the sorted-pairs table starts; nothing is read through `entries[count]` itself |
| `XbbTable::index_by_key` | table-index | `if (base[mid].key == key)` | base[mid]: mid (from Count()) unchecked | safe: data: mid stays between lo and hi, which start at the first and the last pair, so only an archive with no entry reads outside the pairs; every sorted archive (type 0) in the game's files has at least one |
| `XbbTable::index_by_key` | table-index | `return base[mid].index` | base[mid]: mid (from Count()) unchecked | safe: data: mid stays between lo and hi, which start at the first and the last pair, so only an archive with no entry reads outside the pairs; every sorted archive (type 0) in the game's files has at least one |
| `XbbTable::index_by_key` | table-index | `if (base[mid].key > key)` | base[mid]: mid (from Count()) unchecked | safe: data: mid stays between lo and hi, which start at the first and the last pair, so only an archive with no entry reads outside the pairs; every sorted archive (type 0) in the game's files has at least one |

