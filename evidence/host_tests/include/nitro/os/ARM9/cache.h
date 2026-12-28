/* Host-test stand-in for NitroSDK's nitro/os/ARM9/cache.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_CACHE_H
#define HOST_NITRO_OS_CACHE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Writes a range back from the data cache; nothing to do on the host. */
void DC_FlushRange(const void *start, unsigned long size);

#ifdef __cplusplus
}
#endif

#endif
