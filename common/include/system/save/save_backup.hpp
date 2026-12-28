/* save_backup.hpp: the backup (save) device. */
#ifndef IOH_SAVE_BACKUP_HPP
#define IOH_SAVE_BACKUP_HPP

#include <nitro/types.h>

#include "common/types.h"

/* The backup job's state: the CARD lock id the file's calls lock the backup with, the last result
 * code and the ticks the last successful call took (the start tick while a call runs, and after one
 * fails). */
struct CardBackupJob {
    u16 lock_id;
    int result;
    u64 tick;
};
IOH_CHECK_OFFSET(CardBackupJob, result, 0x04);

IOH_CHECK_SIZE(CardBackupJob, 0x10);
IOH_CHECK_OFFSET(CardBackupJob, tick, 0x08);

extern CardBackupJob card_backup_job;

void save_device_init(void);
/* Blocking write / read: true on success, false on a card error. */
bool save_backup_program(u32 dst, const void *src, u32 len);
bool save_backup_read(u32 src, void *dst, u32 len);
/* Asynchronous write; save_backup_poll: 0 busy, 1 done, -1 card error. */
void save_backup_program_async(u32 dst, const void *src, u32 len);
int save_backup_poll(void);

#endif
