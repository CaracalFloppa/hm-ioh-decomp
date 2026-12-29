/* save_data.cpp: the game's save slots on the backup device. Each slot has a main page
 * (DSFARM2_GAMEDATA_00N_READYGO: the slot record and the GameState payload) and a Wi-Fi data page
 * (DSFARM2_WI-FIDATA_0N_ALREADY: the friend roster and the records object's block), each tagged
 * and checksummed; the save job writes them a step per frame, the loads read them back. */
#include "system/save/save_data.hpp"

#include <nitro/mi/memory.h>
#include <string.h>

#include "common/animal_types.hpp"
#include "common/game_stat_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/wifi/friend_roster.hpp"

#include "system/heap/Memory.hpp"
#include "system/save/save_backup.hpp"

// --------------------
// DATA
// --------------------

/* Each page's offset on the backup device. */
static const u32 save_card_offsets[SAVE_PAGE_COUNT] = {0x00000, 0x20000, 0x10000, 0x30000};

/* The tag at the start of each page, by page: the two slots' main pages, then their Wi-Fi data
 * pages. Each fills the header's SAVE_TAG_SIZE bytes, which the save job copies and the loads
 * compare whole. */
const char *save_slot_tags[SAVE_PAGE_COUNT] = {
    "DSFARM2_GAMEDATA_000_READYGO\0\0\0",
    "DSFARM2_GAMEDATA_001_READYGO\0\0\0",
    "DSFARM2_WI-FIDATA_00_ALREADY\0\0\0",
    "DSFARM2_WI-FIDATA_01_ALREADY\0\0\0",
};

SaveJob save_job;

// --------------------
// FUNCTIONS
// --------------------

/* Start saving slot `slot`: its main page first, then its Wi-Fi data page. */
void save_job_start(int slot)
{
    save_job.state = SAVE_JOB_PROGRAM_MAIN;
    save_job.slot = slot;
}

/* Start saving only slot `slot`'s Wi-Fi data page (the Wi-Fi scene). */
void save_job_start_wifi_page(int slot)
{
    save_job.state = SAVE_JOB_PROGRAM_WIFI;
    save_job.slot = slot;
}

/* The save job's step under the name the Wi-Fi game calls. */
SaveJobResult save_job_wifi_update(void)
{
    return save_job_update();
}

/* Each page is probed, built and handed to the backup device in one step, then polled until it is
 * written; the main page comes first, unless the job writes only the Wi-Fi page. */
