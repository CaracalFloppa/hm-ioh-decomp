// host-test: src/system/save/save_backup.cpp src/system/save/save_data.cpp
/* save.cpp: the backup device and the save slots (docs/systems/save-device.md), over a 2 Mbit flash held in
 * memory whose result codes and completion times the test scripts. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstdlib>
#include <cstring>

#include <nitro/card/common.h> /* before backup.h, which uses its types */
#include <nitro/card/backup.h>
#include <nitro/card/eeprom.h>
#include <nitro/card/flash.h>
#include <nitro/card/fram.h>
#include <nitro/os/common/printf.h>
#include <nitro/os/common/spinLock.h>
#include <nitro/os/common/tick.h>

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/wifi/friend_roster.hpp"
#include "system/heap/Memory.hpp"
#include "system/save/save_backup.hpp"
#include "system/save/save_data.hpp"

template <class T> T *Singleton<T>::s_instance;

namespace {

const u32 BACKUP_SIZE = 0x40000; /* 2 Mbit */
const u16 GAME_LOCK_ID = 0x45;
const OSTick CALL_TICKS = 100; /* the ticks each backup call takes in the model */

/* The card: the backup's bytes (an erased flash reads 0xFF), the SDK's backup lock (an owner's nested locks count,
 * the last unlock frees it), one asynchronous call at a time. */
u8 g_backup[BACKUP_SIZE];
CARDBackupType g_type;
int g_identified;
u16 g_lock_owner;
int g_lock_ref;
int g_lock_errors;
CARDResult g_result;       /* the last finished call's code */
CARDResult g_next_result;  /* what the next call finishes with */
int g_pending;             /* a call runs */
int g_polls_to_finish;     /* CARD_TryWaitBackupAsync answers FALSE this many more times */
int g_reads, g_writes;
int g_eeprom_or_fram_calls;
OSTick g_tick;
s32 g_lock_id_answer = GAME_LOCK_ID;
int g_terminated;

/* The game heap: the live blocks heap_alloc handed out. */
void *g_live[64];
int g_live_count;

void card_reset()
{
    std::memset(g_backup, 0xff, sizeof(g_backup));
    g_lock_owner = 0;
    g_lock_ref = 0;
    g_lock_errors = 0;
    g_result = CARD_RESULT_SUCCESS;
    g_next_result = CARD_RESULT_SUCCESS;
    g_pending = 0;
    g_polls_to_finish = 0;
    g_reads = g_writes = 0;
    g_tick = 1000;
}

void call_start(int write, u32 offset, const void *src, void *dst, u32 len)
{
    CHECK(g_lock_ref > 0); /* every backup call runs under the game's lock */
    CHECK(!g_pending);
    CHECK(offset + len <= BACKUP_SIZE);
    g_pending = 1;
    if (g_next_result == CARD_RESULT_SUCCESS) {
        if (write)
            std::memcpy(g_backup + offset, src, len);
        else
            std::memcpy(dst, g_backup + offset, len);
    }
    (write ? g_writes : g_reads)++;
}

void call_finish()
{
    if (!g_pending)
        return;
    g_pending = 0;
    g_tick += CALL_TICKS;
    g_result = g_next_result;
}

} // namespace

