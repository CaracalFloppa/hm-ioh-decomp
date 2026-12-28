/* Host-test stand-in for NitroSDK's nitro/card/fram.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_CARD_FRAM_H
#define HOST_NITRO_CARD_FRAM_H

#include <nitro/card/common.h>

#ifdef __cplusplus
extern "C" {
#endif

void CARD_ReadFramAsync(u32 src, void *dst, u32 len, MIDmaCallback callback, void *arg);
void CARD_WriteAndVerifyFramAsync(u32 dst, const void *src, u32 len, MIDmaCallback callback, void *arg);

#ifdef __cplusplus
}
#endif

#endif
