/* Host-test stand-in for NitroSDK's nitro/os.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_H
#define HOST_NITRO_OS_H

#include <nitro/os/common/printf.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Waits for the next V-blank; the test steps its input script instead. */
void OS_WaitVBlankIntr(void);

#ifdef __cplusplus
}
#endif

#endif
