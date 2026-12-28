/* MSL's stdio_api.h (vendor/msl-include) and the declaration its copy lacks: direct_io.c's unlocked reader
 * __fread, which fread calls. */
#ifndef STUB_STDIO_API_H
#define STUB_STDIO_API_H
#include "../../vendor/msl-include/stdio_api.h"
#ifdef __cplusplus
extern "C" {
#endif

size_t __fread(void* buffer, size_t size, size_t count, FILE* file);

#ifdef __cplusplus
}
#endif
#endif
