# Untested: Files and archives

What the tests of [Files and archives](../systems/files-and-archives.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/filesystem/loader.cpp`

| Function | What can change unnoticed |
|---|---|
| `image_cache_load` | a value not stored |
| `anim_file_load` | the call to `File::close` left out |
| `palette_cache_load_ex` | a number one lower |
| `anim_cache_acquire` | a number one higher |
| `image_cache_load_transfer` | a number one lower; a value not stored |
| `palette_proxy_strip_set` | a number one higher |
| `palette_strips_queue` | a number one lower |
| `palette_strip_queue` | the call to `DC_FlushRange` left out; a number one higher |

No session enters the destructors of `AnimCache`, `AnimCacheEntry`, `CellCache`, `CellCacheEntry`, `PaletteCache`,
`PaletteCacheEntry`, `ImageCache`, `ImageCacheEntry` and `ResourceCacheEntry`.

## `src/system/filesystem/XbbArcManager.cpp`

| Function | What can change unnoticed |
|---|---|
| `XbbArcManager::XbbArcManager` | a number one higher |
| `XbbArcManager::load` | a call left out |

## `src/system/filesystem/xbb_table.cpp`

| Function | What can change unnoticed |
|---|---|
| `XbbTable::data_at` | a condition reversed |
| `XbbTable::name_at` | a condition reversed (2 places) |
| `XbbTable::index_by_key` | a number that becomes 0; a number one higher |

No session enters the destructor of `XbbTable`.

## `src/system/filesystem/File.cpp`

| Function | What can change unnoticed |
|---|---|
| `File::close` | the call to `File::init` left out |

## `src/system/filesystem/resource_bank.cpp`

- `ResourceBankCached` and `ResourceBankInMemory`, with the arrays they keep their data in (`HeapArray` and `FixedArray`):
  the game never makes one. No code uses their vtables, and it opens every bank as a `ResourceBank`.
- `ResourceFileBank::~ResourceFileBank()` and `ResourceBankInterface::~ResourceBankInterface()`: bases of the other
  classes. No object is only a base, so nothing calls these two through the vtable.

| Function | What can change unnoticed |
|---|---|
| `ResourceFileBank::read` | the call to `DC_FlushRange` left out |
| `ResourceBank::ResourceBank` | a value not stored; a number that becomes 0; the call to `DC_FlushRange` left out |
| `ResourceBank::size` | a number one lower |
| `ResourceBank::offset` | a number one lower |

## `src/system/filesystem/file_cache.cpp`

| Function | What can change unnoticed |
|---|---|
| `CachedFile::CachedFile` | a number one higher; a value not stored (2 places) |
| `file_cache_reset` | a number one higher; a number that becomes 0 |
| `CachedFile::unload` | a number one higher |
| `CachedFile::is_loaded` | a number one higher |

No session enters `file_cache_unload_all`, `StaticArray<CachedFile, 64>::empty`, `StaticArray<CachedFile, 64>::operator[]`,
`StaticArray<CachedFile, 64>::size`, `StaticArray<CachedFile, 64>::end`, `StaticArray<CachedFile, 64>::begin` or the destructors
of `CachedFile`, `StaticArray<CachedFile, 64>` and `FixedArray<CachedFile>`.
