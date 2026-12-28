/* memory_manager.c: the best-fit heap allocator under Memory.cpp's game heap: creating a heap in a
 * block, allocating from its free list or the top of its wilderness, and freeing back into the free
 * list with the neighbors merged. It is the game's one C file: its allocation tag reads
 * "memory_manager.c(461)", where every other file's names a .cpp. */
#include "system/heap/memory_manager.h"

#include <nitro/os/common/system.h>

// --------------------
// CONSTANTS
// --------------------

/* The header of the heap created in `block`: at its next HEAP_ALIGN boundary, as heap_create puts
 * it. */
#define HEAP_HEADER_OF(block)                                                                      \
    ((HeapHeader *)((u8 *)(block) + (HEAP_ALIGN - ((u32)(block) & (HEAP_ALIGN - 1)))))

// --------------------
// DATA
// --------------------

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c1c;

/* The serial the next allocated chunk gets. */
u32 g_heap_alloc_serial;

// --------------------
// FUNCTIONS
// --------------------

/* Create a heap in the block at `base`. The header sits at the first 4-byte boundary after `base`
 * (4 bytes in when `base` is aligned), its wilderness size is what is left after it, and the lists
 * and error start empty. Returns HEAP_OK, or HEAP_ERROR_NULL_HEAP for a null block and
 * HEAP_ERROR_NO_ROOM when the block cannot hold the header. */
int heap_create(HeapHeader *base, u32 size, const char *tag)
{
    HeapHeader *heap;
    u32 pad;

    if (base == 0)
        return HEAP_ERROR_NULL_HEAP;
    pad = HEAP_ALIGN - ((u32)base & (HEAP_ALIGN - 1));
    size -= pad;
    if (size < sizeof(HeapHeader))
        return HEAP_ERROR_NO_ROOM;
    heap = (HeapHeader *)((u8 *)base + pad);
    heap->wilderness_size = (size - sizeof(HeapHeader)) & ~3u;
    heap->alloc_list = 0;
    heap->free_list = 0;
    heap->create_tag = tag;
    heap->last_error = HEAP_OK;
    return HEAP_OK;
}

/* The last error the heap recorded; a null heap reports HEAP_ERROR_NULL_HEAP. */
int heap_get_error(HeapHeader *heap)
{
    if (heap == 0)
        return HEAP_ERROR_NULL_HEAP;
    return HEAP_HEADER_OF(heap)->last_error;
}

/* Allocate a chunk tagged `tag`, returning its user area. */
void *heap_alloc_tag(HeapHeader *heap, u32 size, const char *tag)
{
    HeapChunk *chunk = heap_alloc_core(HEAP_HEADER_OF(heap), size);

    if (chunk) {
        chunk->tag = tag;
        return chunk->data;
    }
    return 0;
}

/* Free the user area `ptr`, recording `tag`. */
void heap_free_ptr(HeapHeader *heap, void *ptr, const char *tag)
{
    heap_free_core(HEAP_HEADER_OF(heap), ptr, tag);
}

/* Allocate a chunk of at least `size` user bytes: the best-fitting free chunk, else a carve off the
 * top of the wilderness. The chunk gets the next serial and the HEAP_CHUNK_GUARD in its last
 * word. */
HeapChunk *heap_alloc_core(HeapHeader *heap, u32 size)
{
    int lock;
    u32 need;
    HeapChunk *chunk;

    lock = OS_DisableInterrupts();
    if (heap != 0) {
        need = (size + HEAP_ALIGN - 1) & ~(u32)(HEAP_ALIGN - 1);
        chunk = heap_best_fit_split(heap, need + HEAP_CHUNK_OVERHEAD);
        if (chunk == 0)
            chunk = heap_carve_from_top(heap, need + HEAP_CHUNK_OVERHEAD);
        if (chunk != 0) {
            chunk->serial = g_heap_alloc_serial++;
            chunk->next = 0;
            *(u32 *)((u8 *)chunk + chunk->size - sizeof(u32)) = HEAP_CHUNK_GUARD;
            chunk->next = heap->alloc_list;
            heap->alloc_list = chunk;
            heap->last_error = HEAP_OK;
            OS_RestoreInterrupts(lock);
            return chunk;
        }
        heap->last_error = HEAP_ERROR_NO_ROOM;
    }
    OS_RestoreInterrupts(lock);
    return 0;
}

/* Find the smallest free chunk that fits `size` and split the rest off it (when the rest could hold
 * a chunk header). */
