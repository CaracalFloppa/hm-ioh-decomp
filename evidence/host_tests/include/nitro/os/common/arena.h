/* Host-test stand-in for NitroSDK's nitro/os/common/arena.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_ARENA_H
#define HOST_NITRO_OS_ARENA_H

typedef enum {
    OS_ARENA_MAIN = 0,
    OS_ARENA_MAINEX = 1,
} OSArenaId;

#ifdef __cplusplus
extern "C" {
#endif

void *OS_GetArenaLo(OSArenaId id);
void *OS_GetArenaHi(OSArenaId id);

#ifdef __cplusplus
}
#endif

#endif
