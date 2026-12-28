/* game_heap.hpp: the game heap as the host tests need it (tools/test_host_systems.py). Every new / delete of the
 * test program goes through it, the game's tagged forms (`new ("File.cpp(12)") T`) too. */
#ifndef GAME_HEAP_HPP
#define GAME_HEAP_HPP

#include <cstddef>
#include <cstdlib>

/* The game heap as the tests need it: heap_free_core frees only a pointer on its allocated list and rejects any
 * other (HEAP_ERROR_NOT_ALLOCATED), and a freed chunk keeps its user bytes. Freed blocks stay mapped here, so a
 * second delete[] of one reads what the DS would read. */
namespace {
void *g_allocated[4096];
int g_allocated_len;
int g_rejected_frees;

void *heap_alloc_model(std::size_t size)
{
    void *p = std::calloc(1, size ? size : 1);
    if (g_allocated_len == (int)(sizeof(g_allocated) / sizeof(g_allocated[0])))
        std::abort();
    g_allocated[g_allocated_len++] = p;
    return p;
}

void heap_free_model(void *p)
{
    if (!p)
        return;
    for (int i = 0; i < g_allocated_len; i++) {
        if (g_allocated[i] == p) {
            g_allocated[i] = g_allocated[--g_allocated_len];
            return;
        }
    }
    g_rejected_frees++;
}
} // namespace

void *operator new(std::size_t size) { return heap_alloc_model(size); }
void *operator new[](std::size_t size) { return heap_alloc_model(size); }
void operator delete(void *p) noexcept { heap_free_model(p); }
void operator delete[](void *p) noexcept { heap_free_model(p); }
void operator delete(void *p, std::size_t) noexcept { heap_free_model(p); }
void operator delete[](void *p, std::size_t) noexcept { heap_free_model(p); }
void *operator new(std::size_t size, const char *) { return heap_alloc_model(size); }
void *operator new[](std::size_t size, const char *) { return heap_alloc_model(size); }

#endif /* GAME_HEAP_HPP */
