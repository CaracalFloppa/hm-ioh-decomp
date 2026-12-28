/* Host-test stand-in for NitroSDK's nitro/os/common/spinLock.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_SPINLOCK_H
#define HOST_NITRO_OS_SPINLOCK_H

#include <nitro/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OS_LOCK_ID_ERROR (-3)

/* A free lock id, or OS_LOCK_ID_ERROR when none is left. */
s32 OS_GetLockID(void);

#ifdef __cplusplus
}
#endif

#endif
