/* Host-test stand-in for NitroSDK's nitro/card/backup.h (tools/test_host_systems.py). */
#ifndef HOST_NITRO_CARD_BACKUP_H
#define HOST_NITRO_CARD_BACKUP_H

#include <nitro/card/common.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The backup device types, in the SDK's order (the values are the test's own). */
typedef enum {
    CARD_BACKUP_TYPE_NOT_USE = 0,
    CARD_BACKUP_TYPE_EEPROM_4KBITS,
    CARD_BACKUP_TYPE_EEPROM_64KBITS,
    CARD_BACKUP_TYPE_EEPROM_512KBITS,
    CARD_BACKUP_TYPE_FLASH_2MBITS,
    CARD_BACKUP_TYPE_FLASH_4MBITS,
    CARD_BACKUP_TYPE_FLASH_8MBITS,
    CARD_BACKUP_TYPE_FRAM_256KBITS
} CARDBackupType;

BOOL CARD_IdentifyBackup(CARDBackupType type);
u32 CARD_GetBackupPageSize(void);
u32 CARD_GetBackupTotalSize(void);
BOOL CARD_IsBackupEeprom(void);
BOOL CARD_IsBackupFlash(void);
BOOL CARD_IsBackupFram(void);
/* Waits for the running asynchronous backup call; TRUE when it succeeded. */
BOOL CARD_WaitBackupAsync(void);
/* TRUE once the running asynchronous backup call has finished (or none runs). */
BOOL CARD_TryWaitBackupAsync(void);

#ifdef __cplusplus
}
#endif

#endif