SaveJobResult save_job_update(void)
{
    SaveJobResult result = SAVE_JOB_RESULT_RUNNING;
    int probe;
    int status;

    switch (save_job.state) {
    case SAVE_JOB_PROGRAM_MAIN:
        save_job.busy = 1;
        if (save_backup_read(0, &probe, sizeof(probe))) {
            save_job.page = (SaveMainPage *)heap_alloc(SAVE_MAIN_PAGE_SIZE);
            MI_CpuFill8(save_job.page, 0, SAVE_MAIN_PAGE_SIZE);
            MI_CpuCopy8(save_slot_tags[save_job.slot], save_job.page->header.tag, SAVE_TAG_SIZE);
            save_job.page->slot.record.build(SAVE_RECORD_AREA_SIZE);
            save_job.page->header.checksum =
                save_checksum16((u8 *)save_job.page, SAVE_MAIN_PAGE_SIZE);
            /* The slot's only copy is rewritten in place: a write cut short (power off) leaves a
             * page that fails its tag or checksum check, and the diary lists the slot as empty
             * or SAVE_SLOT_CORRUPTED. */
            save_backup_program_async(save_card_offsets[save_job.slot], save_job.page,
                                      SAVE_MAIN_PAGE_SIZE);
            save_job.state = SAVE_JOB_POLL_MAIN;
        } else {
            result = SAVE_JOB_RESULT_CARD_ERROR;
            save_job.state = SAVE_JOB_ERROR;
        }
        break;
    case SAVE_JOB_POLL_MAIN:
        status = save_backup_poll();
        if (status == 0)
            break;
        heap_free(save_job.page);
        if (status == 1)
            save_job.state = SAVE_JOB_PROGRAM_WIFI;
        else
            save_job.state = SAVE_JOB_ERROR;
        break;
    /* Reached after the main page is written: a save cut short from here leaves the new main
     * page beside the previous save's Wi-Fi data page, or a damaged one (save_slot_load). */
    case SAVE_JOB_PROGRAM_WIFI:
        save_job.busy = 1;
        if (save_backup_read(0, &probe, sizeof(probe))) {
            save_job.wifi_page = (SaveWifiPage *)heap_alloc(SAVE_WIFI_PAGE_SIZE);
            MI_CpuFill8(save_job.wifi_page, 0, SAVE_WIFI_PAGE_SIZE);
            MI_CpuCopy8(save_slot_tags[save_job.slot + SAVE_SLOT_COUNT],
                        save_job.wifi_page->header.tag, SAVE_TAG_SIZE);
            MI_CpuCopy8(FriendRoster::instance()->save_block(), save_job.wifi_page->friend_roster,
                        FRIEND_ROSTER_SAVE_SIZE);
            MI_CpuCopy8(RecordsObject::instance()->save_block(), save_job.wifi_page->records,
                        sizeof(save_job.wifi_page->records));
            save_job.wifi_page->header.checksum =
                save_checksum16((u8 *)save_job.wifi_page, SAVE_WIFI_PAGE_SIZE);
            save_backup_program_async(save_card_offsets[save_job.slot + SAVE_SLOT_COUNT],
                                      save_job.wifi_page, SAVE_WIFI_PAGE_SIZE);
            save_job.state = SAVE_JOB_POLL_WIFI;
        } else {
            result = SAVE_JOB_RESULT_CARD_ERROR;
            save_job.state = SAVE_JOB_ERROR;
        }
        break;
    case SAVE_JOB_POLL_WIFI:
        status = save_backup_poll();
        if (status == 0)
            break;
        heap_free(save_job.wifi_page);
        if (status == 1)
            save_job.state = SAVE_JOB_DONE;
        else
            save_job.state = SAVE_JOB_ERROR;
        break;
    /* busy clears only here (or at the end of a later page load): a caller that stops at the
     * failed probe's first answer, or before the job ends, leaves it set, and the frame loop
     * ignores the lid and the soft reset until a load clears it. */
    case SAVE_JOB_DONE:
        save_job.busy = 0;
        result = SAVE_JOB_RESULT_WRITTEN;
        break;
    case SAVE_JOB_ERROR:
        save_job.busy = 0;
        result = SAVE_JOB_RESULT_CARD_ERROR;
        break;
    }
    return result;
}

/* Load slot `slot`: read its main page, check the tag and checksum, apply the record, then load its
 * Wi-Fi data page. The failing page's SaveLoadResult, the main page's first. */
SaveLoadResult save_slot_load(int slot)
{
    SaveLoadResult result;
    int i;
    bool valid;
    SaveMainPage *page;
    u16 checksum;

    save_job.busy = 1;
    page = (SaveMainPage *)heap_alloc(SAVE_MAIN_PAGE_SIZE);
    memset(page, 0, SAVE_MAIN_PAGE_SIZE);
    valid = true;
    result = SAVE_LOAD_OK;
    if (save_backup_read(save_card_offsets[slot], page, SAVE_MAIN_PAGE_SIZE)) {
        for (i = 0; i < SAVE_TAG_SIZE; i++) {
            if (page->header.tag[i] != save_slot_tags[slot][i]) {
                valid = false;
                result = SAVE_LOAD_BAD_TAG;
                break;
            }
        }
        if (valid) {
            checksum = page->header.checksum;
            page->header.checksum = 0;
            if (checksum == save_checksum16((u8 *)page, SAVE_MAIN_PAGE_SIZE)) {
                page->slot.apply(SAVE_RECORD_AREA_SIZE);
                result = SAVE_LOAD_OK;
            } else {
                result = SAVE_LOAD_BAD_CHECKSUM;
            }
        }
    } else {
        result = SAVE_LOAD_CARD_ERROR;
    }
    heap_free(page);
    /* The GameState is already replaced when the Wi-Fi data page is read, and only a bad checksum
     * there sets wifi_page_corrupt for the diary's repair: a bad tag or a failed read reports the
     * whole load failed (MSG_DIARY_LOAD_FAILED). */
    if (result == SAVE_LOAD_OK)
        result = save_wifi_page_load(slot);
    save_job.busy = 0;
    return result;
}

