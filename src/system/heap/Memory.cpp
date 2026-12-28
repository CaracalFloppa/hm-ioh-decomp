/* Memory.cpp: the game heap, created over the main arena, with its allocation API and the six
 * global operators (new and new[], tagged and untagged, delete and delete[]) that call it. */
#include "system/heap/Memory.hpp"

#include <nitro/os/common/arena.h>

#include "common/heap.h"

#include "system/heap/memory_manager.h"

// --------------------
// DATA
// --------------------

/* The game heap. */
HeapHeader *g_heap_base;

// --------------------
// FUNCTIONS
// --------------------

/* Create the one game heap over the whole main arena. The four arena queries in the middle have no
 * effect. */
void heap_create_main(void)
{
    g_heap_base = (HeapHeader *)OS_GetArenaLo(OS_ARENA_MAIN);
    OS_GetArenaLo(OS_ARENA_MAIN);
    OS_GetArenaHi(OS_ARENA_MAIN);
    OS_GetArenaLo(OS_ARENA_MAINEX);
    OS_GetArenaHi(OS_ARENA_MAINEX);
    const u8 *arena_end = static_cast<const u8 *>(OS_GetArenaHi(OS_ARENA_MAIN));
    heap_create(g_heap_base, arena_end - reinterpret_cast<const u8 *>(g_heap_base),
                "Memory.cpp(40)");
}

/* Untagged allocation from the game heap. */
void *heap_alloc(int size)
{
    return heap_alloc_tag(g_heap_base, size, 0);
}

/* Tagged allocation; the allocator's error code is read and dropped before the block is
 * returned. */
void *heap_alloc_tagged(int size, const char *tag)
{
    void *block = heap_alloc_tag(g_heap_base, size, tag);

    heap_get_error(g_heap_base);
    return block;
}

/* Free a block; a null pointer is ignored. */
void heap_free(void *ptr)
{
    if (ptr == 0)
        return;
    heap_free_ptr(g_heap_base, ptr, "Memory.cpp(103)");
}

/* Tagged allocation (operator new(size, tag)). */
void *operator new(size_t size, const char *tag)
{
    return heap_alloc_tagged(size, tag);
}

/* Tagged allocation (operator new[](size, tag)). */
void *operator new[](size_t size, const char *tag)
{
    return operator new(size, tag);
}

/* Untagged allocation (operator new(size)). */
void *operator new(size_t size)
{
    return heap_alloc(size);
}

/* Untagged allocation (operator new[](size)). */
void *operator new[](size_t size)
{
    return operator new(size);
}

/* Free (operator delete). */
void operator delete(void *ptr)
{
    heap_free(ptr);
}

/* Free (operator delete[]). */
void operator delete[](void *ptr)
{
    operator delete(ptr);
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c84;
