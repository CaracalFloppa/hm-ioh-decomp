# Files and archives

Pictures, text, scripts and tables are read from the cartridge while the game runs. There are about 3,000 files, and
many of them have other files inside. This page is about the classes that open them. What is in the files is in
[formats/](../formats/README.md), and which code loads which file in [data-files.md](../data-files.md).

## Reading a file

`File` is Nintendo's file object with a class around it. The code makes one on the stack, opens it by its path, reads,
and lets it close itself. `load_all` does everything at once: it reads the whole file into a block of the
[heap](heap.md), which the caller frees.

The game stands still while it reads. `read_async` and `load_all_async` don't wait, and their callers ask `is_busy`.

## Files with others inside

| Kind | Class | How it is read |
|---|---|---|
| [bank](../formats/bank.md): segments by number | `ResourceBank` | the file stays on the cartridge; each question opens it again and reads what is needed |
| [XBB file](../formats/xbb.md): entries by name or number | `XbbTable` | the whole file is loaded first, and `data_by_name`, `data_at` and `index_by_key` point into it |

The messages, the scripts, the item pictures and the map objects are banks. Most other pictures are in XBB files.

`XbbTable` finds a name by its hash, with a binary search. A name that isn't there gives 0.

## Not loading things twice

| Cache | Holds | Used for |
|---|---|---|
| `XbbArcManager` | segments of one bank | the item pictures in shops, storage and the assets book |
| the file cache (`file_cache_acquire`) | 64 whole files, by path | the player's motions, the animals' shadows, the minigames' pictures and animations |
| the four picture caches (`loader.cpp`) | images, palettes, cells, animations, by name | every sprite ([sprites and cells](sprites-and-cells.md)) |

Each counts how many are using a thing, and throws it out when nobody does.

The player's motions are compressed. `PlayerMotion` unpacks them into the scratch space of overlay 9 ([main
loop](main-loop-and-scenes.md)).

## Edges

- `load_all` doesn't notice a file that isn't there: it gives an empty block.
- A read past the end of the file succeeds, with fewer bytes.
- The file cache takes the first free place and doesn't look at those behind it. So a file that is already loaded
  further on can be loaded a second time.

## For modders

The [boundary audit](../audits/files-and-archives.md) lists each unchecked access.

- An XBB file of type 0 or 1 has at least one entry. In an empty one the search reads outside its table.
- Every load of a picture needs its release. An `XbbArcEntry` counts to 255 and a picture cache entry to 65,535; past
  that a thing is thrown out while it is still in use. The game stays far below both.
- A release of a segment only marks it. It is freed at the next cleaning of the list, unless somebody takes it again
  before.
- `ResourceBankCached` and `ResourceBankInMemory` are never used by the game, and neither works as it is. The first
  never loads its table, so it stays empty. The second doesn't check the segment number in `read`, copies the whole
  segment however little you ask for, and its `valid` refuses the last segment.

## The code

Start with `File`, then `XbbTable`. All the files are in `src/system/filesystem/`.

| File | What |
|---|---|
| `File.cpp` | `File`; the file system's start-up |
| `resource_bank.cpp` | `ResourceBank` and its unused relatives |
| `xbb_table.cpp`, `xbb_name_hash.cpp` | `XbbTable` and the hash of a name |
| `XbbArcManager.cpp`, `xbb_arc_entry.cpp` | `XbbArcManager` (overlay 2: only in the field) |
| `file_cache.cpp` | the file cache |
| `loader.cpp` | the four picture caches |