/* Load slot `slot`'s Wi-Fi data page into the friend roster and the records object. A
 * SaveLoadResult; a bad checksum also sets wifi_page_corrupt. */
SaveLoadResult save_wifi_page_load(int slot)
{
    bool valid;
    SaveLoadResult result;
    SaveWifiPage *page;
    int i;
    u16 checksum;

    save_job.wifi_page_corrupt = 0;
    save_job.busy = 1;
    page = (SaveWifiPage *)heap_alloc(SAVE_WIFI_PAGE_SIZE);
    memset(page, 0, SAVE_WIFI_PAGE_SIZE);
    valid = true;
    result = SAVE_LOAD_OK;
    if (save_backup_read(save_card_offsets[slot + SAVE_SLOT_COUNT], page, SAVE_WIFI_PAGE_SIZE)) {
        for (i = 0; i < SAVE_TAG_SIZE; i++) {
            if (page->header.tag[i] != save_slot_tags[slot + SAVE_SLOT_COUNT][i]) {
                valid = false;
                result = SAVE_LOAD_BAD_TAG;
                break;
            }
        }
        if (valid) {
            checksum = page->header.checksum;
            page->header.checksum = 0;
            if (checksum == save_checksum16((u8 *)page, SAVE_WIFI_PAGE_SIZE)) {
                FriendRoster::instance()->restore(page->friend_roster);
                RecordsObject::instance()->save_block_load(page->records);
                result = SAVE_LOAD_OK;
            } else {
                result = SAVE_LOAD_BAD_CHECKSUM;
                save_job.wifi_page_corrupt = 1;
            }
        }
    } else {
        result = SAVE_LOAD_CARD_ERROR;
    }
    heap_free(page);
    save_job.busy = 0;
    return result;
}

/* Write a fresh Wi-Fi data page for slot `slot` (a page the load found corrupt): the tag and the
 * checksum, nothing else. Nonzero when written. */
bool save_wifi_page_init(int slot)
{
    SaveWifiPage *page;
    int probe;
    bool result;

    save_job.busy = 1;
    result = save_backup_read(0, &probe, sizeof(probe));
    if (result) {
        /* Only the card page is reset: the FriendRoster and RecordsObject in memory keep
         * whatever they held, and the next save writes that into this page. */
        page = (SaveWifiPage *)heap_alloc(SAVE_WIFI_PAGE_SIZE);
        MI_CpuFill8(page, 0, SAVE_WIFI_PAGE_SIZE);
        MI_CpuCopy8(save_slot_tags[slot + SAVE_SLOT_COUNT], page->header.tag, SAVE_TAG_SIZE);
        page->header.checksum = save_checksum16((u8 *)page, SAVE_WIFI_PAGE_SIZE);
        result = save_backup_program(save_card_offsets[slot + SAVE_SLOT_COUNT], page,
                                     SAVE_WIFI_PAGE_SIZE);
        heap_free(page);
    }
    save_job.busy = 0;
    return result;
}

/* Read slot `slot`'s main page, check its tag and checksum and copy the first `size` bytes after
 * the page header (the slot's SaveSlotRecord) to dst. A SaveLoadResult. */
SaveLoadResult save_slot_record_read(int slot, SaveSlotRecord *dst, int size)
{
    SaveLoadResult result;
    bool valid;
    SaveMainPage *page;
    int i;
    u16 checksum;

    save_job.busy = 1;
    page = (SaveMainPage *)heap_alloc(SAVE_MAIN_PAGE_SIZE);
    memset(page, 0, SAVE_MAIN_PAGE_SIZE);
    valid = true;
    result = SAVE_LOAD_OK;
    if (save_backup_read(save_card_offsets[slot], page, SAVE_MAIN_PAGE_SIZE)) {
        for (i = 0; i < SAVE_TAG_SIZE; i++) {
            if (page->header.tag[i] != save_slot_tags[slot][i]) {
                valid = false;
                result = SAVE_LOAD_BAD_TAG;
                break;
            }
        }
        if (valid) {
            checksum = page->header.checksum;
            page->header.checksum = 0;
            if (checksum == save_checksum16((u8 *)page, SAVE_MAIN_PAGE_SIZE)) {
                MI_CpuCopy8(&page->slot, dst, size);
                result = SAVE_LOAD_OK;
            } else {
                result = SAVE_LOAD_BAD_CHECKSUM;
            }
        }
    } else {
        result = SAVE_LOAD_CARD_ERROR;
    }
    heap_free(page);
    save_job.busy = 0;
    return result;
}

