/* Memory.hpp: the game heap's creation and its allocation API. common/heap.h (the allocator's
 * structures) includes it; C sources include it too. `tag` is the "<file>.cpp(<line>)" string
 * recorded in the chunk. The game's global operators new / new[] / delete / delete[] call it. */
#ifndef IOH_MEMORY_HPP
#define IOH_MEMORY_HPP

#include <stddef.h>

#ifdef __cplusplus
void heap_create_main(void);
void *heap_alloc(int size);
void *heap_alloc_tagged(int size, const char *tag);
void heap_free(void *ptr);

/* The tagged global operators (Memory.cpp): a real member allocates with `new ("File.cpp(line)") T`
 * / `new ("File.cpp(line)") T[n]`. */
void *operator new(size_t size, const char *tag);
void *operator new[](size_t size, const char *tag);
#endif

#endif
