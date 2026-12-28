/* Host-test stand-in for NitroSDK's nitro/mi/memory.h (tools/test_host_systems.py): the byte copy and fill. */
#ifndef HOST_NITRO_MI_MEMORY_H
#define HOST_NITRO_MI_MEMORY_H

#include <string.h>

#include <nitro/types.h>

static inline void MI_CpuCopy8(const void *src, void *dst, u32 size) { memcpy(dst, src, size); }
static inline void MI_CpuFill8(void *dst, u8 data, u32 size) { memset(dst, data, size); }

#endif
