// host-test: src/system/heap/memory_manager.c src/system/heap/Memory.cpp
/* heap.cpp: the game heap and its allocator (docs/systems/heap.md). Memory.cpp's global operators replace the
 * host's here, so every new and delete of this program goes through the game's allocator. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include <nitro/os/common/arena.h>
#include <nitro/os/common/system.h>

#include "common/heap.h"
#include "system/heap/Memory.hpp"
#include "system/heap/memory_manager.h"

extern HeapHeader *g_heap_base;

namespace {
alignas(4) unsigned char g_arena[0x2000];
int g_irq_depth, g_irq_max;
} // namespace

extern "C" void *OS_GetArenaLo(OSArenaId)
{
    return g_arena;
}

extern "C" void *OS_GetArenaHi(OSArenaId)
{
    return g_arena + sizeof(g_arena);
}

extern "C" OSIntrMode OS_DisableInterrupts(void)
{
    if (++g_irq_depth > g_irq_max)
        g_irq_max = g_irq_depth;
    return (OSIntrMode)g_irq_depth;
}

extern "C" OSIntrMode OS_RestoreInterrupts(OSIntrMode)
{
    return (OSIntrMode)g_irq_depth--;
}

namespace {

HeapHeader *header()
{
    return reinterpret_cast<HeapHeader *>(g_arena + HEAP_ALIGN); // an aligned block: a whole 4 bytes in
}

HeapChunk *chunk_of(void *p)
{
    // Through an integer: the chunk header lies before the object the pointer points to.
    return reinterpret_cast<HeapChunk *>(reinterpret_cast<unsigned long>(p) - HEAP_CHUNK_HEADER);
}

int list_len(HeapChunk *c)
{
    int n = 0;
    for (; c; c = c->next)
        n++;
    return n;
}

u32 full_wilderness()
{
    return (sizeof(g_arena) - HEAP_ALIGN - sizeof(HeapHeader)) & ~3u;
}

void test_create()
{
    alignas(4) static unsigned char block[64];
    CHECK(heap_create(0, 64, "t") == HEAP_ERROR_NULL_HEAP);
    CHECK(heap_create(reinterpret_cast<HeapHeader *>(block), 4 + sizeof(HeapHeader) - 1, "t") == HEAP_ERROR_NO_ROOM);
    // A misaligned block: the header goes to the next 4-byte boundary.
    CHECK(heap_create(reinterpret_cast<HeapHeader *>(block + 1), 40, "t") == HEAP_OK);
    HeapHeader *h = reinterpret_cast<HeapHeader *>(block + 4);
    CHECK(h->wilderness_size == ((40 - 3 - sizeof(HeapHeader)) & ~3u) && h->last_error == HEAP_OK);

    heap_create_main();
    CHECK(g_heap_base == reinterpret_cast<HeapHeader *>(g_arena));
    CHECK(header()->wilderness_size == full_wilderness());
    CHECK(std::strcmp(header()->create_tag, "Memory.cpp(40)") == 0);
}

void test_alloc_free()
{
    HeapHeader *h = header();
    u32 serial = g_heap_alloc_serial;

    // n bytes take ((n + 3) & ~3) + 20, carved off the top of the wilderness; the chunk gets the next serial, the
    // guard word at its end and the front of the allocated list.
    void *a = heap_alloc_tagged(5, "A.cpp(1)");
    HeapChunk *ca = chunk_of(a);
    CHECK(ca->size == 8 + HEAP_CHUNK_OVERHEAD);
    CHECK(reinterpret_cast<u8 *>(ca) + ca->size == g_arena + sizeof(g_arena));
    CHECK(*reinterpret_cast<u32 *>(reinterpret_cast<u8 *>(ca) + ca->size - 4) == HEAP_CHUNK_GUARD);
    CHECK(ca->serial == serial && g_heap_alloc_serial == serial + 1);
    CHECK(std::strcmp(ca->tag, "A.cpp(1)") == 0 && h->alloc_list == ca);
    CHECK(h->wilderness_size == full_wilderness() - ca->size);

    void *b = heap_alloc(16); // untagged
    void *c = heap_alloc(16);
    CHECK(chunk_of(b)->tag == 0 && chunk_of(c) < chunk_of(b) && chunk_of(b) < ca); // the heap fills top down
    CHECK(g_irq_depth == 0 && g_irq_max == 1);

    // b is between two allocated chunks: it goes to the free list with the freeing tag.
    heap_free(b);
    CHECK(list_len(h->free_list) == 1 && h->free_list == chunk_of(b));
    CHECK(std::strcmp(chunk_of(b)->tag, "Memory.cpp(103)") == 0);
    // c borders the wilderness: freeing it takes b (which starts where c ends) along, and both go back to it.
    heap_free(c);
    CHECK(h->free_list == 0 && h->wilderness_size == full_wilderness() - ca->size);

    // A pointer the heap did not hand out, or one freed already, is rejected and changes nothing.
    CHECK(heap_free_core(h, a, "x") == HEAP_OK);
    CHECK(heap_free_core(h, a, "x") == HEAP_ERROR_NOT_ALLOCATED && h->last_error == HEAP_ERROR_NOT_ALLOCATED);
    CHECK(h->wilderness_size == full_wilderness() && h->alloc_list == 0 && h->free_list == 0);
    CHECK(heap_free_core(h, 0, "x") == HEAP_ERROR_NULL_POINTER);
    CHECK(heap_free_core(0, a, "x") == HEAP_ERROR_NULL_HEAP);
    heap_free(0); // ignored
    CHECK(h->last_error == HEAP_ERROR_NULL_POINTER);
    CHECK(g_irq_depth == 0);
}

void test_best_fit()
{
    HeapHeader *h = header();
    void *big = heap_alloc(64);
    void *keep1 = heap_alloc(4);
    void *small = heap_alloc(32);
    void *keep2 = heap_alloc(4);
    heap_free(small);
    heap_free(big); // now the first on the free list
    CHECK(list_len(h->free_list) == 2);

    // The smallest free chunk that fits, not the first: 28 bytes fits both, takes the 32-byte one whole (its
    // remainder of 4 bytes is too small to split off).
    void *p = heap_alloc(28);
    CHECK(p == small && chunk_of(p)->size == 32 + HEAP_CHUNK_OVERHEAD);
    heap_free(p);

    // A remainder of at least a chunk header is split off and goes on the free list, tagged as the allocator's.
    void *q = heap_alloc(8);
    CHECK(q == small && chunk_of(q)->size == 8 + HEAP_CHUNK_OVERHEAD);
    HeapChunk *rem = reinterpret_cast<HeapChunk *>(reinterpret_cast<u8 *>(chunk_of(q)) + chunk_of(q)->size);
    CHECK(h->free_list == rem && rem->size == 24 && std::strcmp(rem->tag, "memory_manager.c(461)") == 0);
    heap_free(q); // merges with the remainder after it again
    CHECK(chunk_of(small)->size == 32 + HEAP_CHUNK_OVERHEAD);

    // A remainder of exactly 16 bytes is split off but can never be handed out: the smallest chunk is 20 bytes.
    void *r = heap_alloc(32 - 16); // 16 + 20 = 36 of the 52-byte chunk
    HeapChunk *dead = h->free_list;
    CHECK(r == small && dead->size == HEAP_CHUNK_HEADER);
    void *tiny = heap_alloc(0);
    CHECK(chunk_of(tiny) != dead && h->free_list->size >= HEAP_CHUNK_HEADER);

    heap_free(tiny);
    heap_free(r);
    heap_free(keep1);
    heap_free(keep2);
    CHECK(h->alloc_list == 0 && h->free_list == 0 && h->wilderness_size == full_wilderness());
}

void test_no_room()
{
    HeapHeader *h = header();
    CHECK(heap_alloc_tagged(sizeof(g_arena), "huge") == 0);
    CHECK(h->last_error == HEAP_ERROR_NO_ROOM && heap_get_error(g_heap_base) == HEAP_ERROR_NO_ROOM);
    void *ok = heap_alloc(4);
    CHECK(ok != 0 && h->last_error == HEAP_OK);
    heap_free(ok);
}

struct Tagged {
    int value;
};

void test_operators()
{
    HeapHeader *h = header();
    Tagged *t = new ("Tagged.cpp(9)") Tagged;
    CHECK(std::strcmp(chunk_of(t)->tag, "Tagged.cpp(9)") == 0);
    int *plain = new int[3];
    CHECK(h->alloc_list == chunk_of(plain) && chunk_of(plain)->tag == 0);
    delete[] plain;
    delete t;
    CHECK(h->alloc_list == 0 && h->wilderness_size == full_wilderness());
}

} // namespace

int main()
{
    test_create();
    test_alloc_free();
    test_best_fit();
    test_no_room();
    test_operators();
    return host_check_report("heap");
}
