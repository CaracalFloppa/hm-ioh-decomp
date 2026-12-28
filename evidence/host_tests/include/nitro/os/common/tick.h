/* Host-test stand-in for NitroSDK's nitro/os/common/tick.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_TICK_H
#define HOST_NITRO_OS_TICK_H

#include <nitro/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef u64 OSTick;

/* The system tick; the test sets it. */
OSTick OS_GetTick(void);

#ifdef __cplusplus
}
#endif

#endif