/* The NitroSDK calls the two files make. */
extern "C" {
void CARD_Init(void) {}

void CARD_LockBackup(u16 lock_id)
{
    if (g_lock_ref && g_lock_owner != lock_id)
        g_lock_errors++; /* another owner: the SDK would sleep until it unlocks */
    g_lock_owner = lock_id;
    g_lock_ref++;
}

void CARD_UnlockBackup(u16 lock_id)
{
    if (!g_lock_ref || g_lock_owner != lock_id) {
        g_lock_errors++; /* the SDK panics */
        return;
    }
    g_lock_ref--;
}

CARDResult CARD_GetResultCode(void) { return g_result; }

BOOL CARD_IdentifyBackup(CARDBackupType type)
{
    g_type = type;
    g_identified++;
    return TRUE;
}

u32 CARD_GetBackupPageSize(void) { return 256; }
u32 CARD_GetBackupTotalSize(void) { return BACKUP_SIZE; }
CARDBackupType CARD_GetCurrentBackupType(void) { return g_type; }

BOOL CARD_WaitBackupAsync(void)
{
    call_finish();
    return g_result == CARD_RESULT_SUCCESS;
}

BOOL CARD_TryWaitBackupAsync(void)
{
    if (g_pending && g_polls_to_finish > 0) {
        g_polls_to_finish--;
        return FALSE;
    }
    call_finish();
    return TRUE;
}

/* Every backup read and write of the SDK's inline functions comes here: a read of any device (the source is the
 * backup offset), the flash's write-and-verify (CARD_REQ_WRITE_BACKUP) and the EEPROM / FRAM's program-and-verify
 * (CARD_REQ_PROGRAM_BACKUP, which a flash game never sends). */
BOOL CARDi_RequestStreamCommand(u32 src, u32 dst, u32 len, MIDmaCallback, void *, BOOL, CARDRequest req_type, int,
                                CARDRequestMode)
{
    if (!CARD_IsBackupFlash() || req_type == CARD_REQ_PROGRAM_BACKUP) {
        g_eeprom_or_fram_calls++;
        return TRUE;
    }
    if (req_type == CARD_REQ_READ_BACKUP)
        call_start(0, src, 0, reinterpret_cast<void *>(dst), len);
    else
        call_start(1, dst, reinterpret_cast<const void *>(src), 0, len);
    return TRUE;
}

s32 OS_GetLockID(void) { return g_lock_id_answer; }
void OS_Terminate(void) { g_terminated++; }
OSTick OS_GetTick(void) { return g_tick; }
}

void *heap_alloc(int size)
{
    void *p = std::calloc(1, size);
    CHECK(g_live_count < 64);
    g_live[g_live_count++] = p;
    return p;
}

void heap_free(void *ptr)
{
    for (int i = 0; i < g_live_count; i++) {
        if (g_live[i] == ptr) {
            g_live[i] = g_live[--g_live_count];
            std::free(ptr);
            return;
        }
    }
    CHECK(!"heap_free of a block heap_alloc did not hand out");
}

/* The game objects the save copies, with only what the save reads. */
namespace {
GameDate g_today;
u32 g_stats[0x400];
}

void game_date_get(GameDate *out) { *out = g_today; }

AnimalRecord::AnimalRecord() {}
AnimalRecord::~AnimalRecord() {}
AnimalEventGroupSlots::AnimalEventGroupSlots() {}
AnimalEventGroupSlots::~AnimalEventGroupSlots() {}
WildDogRecord::WildDogRecord() {}
EggRecord::EggRecord() {}
EggRecord::~EggRecord() {}
GameState::GameState() {}
GameState::~GameState() {}
u32 GameState::stat_get(int id) { return g_stats[id]; }
u8 GameState::inhabitants_come_count() { return 7; }
int GameState::animal_category_count(int category) { return category == ANIMAL_CALF ? 2 : 0; }
u8 GameState::development_score() { return 9; }
u32 GameState::inhabitant_friendship_get(int npc) { return npc == NPC_CHILD ? 300 : 0; }
bool GameState::has_animal(AnimalType type) { return animal_serial_by_type(type) != -1; }
int GameState::animal_serial_by_type(AnimalType type)
{
    return type == ANIMAL_DOG ? 3 : -1; /* the test's farm has a dog in record 3 and no horse */
}
bool GameState::is_ready() { return true; }
int GameState::save_size() { return save_end - &init_state; }
u8 *GameState::save_data() { return &init_state; }
u8 *GameState::save_data_for_load() { return &init_state; }

