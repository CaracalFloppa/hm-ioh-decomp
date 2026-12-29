/* save_data.hpp: the save slots' pages, the slot record and the save job (docs/systems/save-
 * device.md; the backup device itself is save_backup.cpp). */
#ifndef IOH_SAVE_DATA_HPP
#define IOH_SAVE_DATA_HPP

#include "common/animal_types.hpp"
#include "common/types.h"

#define SAVE_MAIN_PAGE_SIZE 0xCA00
#define SAVE_WIFI_PAGE_SIZE 0x1400
#define SAVE_PAGE_HEADER_SIZE 0x28
#define SAVE_TAG_SIZE 0x20
#define SAVE_CHECKSUM_OFFSET 0x26
#define SAVE_RECORD_HEADER_SIZE 0x70
#define SAVE_RECORD_AREA_SIZE 0xC9D8 /* main page - page header */
#define SAVE_GAME_STATE_SIZE 0xC915  /* GameState without its virtual table pointer */
#define SAVE_SUB_DIARY_SIZE 0x48
#define SAVE_SLOT_COUNT 2
#define SAVE_PAGE_COUNT 4 /* the slots' main pages, then their Wi-Fi data pages */

/* What reading a page gives (save_slot_load, save_wifi_page_load, save_slot_record_read). */
enum SaveLoadResult {
    SAVE_LOAD_OK = 0,
    SAVE_LOAD_BAD_TAG = -1, /* no slot tag: an empty slot (the diary shows it as new) */
    SAVE_LOAD_BAD_CHECKSUM = -2,
    SAVE_LOAD_CARD_ERROR = -3, /* the backup device did not read */
};

/* save_job_update's step result.
 * - WRITTEN means every page requested by this job completed (a roster-only job requests only the
 *   Wi-Fi page).
 * - A failed probe reports CARD_ERROR immediately before SAVE_JOB_ERROR clears busy on the next
 *   step.
 * - A failed asynchronous write poll reports RUNNING once, then CARD_ERROR on the SAVE_JOB_ERROR
 *   cleanup step with busy cleared. */
enum SaveJobResult {
    SAVE_JOB_RESULT_RUNNING = 0,
    SAVE_JOB_RESULT_WRITTEN = 1, /* every page requested by this job completed */
    SAVE_JOB_RESULT_CARD_ERROR = -1,
};

struct SavePageHeader {
    char tag[SAVE_TAG_SIZE];
    /* Always 0: save_job_update clears the page before it copies the tag and sets the checksum; no
     * load reads it. */
    u8 reserved[6];
    u16 checksum;
};
IOH_CHECK_OFFSET(SavePageHeader, tag, 0x00);
IOH_CHECK_OFFSET(SavePageHeader, reserved, 0x20);
IOH_CHECK_OFFSET(SavePageHeader, checksum, 0x26);

enum SaveJobState {
    SAVE_JOB_PROGRAM_MAIN = 0,
    SAVE_JOB_POLL_MAIN = 1,
    SAVE_JOB_PROGRAM_WIFI = 2,
    SAVE_JOB_POLL_WIFI = 3,
    SAVE_JOB_DONE = 4,
    SAVE_JOB_ERROR = 5
};

/* A save slot's summary as the diary's upper screen draws it (SubDiary.cpp; the live game's is
 * built by SaveSlotSummary::build). */
struct SaveSlotSummary {
    u8 inhabitants_come; /* inhabitants_come_count */
    u8 spouse;           /* STAT_SPOUSE: the spouse, NPC_NONE when unmarried */
    s8 child_is_girl;    /* STAT_CHILD_IS_GIRL, 0 without a child */
    u8 cow_count;
    u8 sheep_count;
    u8 chicken_count;
    u8 development_score;
    u16 spouse_friendship; /* the spouse's friendship points, 0 unmarried */
    u16 child_friendship;
    u16 dog_friendship; /* animal_friendship_by_type, 0 without one */
    u16 horse_friendship;
    u32 money;
    char child_name[13];
    char dog_name[13];
    char horse_name[13];
    char island_name[13];

    /* The live game's summary: the spouse and child with their friendship points, the dog's and
     * horse's names and friendship points, the money and the island's name; returns this. */
    SaveSlotSummary *build();
};
IOH_CHECK_OFFSET(SaveSlotSummary, spouse_friendship, 0x08);
IOH_CHECK_OFFSET(SaveSlotSummary, inhabitants_come, 0x00);
IOH_CHECK_OFFSET(SaveSlotSummary, spouse, 0x01);
IOH_CHECK_OFFSET(SaveSlotSummary, child_is_girl, 0x02);
IOH_CHECK_OFFSET(SaveSlotSummary, cow_count, 0x03);
IOH_CHECK_OFFSET(SaveSlotSummary, sheep_count, 0x04);
IOH_CHECK_OFFSET(SaveSlotSummary, chicken_count, 0x05);
IOH_CHECK_OFFSET(SaveSlotSummary, development_score, 0x06);
IOH_CHECK_OFFSET(SaveSlotSummary, child_friendship, 0x0A);
IOH_CHECK_OFFSET(SaveSlotSummary, dog_friendship, 0x0C);
IOH_CHECK_OFFSET(SaveSlotSummary, horse_friendship, 0x0E);
IOH_CHECK_OFFSET(SaveSlotSummary, child_name, 0x14);
IOH_CHECK_OFFSET(SaveSlotSummary, dog_name, 0x21);
IOH_CHECK_OFFSET(SaveSlotSummary, horse_name, 0x2E);

/* SaveSlotRecord::status. */
enum SaveSlotStatus { SAVE_SLOT_EMPTY, SAVE_SLOT_SAVED, SAVE_SLOT_CORRUPTED };

