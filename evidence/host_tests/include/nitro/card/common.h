/* Host-test stand-in for NitroSDK's nitro/card/common.h (tools/test_host_systems.py). The test's card holds the
 * backup in memory and scripts its result codes. */
#ifndef HOST_NITRO_CARD_COMMON_H
#define HOST_NITRO_CARD_COMMON_H

#include <nitro/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CARD_RESULT_SUCCESS = 0,
    CARD_RESULT_FAILURE,
    CARD_RESULT_INVALID_PARAM,
    CARD_RESULT_UNSUPPORTED,
    CARD_RESULT_TIMEOUT,
    CARD_RESULT_ERROR,
    CARD_RESULT_NO_RESPONSE,
    CARD_RESULT_CANCELED
} CARDResult;

/* A completion callback (the SDK's MIDmaCallback). */
typedef void (*MIDmaCallback)(void *arg);

void CARD_Init(void);
/* The backup lock: the SDK's lock counts the same owner's nested locks and frees the card at the last unlock. */
void CARD_LockBackup(u16 lock_id);
void CARD_UnlockBackup(u16 lock_id);
/* The result code of the last card call. */
CARDResult CARD_GetResultCode(void);

#ifdef __cplusplus
}
#endif

#endif