FriendRoster::FriendRoster() {}
FriendRoster::~FriendRoster() {}
DWCUserData *FriendRoster::save_block() { return &user_data; }
void FriendRoster::restore(const u8 *src) { std::memcpy(&user_data, src, FRIEND_ROSTER_SAVE_SIZE); }

RecordsObject::RecordsObject() {}
RecordsObject::~RecordsObject() {}
u8 *RecordsObject::save_block() { return reinterpret_cast<u8 *>(this) + 4; }
void RecordsObject::save_block_load(const u8 *src) { std::memcpy(reinterpret_cast<u8 *>(this) + 4, src, 0xab0); }

namespace {

GameState g_state;
FriendRoster g_roster;
RecordsObject g_records;

const u32 SLOT0_MAIN = 0x00000, SLOT1_MAIN = 0x20000, SLOT0_WIFI = 0x10000, SLOT1_WIFI = 0x30000;

void fill_live_game(u8 seed)
{
    u8 *state = g_state.save_data();
    for (int i = 0; i < g_state.save_size(); i++)
        state[i] = (u8)(seed + i * 7);
    std::strcpy(g_state.player_name, "Pete");
    std::strcpy(g_state.ranch_name, "Hill");
    g_state.animals[3].friendship_x10 = 1234;
    std::strcpy(g_state.animals[3].name, "Rex");
    u8 *roster = reinterpret_cast<u8 *>(g_roster.save_block());
    for (int i = 0; i < FRIEND_ROSTER_SAVE_SIZE; i++)
        roster[i] = (u8)(seed ^ i);
    u8 *records = g_records.save_block();
    for (int i = 0; i < 0xab0; i++)
        records[i] = (u8)(seed + 3 * i);
}

/* A page on the card is whole: its tag and its checksum over the page with the checksum field read as 0. */
bool page_valid(u32 offset, u32 size, const char *tag)
{
    static u8 copy[SAVE_MAIN_PAGE_SIZE];
    std::memcpy(copy, g_backup + offset, size);
    if (std::memcmp(copy, tag, SAVE_TAG_SIZE) != 0)
        return false;
    u16 stored = copy[SAVE_CHECKSUM_OFFSET] | copy[SAVE_CHECKSUM_OFFSET + 1] << 8;
    copy[SAVE_CHECKSUM_OFFSET] = copy[SAVE_CHECKSUM_OFFSET + 1] = 0;
    return stored == save_checksum16(copy, size);
}

/* Steps the save job until it finishes (at most `limit` steps); the last step's result. */
int run_job(int limit)
{
    int result = SAVE_JOB_RESULT_RUNNING;
    for (int i = 0; i < limit && result == SAVE_JOB_RESULT_RUNNING; i++)
        result = save_job_update();
    return result;
}

void test_device_init()
{
    card_reset();
    save_device_init();
    CHECK(g_identified == 1 && g_type == CARD_BACKUP_TYPE_FLASH_2MBITS);
    CHECK(card_backup_job.lock_id == GAME_LOCK_ID);
    CHECK(g_lock_ref == 0 && g_lock_errors == 0);
    CHECK(g_terminated == 0);

    // No lock id left: the game stops (OS_Terminate does not return on the DS).
    g_lock_id_answer = OS_LOCK_ID_ERROR;
    save_device_init();
    CHECK(g_terminated == 1);
    g_lock_id_answer = GAME_LOCK_ID;
    save_device_init();
}

void test_blocking_calls()
{
    card_reset();
    const char text[] = "backup bytes";
    char back[sizeof(text)] = {};

    CHECK(save_backup_program(0x100, text, sizeof(text)) == TRUE);
    CHECK(card_backup_job.tick == CALL_TICKS); /* the elapsed ticks */
    CHECK(save_backup_read(0x100, back, sizeof(back)) == TRUE);
    CHECK(std::memcmp(back, text, sizeof(text)) == 0);
    CHECK(g_lock_ref == 0 && g_lock_errors == 0);
    CHECK(g_eeprom_or_fram_calls == 0);

    // A failed read: FALSE, the code kept, the start tick left in tick (not an elapsed time), the lock freed.
    g_next_result = CARD_RESULT_TIMEOUT;
    OSTick start = g_tick;
    CHECK(save_backup_read(0x100, back, sizeof(back)) == FALSE);
    CHECK(card_backup_job.result == CARD_RESULT_TIMEOUT);
    CHECK(card_backup_job.tick == start);
    CHECK(g_lock_ref == 0);
    CHECK(save_backup_program(0x100, text, sizeof(text)) == FALSE);
    CHECK(g_lock_ref == 0);
}

void test_async_write()
{
    card_reset();
    const char text[] = "async";

    save_backup_program_async(0x200, text, sizeof(text));
    CHECK(g_lock_ref == 1); /* held until the poll sees the end */
    g_polls_to_finish = 2;
    CHECK(save_backup_poll() == 0);
    CHECK(save_backup_poll() == 0);
    CHECK(g_lock_ref == 1);
    CHECK(save_backup_poll() == 1);
    CHECK(g_lock_ref == 0);
    CHECK(card_backup_job.tick == CALL_TICKS);
    CHECK(std::memcmp(g_backup + 0x200, text, sizeof(text)) == 0);

    // With no call running the poll reports done at once, and unlocks a lock it does not hold: the SDK panics.
    CHECK(save_backup_poll() == 1);
    CHECK(g_lock_errors == 1);
    g_lock_errors = 0;

    // A failed write: -1, the lock freed.
    g_next_result = CARD_RESULT_ERROR;
    save_backup_program_async(0x200, text, sizeof(text));
    CHECK(save_backup_poll() == -1);
    CHECK(card_backup_job.result == CARD_RESULT_ERROR);
    CHECK(g_lock_ref == 0);

    // A write nobody polls to its end keeps the lock: a blocking call after it nests inside it and the backup
    // stays locked by the game's id when that call returns.
    g_next_result = CARD_RESULT_SUCCESS;
    save_backup_program_async(0x200, text, sizeof(text));
    g_pending = 0; /* the write finished on the card; no poll saw it */
    char back[sizeof(text)];
    CHECK(save_backup_read(0x200, back, sizeof(back)) == TRUE);
    CHECK(g_lock_ref == 1);
}

void test_save_and_load()
{
    card_reset();
    std::memset(&save_job, 0, sizeof(save_job));
    g_today.year = 2;
    g_today.season = 3;
    g_today.day = 29;
    fill_live_game(0x11);
    static u8 expect_state[SAVE_GAME_STATE_SIZE];
    std::memcpy(expect_state, g_state.save_data(), sizeof(expect_state));

    save_job_start(1);
    CHECK(save_job_update() == SAVE_JOB_RESULT_RUNNING);
    CHECK(save_job_is_busy() == 1);
    CHECK(g_live_count == 1); /* the main page's buffer */
    CHECK(run_job(20) == SAVE_JOB_RESULT_WRITTEN);
    CHECK(save_job_is_busy() == 0);
    CHECK(g_live_count == 0 && g_lock_ref == 0);
    // The finished job answers WRITTEN until the next start.
    CHECK(save_job_update() == SAVE_JOB_RESULT_WRITTEN);

    // Slot 1's pages sit at 0x20000 (main) and 0x30000 (Wi-Fi data); slot 0's are untouched (erased).
    CHECK(page_valid(SLOT1_MAIN, SAVE_MAIN_PAGE_SIZE, "DSFARM2_GAMEDATA_001_READYGO"));
    CHECK(page_valid(SLOT1_WIFI, SAVE_WIFI_PAGE_SIZE, "DSFARM2_WI-FIDATA_01_ALREADY"));
    CHECK(g_backup[SLOT0_MAIN] == 0xff && g_backup[SLOT0_WIFI] == 0xff);

    // The record the diary lists.
    SaveSlotRecord rec;
    CHECK(save_slot_record_read(1, &rec, sizeof(rec)) == SAVE_LOAD_OK);
    CHECK(rec.status == SAVE_SLOT_SAVED);
    CHECK(rec.year == 2 && rec.season == 3 && rec.day == 29);
    CHECK(std::strcmp(rec.player_name, "Pete") == 0 && std::strcmp(rec.ranch_name, "Hill") == 0);
    CHECK(rec.summary.inhabitants_come == 7 && rec.summary.cow_count == 2 && rec.summary.sheep_count == 0);
    CHECK(rec.summary.dog_friendship == 123 && rec.summary.horse_friendship == 0);
    CHECK(std::strcmp(rec.summary.dog_name, "Rex") == 0 && rec.summary.horse_name[0] == 0);
    CHECK(g_live_count == 0 && save_job_is_busy() == 0);

    // Load: the state, the roster and the records come back.
    fill_live_game(0x99);
    CHECK(save_slot_load(1) == SAVE_LOAD_OK);
    CHECK(std::memcmp(g_state.save_data(), expect_state, sizeof(expect_state)) == 0);
    CHECK(save_job_is_busy() == 0 && g_live_count == 0);

    // An erased slot has no tag: -1, nothing applied, the Wi-Fi data page not read.
    int reads = g_reads;
    CHECK(save_slot_load(0) == SAVE_LOAD_BAD_TAG);
    CHECK(g_reads == reads + 1);
    CHECK(save_slot_record_read(0, &rec, sizeof(rec)) == SAVE_LOAD_BAD_TAG);

    // One flipped byte anywhere in the main page fails the checksum, also for the record alone; the state stays.
    g_backup[SLOT1_MAIN + 0x8000] ^= 1;
    fill_live_game(0x55);
    std::memcpy(expect_state, g_state.save_data(), sizeof(expect_state));
    CHECK(save_slot_record_read(1, &rec, sizeof(rec)) == SAVE_LOAD_BAD_CHECKSUM);
    CHECK(save_slot_load(1) == SAVE_LOAD_BAD_CHECKSUM);
    CHECK(std::memcmp(g_state.save_data(), expect_state, sizeof(expect_state)) == 0);
    g_backup[SLOT1_MAIN + 0x8000] ^= 1;

    // A card that does not read: -3, busy cleared, no buffer left.
    g_next_result = CARD_RESULT_TIMEOUT;
    CHECK(save_slot_load(1) == SAVE_LOAD_CARD_ERROR);
    CHECK(save_job_is_busy() == 0 && g_live_count == 0 && g_lock_ref == 0);
    g_next_result = CARD_RESULT_SUCCESS;
}

void test_damaged_wifi_page()
{
    card_reset();
    std::memset(&save_job, 0, sizeof(save_job));
    fill_live_game(0x21);
    save_job_start(0);
    CHECK(run_job(20) == SAVE_JOB_RESULT_WRITTEN);
    static u8 saved_state[SAVE_GAME_STATE_SIZE];
    std::memcpy(saved_state, g_state.save_data(), sizeof(saved_state));

    // The Wi-Fi data page fails its checksum: -2 and wifi_page_corrupt, but the main page is already applied.
    g_backup[SLOT0_WIFI + 0x100] ^= 0x40;
    fill_live_game(0x77);
    u8 roster_before[FRIEND_ROSTER_SAVE_SIZE];
    std::memcpy(roster_before, g_roster.save_block(), sizeof(roster_before));
    CHECK(save_slot_load(0) == SAVE_LOAD_BAD_CHECKSUM);
    CHECK(save_job.wifi_page_corrupt == 1);
    CHECK(std::memcmp(g_state.save_data(), saved_state, sizeof(saved_state)) == 0);
    CHECK(std::memcmp(g_roster.save_block(), roster_before, sizeof(roster_before)) == 0);

    // The repair writes an empty page (tag and checksum) and leaves the roster in memory as it was; wifi_page_corrupt
    // stays set (only a Wi-Fi data page load clears it), also when the next load fails on its main page.
    CHECK(save_wifi_page_init(0) != 0);
    CHECK(page_valid(SLOT0_WIFI, SAVE_WIFI_PAGE_SIZE, "DSFARM2_WI-FIDATA_00_ALREADY"));
    CHECK(std::memcmp(g_roster.save_block(), roster_before, sizeof(roster_before)) == 0);
    CHECK(save_job.wifi_page_corrupt == 1);
    CHECK(save_slot_load(1) == SAVE_LOAD_BAD_TAG);
    CHECK(save_job.wifi_page_corrupt == 1);
    CHECK(save_wifi_page_load(0) == SAVE_LOAD_OK);
    CHECK(save_job.wifi_page_corrupt == 0);
    CHECK(g_live_count == 0 && save_job_is_busy() == 0);
}

void test_job_failures()
{
    // The probe read fails: CARD_ERROR at once with busy still set; the next step clears busy; nothing allocated.
    card_reset();
    std::memset(&save_job, 0, sizeof(save_job));
    save_job_start(0);
    g_next_result = CARD_RESULT_NO_RESPONSE;
    CHECK(save_job_update() == SAVE_JOB_RESULT_CARD_ERROR);
    CHECK(save_job_is_busy() == 1);
    CHECK(save_job_update() == SAVE_JOB_RESULT_CARD_ERROR);
    CHECK(save_job_is_busy() == 0);
    CHECK(g_writes == 0 && g_live_count == 0 && g_lock_ref == 0);

    // The main page's write fails: RUNNING on the failing poll (the buffer freed), then CARD_ERROR with busy
    // cleared; the Wi-Fi data page is not written.
    card_reset();
    save_job_start(0);
    CHECK(save_job_update() == SAVE_JOB_RESULT_RUNNING);
    g_next_result = CARD_RESULT_ERROR;
    CHECK(save_job_update() == SAVE_JOB_RESULT_RUNNING);
    CHECK(g_live_count == 0 && g_lock_ref == 0);
    CHECK(save_job_update() == SAVE_JOB_RESULT_CARD_ERROR);
    CHECK(save_job_is_busy() == 0);
    CHECK(g_writes == 1);
    CHECK(save_job_update() == SAVE_JOB_RESULT_CARD_ERROR); /* until the next start */

    // A Wi-Fi-data-only job writes that page alone.
    card_reset();
    fill_live_game(0x31);
    save_job_start_wifi_page(1);
    CHECK(run_job(20) == SAVE_JOB_RESULT_WRITTEN);
    CHECK(g_writes == 1);
    CHECK(page_valid(SLOT1_WIFI, SAVE_WIFI_PAGE_SIZE, "DSFARM2_WI-FIDATA_01_ALREADY"));
    CHECK(g_backup[SLOT1_MAIN] == 0xff);
    CHECK(save_job_wifi_update() == SAVE_JOB_RESULT_WRITTEN);
}

void test_checksum_and_affection()
{
    static u8 ones[300];
    std::memset(ones, 0xff, sizeof(ones));
    CHECK(save_checksum16(ones, sizeof(ones)) == (u16)(300 * 0xff)); /* the sum wraps at 16 bits */
    CHECK(save_checksum16(ones, 0) == 0);

    g_state.animals[3].friendship_x10 = 10000;
    CHECK(animal_friendship_by_type(ANIMAL_DOG) == 1000);
    g_state.animals[3].friendship_x10 = 9;
    CHECK(animal_friendship_by_type(ANIMAL_DOG) == 0);
    CHECK(animal_friendship_by_type(ANIMAL_HORSE) == 0);
}

} // namespace

int main()
{
    test_device_init();
    test_blocking_calls();
    test_async_write();
    test_save_and_load();
    test_damaged_wifi_page();
    test_job_failures();
    test_checksum_and_affection();
    return host_check_report("save");
}
