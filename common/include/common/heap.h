/* The game's best-fit heap allocator over the main arena (docs/systems/heap.md).
 * heap_create_main creates the heap with heap_create over OS_GetArenaLo(MAIN); the public API is
 * heap_alloc, heap_alloc_tagged and heap_free.
 *
 * A request takes its size rounded up to HEAP_ALIGN and HEAP_CHUNK_OVERHEAD; the allocator stamps
 * HEAP_CHUNK_GUARD into the chunk's last word. */
#ifndef IOH_HEAP_H
#define IOH_HEAP_H

#include "common/types.h"

#include "system/heap/Memory.hpp"

typedef struct HeapChunk HeapChunk;

/* The heap's alignment: the header sits at the block's next 4-byte boundary (a whole 4 bytes in
 * when the block is already aligned), and requests round up to it. */
#define HEAP_ALIGN 4
/* A chunk's header (HeapChunk up to its user bytes), and all it holds besides them: the header and
 * the guard word. */
#define HEAP_CHUNK_HEADER 0x10
#define HEAP_CHUNK_OVERHEAD (HEAP_CHUNK_HEADER + 4)
/* The word at the end of every allocated chunk. */
#define HEAP_CHUNK_GUARD 0xFEEBDAED

/* HeapHeader::last_error, and what heap_create and heap_free_core return. */
enum HeapError {
    HEAP_OK,
    HEAP_ERROR_NULL_HEAP,
    /* the block cannot hold the header (heap_create), no chunk fits (heap_alloc_core) */
    HEAP_ERROR_NO_ROOM,
    HEAP_ERROR_NULL_POINTER,
    HEAP_ERROR_NOT_ALLOCATED, /* heap_free_core: the pointer is no allocated chunk's */
};

/* The heap's header (HEAP_ALIGN says where it sits in the block); the free bytes follow it, and
 * chunks are cut from their far end. */
typedef struct HeapHeader {
    u32 wilderness_size;    /* free bytes after the header; allocation carves from the top */
    HeapChunk *alloc_list;  /* live chunks, linked through chunk->next */
    HeapChunk *free_list;   /* free chunks, unsorted */
    const char *create_tag; /* the tag the heap was made with */
    s32 last_error;         /* a HeapError */
} HeapHeader;

IOH_CHECK_OFFSET(HeapHeader, wilderness_size, 0x00);
IOH_CHECK_OFFSET(HeapHeader, alloc_list, 0x04);
IOH_CHECK_OFFSET(HeapHeader, free_list, 0x08);
IOH_CHECK_OFFSET(HeapHeader, create_tag, 0x0C);
IOH_CHECK_OFFSET(HeapHeader, last_error, 0x10);
IOH_CHECK_SIZE(HeapHeader, 0x14);

/* An allocated or free chunk; the user pointer is `data`. */
struct HeapChunk {
    u32 size;        /* total bytes incl. this header and the guard */
    HeapChunk *next; /* alloc-list or free-list link */
    const char *tag; /* source tag recorded at alloc/free */
    u32 serial;      /* g_heap_alloc_serial at allocation */
    u8 data[1];      /* the user area, `size` less the overhead long; the guard follows it */
};

IOH_CHECK_OFFSET(HeapChunk, size, 0x00);
IOH_CHECK_OFFSET(HeapChunk, next, 0x04);
IOH_CHECK_OFFSET(HeapChunk, tag, 0x08);
IOH_CHECK_OFFSET(HeapChunk, serial, 0x0C);
IOH_CHECK_OFFSET(HeapChunk, data, 0x10);

#endif
