/* memory_manager.h: the best-fit heap allocator under Memory.cpp's game heap (common/heap.h has
 * its structures). memory_manager.c is a C file; its C++ callers see the declarations through
 * the extern "C" guard. A `heap` argument of heap_get_error, heap_alloc_tag and heap_free_ptr is
 * the block the heap was created in; they find the header in it, as heap_create puts it. */
#ifndef IOH_MEMORY_MANAGER_H
#define IOH_MEMORY_MANAGER_H

#include "common/heap.h"

#ifdef __cplusplus
extern "C" {
#endif
extern u32 g_heap_alloc_serial; /* the serial the next allocated chunk gets */

int heap_create(HeapHeader *base, u32 size, const char *tag);
int heap_get_error(HeapHeader *heap);
void *heap_alloc_tag(HeapHeader *heap, u32 size, const char *tag);
void heap_free_ptr(HeapHeader *heap, void *ptr, const char *tag);
HeapChunk *heap_alloc_core(HeapHeader *heap, u32 size);
HeapChunk *heap_best_fit_split(HeapHeader *heap, u32 size);
HeapChunk *heap_carve_from_top(HeapHeader *heap, u32 size);
void heap_list_unlink(HeapChunk *prev, HeapChunk *node);
HeapChunk *heap_free_merge(HeapHeader *heap, HeapChunk *chunk);
int heap_free_core(HeapHeader *heap, void *ptr, const char *tag);
#ifdef __cplusplus
}
#endif

#endif