HeapChunk *heap_best_fit_split(HeapHeader *heap, u32 size)
{
    HeapChunk *node = heap->free_list;
    HeapChunk *best = 0;
    HeapChunk *best_prev = 0;
    HeapChunk *prev = 0;

    while (node != 0) {
        if (node->size >= size) {
            if (best != 0) {
                if (best->size > node->size) {
                    best = node;
                    best_prev = prev;
                }
            } else {
                best = node;
                best_prev = prev;
            }
        }
        prev = node;
        node = node->next;
    }
    if (best != 0) {
        if (best_prev == 0)
            heap->free_list = best->next;
        else
            heap_list_unlink(best_prev, best);
        best->next = 0;
        if (best->size >= size + HEAP_CHUNK_HEADER) {
            HeapChunk *rem = (HeapChunk *)((u8 *)best + size);

            rem->next = 0;
            rem->size = best->size - size;
            rem->tag = "memory_manager.c(461)";
            rem->next = heap->free_list;
            heap->free_list = rem;
            best->size = size;
        }
    }
    return best;
}

/* Carve `size` bytes off the top of the wilderness. */
HeapChunk *heap_carve_from_top(HeapHeader *heap, u32 size)
{
    HeapChunk *chunk;

    if (heap->wilderness_size < size)
        return 0;
    heap->wilderness_size -= size;
    chunk = (HeapChunk *)((u8 *)heap + sizeof(HeapHeader) + heap->wilderness_size);
    chunk->size = size;
    return chunk;
}

/* Unlink `node` from the list where `prev` comes before it. */
void heap_list_unlink(HeapChunk *prev, HeapChunk *node)
{
    prev->next = node->next;
    node->next = 0;
}

/* Merge a freed chunk with its free neighbors: the free chunk right after it joins it; when a free
 * chunk ends right where it starts, that one takes it in and 0 is returned, else the chunk itself.
 */
HeapChunk *heap_free_merge(HeapHeader *heap, HeapChunk *chunk)
{
    u8 *chunk_end = (u8 *)chunk + chunk->size;
    HeapChunk *node = heap->free_list;
    HeapChunk *prev = 0;

    while (node != 0) {
        if ((u8 *)node == chunk_end) {
            if (prev == 0)
                heap->free_list = node->next;
            else
                heap_list_unlink(prev, node);
            node->next = 0;
            chunk->size += node->size;
            break;
        }
        prev = node;
        node = node->next;
    }
    node = heap->free_list;
    while (node != 0) {
        if ((u8 *)node + node->size == (u8 *)chunk) {
            node->size += chunk->size;
            return 0;
        }
        node = node->next;
    }
    return chunk;
}

/* Free the allocated chunk whose user area is `ptr` and return it to the free list (or the
 * wilderness, when it borders it). Returns HEAP_OK, or the error it records: HEAP_ERROR_NULL_HEAP,
 * HEAP_ERROR_NULL_POINTER, HEAP_ERROR_NOT_ALLOCATED. */
int heap_free_core(HeapHeader *heap, void *ptr, const char *tag)
{
    if (heap != 0) {
        int lock = OS_DisableInterrupts();

        if (ptr != 0) {
            HeapChunk *node = heap->alloc_list;
            HeapChunk *prev = 0;

            while (node != 0) {
                if (node->data == (u8 *)ptr) {
                    HeapChunk *merged;

                    if (prev == 0)
                        heap->alloc_list = node->next;
                    else
                        heap_list_unlink(prev, node);
                    node->next = 0;
                    merged = heap_free_merge(heap, node);
                    if (merged != 0) {
                        if ((u8 *)heap + sizeof(HeapHeader) + heap->wilderness_size ==
                            (u8 *)merged) {
                            heap->wilderness_size += merged->size;
                        } else {
                            merged->tag = tag;
                            merged->next = heap->free_list;
                            heap->free_list = merged;
                        }
                    }
                    OS_RestoreInterrupts(lock);
                    heap->last_error = HEAP_OK;
                    return HEAP_OK;
                }
                prev = node;
                node = node->next;
            }
            OS_RestoreInterrupts(lock);
            heap->last_error = HEAP_ERROR_NOT_ALLOCATED;
            return HEAP_ERROR_NOT_ALLOCATED;
        }
        OS_RestoreInterrupts(lock);
        heap->last_error = HEAP_ERROR_NULL_POINTER;
        return HEAP_ERROR_NULL_POINTER;
    }
    return HEAP_ERROR_NULL_HEAP;
}