#define SAVE_NAME_SIZE 13 /* a slot record's player and ranch names: 12 characters and the 0 */

struct SaveSlotRecord {
    u8 zero_00;
    u8 status;         /* SaveSlotStatus (Diary.cpp, DiaryLabel.cpp) */
    u8 player_is_girl; /* STAT_PLAYER_IS_GIRL: the slot's character portrait */
    s8 season;         /* 0..3 */
    s8 day;            /* 0..29 */
    u32 year;          /* GameDate::year, 0-based (shown + 1, capped at 255) */
    char player_name[SAVE_NAME_SIZE];
    char ranch_name[SAVE_NAME_SIZE];
    SaveSlotSummary summary;

    /* Fill the record from the live game (the date, the player's gender, both names, the diary
     * summary) and copy the GameState payload after it; `size` (the record area's) is not read. */
    void build(int size);
};
IOH_CHECK_OFFSET(SaveSlotRecord, zero_00, 0x00);

/* A slot record with the GameState payload that follows it. */
struct SaveSlotRecordArea {
    SaveSlotRecord record;
    u8 payload[SAVE_GAME_STATE_SIZE];

    /* Copy the stored GameState payload back over the live state; its argument is not read. */
    void apply(int unused);
};
IOH_CHECK_OFFSET(SaveSlotRecordArea, record, 0x00);

/* A slot's main page (DSFARM2_GAMEDATA_00N_READYGO): the record and the GameState payload. */
struct SaveMainPage {
    SavePageHeader header;
    SaveSlotRecordArea slot;
    u8 unused_C9B0[80]; /* unused to the page's size: zero on the card, in the checksum */
};
IOH_CHECK_OFFSET(SaveMainPage, header, 0x00);
IOH_CHECK_OFFSET(SaveMainPage, slot, 0x28);
IOH_CHECK_OFFSET(SaveMainPage, unused_C9B0, 0xC9B0);

/* A slot's Wi-Fi data page (DSFARM2_WI-FIDATA_0N_ALREADY): the friend roster's saved block and the
 * records object's. */
struct SaveWifiPage {
    SavePageHeader header;
    u8 friend_roster[1344]; /* FRIEND_ROSTER_SAVE_SIZE */
    u8 unused_568[664]; /* unused up to the records' block (zero on the card, in the checksum) */
    u8 records[2736];
    u8 unused_12B0[336]; /* unused to the page's size */
};
IOH_CHECK_OFFSET(SaveWifiPage, header, 0x00);
IOH_CHECK_OFFSET(SaveWifiPage, friend_roster, 0x28);
IOH_CHECK_OFFSET(SaveWifiPage, unused_568, 0x568);
IOH_CHECK_OFFSET(SaveWifiPage, unused_12B0, 0x12B0);

/* The save job: save_job_update's state and pages, and the busy word every page read and write
 * holds while it runs. */
struct SaveJob {
    /* the last Wi-Fi data page load failed its checksum (the diary rewrites it) */
    bool wifi_page_corrupt;
    SaveMainPage *page; /* the main page being written */
    int slot;
    int busy;
    SaveJobState state;
    SaveWifiPage *wifi_page; /* the Wi-Fi data page being written */
    u8 unk_18[4];            /* no code touches these bytes */
};

extern SaveJob save_job;

IOH_CHECK_SIZE(SavePageHeader, 0x28);
IOH_CHECK_SIZE(SaveJob, 0x1C);
IOH_CHECK_SIZE(SaveSlotSummary, 0x48);
IOH_CHECK_SIZE(SaveSlotRecord, 0x70);
IOH_CHECK_OFFSET(SaveSlotRecord, status, 0x01);
IOH_CHECK_OFFSET(SaveSlotRecord, player_is_girl, 0x02);
IOH_CHECK_OFFSET(SaveSlotRecord, season, 0x03);
IOH_CHECK_OFFSET(SaveSlotRecord, day, 0x04);
IOH_CHECK_OFFSET(SaveSlotRecord, year, 0x08);
IOH_CHECK_OFFSET(SaveSlotRecord, player_name, 0x0C);
IOH_CHECK_OFFSET(SaveSlotRecord, ranch_name, 0x19);
IOH_CHECK_OFFSET(SaveSlotRecord, summary, 0x28);
IOH_CHECK_OFFSET(SaveSlotSummary, money, 0x10);
IOH_CHECK_OFFSET(SaveSlotSummary, island_name, 0x3B);
IOH_CHECK_OFFSET(SaveJob, page, 0x04);
IOH_CHECK_OFFSET(SaveJob, state, 0x10);
IOH_CHECK_OFFSET(SaveJob, wifi_page, 0x14);
IOH_CHECK_OFFSET(SaveSlotRecordArea, payload, 0x70);
IOH_CHECK_SIZE(SaveMainPage, SAVE_MAIN_PAGE_SIZE);
IOH_CHECK_SIZE(SaveWifiPage, SAVE_WIFI_PAGE_SIZE);
IOH_CHECK_OFFSET(SaveWifiPage, records, 0x800);

void save_job_start(int slot);
void save_job_start_wifi_page(int slot);
SaveJobResult save_job_wifi_update(void);
/* One step of the save job; a SaveJobResult. */
SaveJobResult save_job_update(void);
/* A SaveLoadResult. Applies the main page to GameState before validating the Wi-Fi page, so a Wi-Fi
 * page failure does not preserve the previous in-memory GameState. */
SaveLoadResult save_slot_load(int slot);
SaveLoadResult save_wifi_page_load(int slot);
bool save_wifi_page_init(int slot);
SaveLoadResult save_slot_record_read(int slot, SaveSlotRecord *dst, int size);
int save_job_is_busy(void);
u16 save_checksum16(const u8 *data, u32 len);
u16 animal_friendship_by_type(AnimalType type);

#endif
