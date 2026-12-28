#ifndef STUB_STDLIB_H
#define STUB_STDLIB_H
#include <stddef.h>
void * malloc(size_t);
void free(void *);
void * calloc(size_t, size_t);
void * realloc(void *, size_t);
int abs(int);
long labs(long);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
#endif
