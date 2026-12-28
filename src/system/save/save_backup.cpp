/* save_backup.cpp: the backup (save) device. Its bring-up, the blocking write and read, and the
 * asynchronous write with its poll; each locks the CARD backup with card_backup_job's lock id and
 * records the result code and the elapsed ticks there. */
#include "system/save/save_backup.hpp"

#include <nitro/card/common.h>
#include <nitro/card/backup.h>
#include <nitro/card/eeprom.h>
#include <nitro/card/flash.h>
#include <nitro/card/fram.h>
#include <nitro/os/common/spinLock.h>
#include <nitro/os/common/printf.h>
#include <nitro/os/common/tick.h>

#include "system/save/save_data.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SAVE_BACKUP_TYPE 3 /* the type the game's card has: CARD_BACKUP_TYPE_FLASH_2MBITS */

// --------------------
// DATA
// --------------------

CardBackupJob card_backup_job;

/* The backup types the game knows, in the SDK's order. */
static const CARDBackupType card_backup_types[] = {
    CARD_BACKUP_TYPE_EEPROM_4KBITS,   CARD_BACKUP_TYPE_EEPROM_64KBITS,
    CARD_BACKUP_TYPE_EEPROM_512KBITS, CARD_BACKUP_TYPE_FLASH_2MBITS,
    CARD_BACKUP_TYPE_FLASH_4MBITS,    CARD_BACKUP_TYPE_FLASH_8MBITS,
    CARD_BACKUP_TYPE_FRAM_256KBITS,
};

// --------------------
// FUNCTIONS
// --------------------

/* Initialize the backup device: take an OS lock id (a lock-id error stops the game), publish
 * it as card_backup_job's lock id, identify the backup, then query the page and total size
 * and the device kind. */
void save_device_init(void)
{
    s32 lock_id;

    CARD_Init();
    lock_id = OS_GetLockID();
    if (lock_id == OS_LOCK_ID_ERROR)
        OS_Terminate();

    card_backup_job.lock_id = (u16)lock_id;
    CARD_LockBackup(card_backup_job.lock_id);
    /* Always the 2 Mbit flash: the EEPROM and FRAM branches of the reads and writes below never
     * run. */
    CARD_IdentifyBackup(card_backup_types[SAVE_BACKUP_TYPE]);
    CARD_UnlockBackup(card_backup_job.lock_id);

    CARD_GetBackupPageSize();
    CARD_GetBackupTotalSize();

    if (CARD_IsBackupEeprom())
        return;
    if (CARD_IsBackupFlash())
        return;
    CARD_IsBackupFram();
}

/* Write len bytes from src to card offset dst with the device's write-and-verify and wait for
 * it. True on success (card_backup_job.tick then holds the elapsed ticks), false on error. */
bool save_backup_program(u32 dst, const void *src, u32 len)
{
    bool result = true;

    CARD_LockBackup(card_backup_job.lock_id);
    card_backup_job.tick = OS_GetTick();

    if (CARD_IsBackupEeprom()) {
        CARD_WriteAndVerifyEepromAsync(dst, src, len, NULL, NULL);
    } else if (CARD_IsBackupFlash()) {
        CARD_WriteAndVerifyFlashAsync(dst, src, len, NULL, NULL);
    } else if (CARD_IsBackupFram()) {
        CARD_WriteAndVerifyFramAsync(dst, src, len, NULL, NULL);
    }
    CARD_WaitBackupAsync();
    card_backup_job.result = CARD_GetResultCode();
    if (card_backup_job.result != CARD_RESULT_SUCCESS) {
        result = false;
    } else {
        card_backup_job.tick = OS_GetTick() - card_backup_job.tick;
    }
    CARD_UnlockBackup(card_backup_job.lock_id);
    return result;
}

/* Read len bytes from card offset src to dst and wait for it; same contract as
 * save_backup_program. */
bool save_backup_read(u32 src, void *dst, u32 len)
{
    bool result = true;

    CARD_LockBackup(card_backup_job.lock_id);
    card_backup_job.tick = OS_GetTick();

    if (CARD_IsBackupEeprom()) {
        CARD_ReadEepromAsync(src, dst, len, NULL, NULL);
    } else if (CARD_IsBackupFlash()) {
        CARD_ReadFlashAsync(src, dst, len, NULL, NULL);
    } else if (CARD_IsBackupFram()) {
        CARD_ReadFramAsync(src, dst, len, NULL, NULL);
    }
    CARD_WaitBackupAsync();
    card_backup_job.result = CARD_GetResultCode();
    if (card_backup_job.result != CARD_RESULT_SUCCESS) {
        result = false;
    } else {
        card_backup_job.tick = OS_GetTick() - card_backup_job.tick;
    }
    CARD_UnlockBackup(card_backup_job.lock_id);
    return result;
}

/* Start an asynchronous write of len bytes from src to card offset dst (locked, start tick
 * stamped); save_backup_poll polls it. */
void save_backup_program_async(u32 dst, const void *src, u32 len)
{
    CARD_LockBackup(card_backup_job.lock_id);
    card_backup_job.tick = OS_GetTick();

    if (CARD_IsBackupEeprom()) {
        CARD_WriteAndVerifyEepromAsync(dst, src, len, NULL, NULL);
    } else if (CARD_IsBackupFlash()) {
        CARD_WriteAndVerifyFlashAsync(dst, src, len, NULL, NULL);
    } else if (CARD_IsBackupFram()) {
        CARD_WriteAndVerifyFramAsync(dst, src, len, NULL, NULL);
    }
}

/* Poll the asynchronous write: 0 while busy, 1 done (the elapsed ticks recorded), -1 on a
 * card error; either completion unlocks the backup. */
int save_backup_poll(void)
{
    int result = 0;

    if (CARD_TryWaitBackupAsync()) {
        card_backup_job.result = CARD_GetResultCode();
        if (card_backup_job.result != CARD_RESULT_SUCCESS) {
            result = -1;
        } else {
            card_backup_job.tick = OS_GetTick() - card_backup_job.tick;
            result = 1;
        }
        CARD_UnlockBackup(card_backup_job.lock_id);
    }
    return result;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216a458;