/* Whether a save or load is running (the frame loop ignores the lid and the soft reset
 * while it is). */
int save_job_is_busy(void)
{
    return save_job.busy;
}

/* A page's 16-bit additive checksum. */
u16 save_checksum16(const u8 *data, u32 len)
{
    u32 i;
    u32 sum = 0;

    for (i = 0; i < len; i++)
        sum += *data++;

    return (u16)sum;
}

/* Fill a slot's record from the live game: the date, the player's gender, both names, the diary
 * summary and the GameState payload after the record. */
void SaveSlotRecord::build(int size)
{
    GameState *state = GameState::instance();
    GameDate today;

    status = SAVE_SLOT_SAVED;
    player_is_girl = state->stat_get(STAT_PLAYER_IS_GIRL);
    game_date_get(&today);
    u32 year_now = today.year;
    s8 day_now = today.day;
    s8 season_now = today.season;

    season = season_now;
    day = day_now;
    year = year_now;
    zero_00 = 0;
    strcpy(player_name, state->player_name);
    strcpy(ranch_name, state->ranch_name);
    summary.build();
    /* The answer is unused: a state that is not ready is saved all the same. */
    state->is_ready();
    /* The payload follows the record. */
    MI_CpuCopy8(state->save_data(), this + 1, state->save_size());
}

/* The diary summary of the live game: the spouse and child with their friendship points, the dog's
 * and horse's names and friendship points, the money and the island's name. */
SaveSlotSummary *SaveSlotSummary::build()
{
    GameState *state = GameState::instance();

    inhabitants_come = state->inhabitants_come_count();
    spouse = state->stat_get(STAT_SPOUSE);
    child_is_girl = state->stat_get(STAT_CHILD_BORN) == 0 ? 0 : state->stat_get(STAT_CHILD_IS_GIRL);
    cow_count = state->animal_category_count(ANIMAL_CALF);
    sheep_count = state->animal_category_count(ANIMAL_LAMB);
    chicken_count = state->animal_category_count(ANIMAL_CHICK);
    development_score = state->development_score();
    spouse_friendship = state->stat_get(STAT_MARRIED) == 0
                            ? 0
                            : state->inhabitant_friendship_get(state->stat_get(STAT_SPOUSE));
    child_friendship =
        state->stat_get(STAT_CHILD_BORN) == 0 ? 0 : state->inhabitant_friendship_get(NPC_CHILD);
    dog_friendship = animal_friendship_by_type(ANIMAL_DOG);
    horse_friendship = animal_friendship_by_type(ANIMAL_HORSE);
    money = state->money;
    if (state->stat_get(STAT_CHILD_BORN) != 0)
        strcpy(child_name, state->child_name);
    else
        strcpy(child_name, "");
    if (state->has_animal(ANIMAL_DOG)) {
        AnimalRecord *dog = &state->animals[state->animal_serial_by_type(ANIMAL_DOG)];
        strcpy(dog_name, dog->name);
    } else
        strcpy(dog_name, "");
    if (state->has_animal(ANIMAL_HORSE)) {
        AnimalRecord *horse = &state->animals[state->animal_serial_by_type(ANIMAL_HORSE)];
        strcpy(horse_name, horse->name);
    } else
        strcpy(horse_name, "");
    strcpy(island_name, state->island_name);
    return this;
}

/* Copy the GameState payload stored after the slot's record back over the state. is_ready's
 * answer is unused, so a payload without the ready marks loads as it is. `unused` (the caller's
 * size) is not read: GameState::save_size gives it. */
void SaveSlotRecordArea::apply(int unused)
{
    GameState *state = GameState::instance();
    u8 *state_data = state->save_data_for_load();
    int payload_size = GameState::instance()->save_size();

    MI_CpuCopy8(payload, state_data, payload_size);
    state->is_ready();
}

/* The friendship points of the first animal of type `type` (its score / 10, 100 a
 * heart), 0 when there is none. */
u16 animal_friendship_by_type(AnimalType type)
{
    GameState *state = GameState::instance();
    int index = state->animal_serial_by_type(type);

    return index == -1 ? 0 : state->animals[state->animal_serial_by_type(type)].friendship_x10 / 10;
}
