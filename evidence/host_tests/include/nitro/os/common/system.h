/* Host-test stand-in for NitroSDK's nitro/os/common/system.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_SYSTEM_H
#define HOST_NITRO_OS_SYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

/* The IRQ state around a critical section; the test counts how deep it is. */
int OS_DisableInterrupts(void);
int OS_RestoreInterrupts(int state);

#ifdef __cplusplus
}
#endif

#endif
