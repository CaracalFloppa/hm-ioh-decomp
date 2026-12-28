# The heap

Almost everything the game loads or builds while it runs is in one block of memory, the heap. It takes all the space
the program and its overlays leave free, and every `new` and `delete` goes to it. Objects of which there are many, such
as crops and animals, share blocks made in advance ([object-pools.md](object-pools.md)).

## How memory is given out

The heap is one empty space that shrinks from its top end down, and a list of free chunks, the holes that freed objects
have left.

- **Asking.** The smallest hole that is big enough is taken, and what is left of it becomes a hole of its own when it
  has at least 16 bytes. With no such hole, the chunk is cut from the top of the empty space. With no room there
  either, the answer is 0.
- **Giving back.** A freed chunk joins the holes right before and after it. A chunk that borders the empty space goes
  back to it; the others go to the list.

A chunk is 20 bytes bigger than what was asked for, rounded up to 4: a `HeapChunk` header (its size, the next chunk, a
tag, a serial number) before the data and a guard word, 0xFEEBDAED, after it. Nothing ever checks the guard.

**The tag** says who asked, as in `new ("ShopMain.cpp(98)") TouchManager`: the original source file and line. No code reads the
tags, but they are how we know the names of most original files.

## Other memory

| What | Where |
|---|---|
| overlays | a fixed area below the heap; overlay 9 is only 0x4C000 bytes of scratch space at overlay 8's place ([main loop](main-loop-and-scenes.md)) |
| sound | 0x50000 bytes of its own ([sound](sound.md)) |
| video memory | Nintendo's managers ([rendering](rendering.md)) |

## Edges

- Freeing a null pointer does nothing. Freeing something twice, or something that never came from the heap, is noticed
  and changes nothing.
- The heap records its last error, but no caller looks at it. A `new` that finds no room gives 0.
- A hole of exactly 16 bytes can't be used until a neighbor is freed, since the smallest chunk has 20.

## For modders

- There is no message when memory runs out: the code goes on with a null pointer.
- The heap is the memory that the main program leaves free. Code and data that you add to the program make it smaller.

## The code

Start with `heap_alloc_core` and `heap_free_core`.

| File | What |
|---|---|
| `src/system/heap/memory_manager.c` | the allocator; the only C file of the game |
| `src/system/heap/Memory.cpp` | the game's one heap, `operator new` and `operator delete` |
| `common/include/common/heap.h` | `HeapHeader`, `HeapChunk` |
