/* Host-test stand-in for NitroSDK's nitro/card/flash.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_CARD_FLASH_H
#define HOST_NITRO_CARD_FLASH_H

#include <nitro/card/common.h>

#ifdef __cplusplus
extern "C" {
#endif

void CARD_ReadFlashAsync(u32 src, void *dst, u32 len, MIDmaCallback callback, void *arg);
void CARD_WriteAndVerifyFlashAsync(u32 dst, const void *src, u32 len, MIDmaCallback callback, void *arg);

#ifdef __cplusplus
}
#endif

#endif
