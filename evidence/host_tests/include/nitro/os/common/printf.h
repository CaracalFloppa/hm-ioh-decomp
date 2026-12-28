/* Host-test stand-in for NitroSDK's nitro/os/common/printf.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_OS_PRINTF_H
#define HOST_NITRO_OS_PRINTF_H

#ifdef __cplusplus
extern "C" {
#endif

/* Stops the program; the test records the call and returns. */
void OS_Terminate(void);

#ifdef __cplusplus
}
#endif

#endif
