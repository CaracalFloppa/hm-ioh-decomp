# system/heap

The heap allocator (memory_manager.c, Memory.cpp)

Notes: docs/systems/heap.md.

Files ([how to read the list](../../README.md#original-files)):

- [`Memory.cpp`](Memory.cpp) — The game heap and its allocation API
- [`memory_manager.c`](memory_manager.c) — The best-fit heap allocator under Memory.cpp's game heap: creating a heap in a block, allocating from its free list or the top of its wilderness, and freeing back into the free list with the neighbors merged
