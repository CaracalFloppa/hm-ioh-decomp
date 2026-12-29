/* AppearData.cpp: the inhabitants' appearance schedule. AppearData (game/npcs/AppearData.hpp) loads
 * rom/schedule/appear/appear.xbb into 102 records of three condition groups;
 * InhabitantManager::appear_process asks it whether an inhabitant arrives, leaves or returns. */
#include "game/npcs/AppearData.hpp"

#include <nitro/mi/memory.h>

#include "common/animal_types.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"
#include "game/development/build_schedule_conditions.hpp"
#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/script/min_u32.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"

// --------------------
// FUNCTIONS
// --------------------

AppearData::AppearData()
{
    records = 0;
}

AppearData::~AppearData()
{
    free();
}

static const char appear_schedule_archive_path[] = "rom/schedule/appear/appear.xbb";

/* Allocate the 102 records, load the archive and read both of its tables through
 * the archive's XBB table. */
void AppearData::load()
{
    const XbbFile *bin;

    records = new ("AppearData.cpp(41)") AppearInfo[NPC_RECORD_COUNT];
    MI_CpuFill8(records, 0, sizeof(AppearInfo) * NPC_RECORD_COUNT);
    File file;
    bin = static_cast<const XbbFile *>(file.load_all(appear_schedule_archive_path));
    XbbTable table(bin);
    table_load(&table, 1);
    table_load(&table, 0);
    delete[] reinterpret_cast<const u8 *>(bin);
}

/* Release every record's three condition lists, then the records. */
void AppearData::free()
{
    int i;

    if (records == 0)
        return;
    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        if (records[i].arrive_conds != 0) {
            delete[] records[i].arrive_conds;
            records[i].arrive_conds = 0;
        }
        if (records[i].leave_conds != 0) {
            delete[] records[i].leave_conds;
            records[i].leave_conds = 0;
        }
        if (records[i].return_conds != 0) {
            delete[] records[i].return_conds;
            records[i].return_conds = 0;
        }
    }
    delete[] records;
    records = 0;
}

/* True when every condition of an appearance record's arrival list holds (the
 * inhabitant has not come yet). */
bool AppearData::arrive_conds_hold(int idx)
{
    AppearCond *cond = records[idx].arrive_conds;
    int i;

    for (i = 0; i < records[idx].arrive_count; i++) {
        if (!condition_eval(idx, cond))
            return false;
        cond++;
    }
    return true;
}

/* True when the record's departure conditions hold and the inhabitant is neither engaged nor
 * married. */
bool AppearData::leave_conds_hold(int idx)
{
    AppearCond *cond = records[idx].leave_conds;
    int i;

    /* An empty list holds (as in the arrive and return lists): an inhabitant with no leave
     * conditions leaves the morning after it arrives, and the engaged / married test below never
     * runs. */
    for (i = 0; i < records[idx].leave_count; i++) {
        if (GameState::instance()->engagement_state(idx) != COUPLE_NONE ||
            GameState::instance()->marriage_state(idx) != COUPLE_NONE)
            return false;
        if (!condition_eval(idx, cond))
            return false;
        cond++;
    }
    return true;
}

/* 1 when every return condition of record idx holds (the inhabitant is away). */
bool AppearData::return_conds_hold(int idx)
{
    AppearCond *cond = records[idx].return_conds;
    int i;

    for (i = 0; i < records[idx].return_count; i++, cond++) {
        if (!condition_eval(idx, cond))
            return false;
    }
    return true;
}

/* Read one of the archive's tables into its records (`residents` set: table 1, records 1..30;
 * clear: table 0, records 31..100): per record and group a count byte, then that many 6-byte
 * conditions (kind, operator, operand), each group in its own new[]. */
void AppearData::table_load(XbbTable *table, int residents)
{
    s32 i;
    s32 end;
    int j;
    int pos;
    char *src;

    if (residents) {
        src = (char *)table->data_at(1);
        table->size_at(1);
        i = NPC_MARK;
        end = NPC_HARVEST_GODDESS;
    } else {
        src = (char *)table->data_at(0);
        table->size_at(0);
        i = NPC_NOE;
        end = NPC_BROOK;
    }
    pos = 0;
    for (; i <= end; i++) {
        MI_CpuCopy8(&src[pos], &records[i].arrive_count, 1);
        pos++;
        if (records[i].arrive_count > 0) {
            records[i].arrive_conds =
                new ("AppearData.cpp(166)") AppearCond[records[i].arrive_count];
            for (j = 0; j < records[i].arrive_count; j++) {
                MI_CpuCopy8(&src[pos], &records[i].arrive_conds[j].kind, 1);
                MI_CpuCopy8(&src[pos + 1], &records[i].arrive_conds[j].op, 1);
                MI_CpuCopy8(&src[pos + 2], &records[i].arrive_conds[j].operand, 4);
                pos += APPEAR_COND_FILE_SIZE;
            }
        }
        MI_CpuCopy8(&src[pos], &records[i].leave_count, 1);
        pos++;
        if (records[i].leave_count > 0) {
            records[i].leave_conds = new ("AppearData.cpp(177)") AppearCond[records[i].leave_count];
            for (j = 0; j < records[i].leave_count; j++) {
                MI_CpuCopy8(&src[pos], &records[i].leave_conds[j].kind, 1);
                MI_CpuCopy8(&src[pos + 1], &records[i].leave_conds[j].op, 1);
                MI_CpuCopy8(&src[pos + 2], &records[i].leave_conds[j].operand, 4);
                pos += APPEAR_COND_FILE_SIZE;
            }
        }
        MI_CpuCopy8(&src[pos], &records[i].return_count, 1);
        pos++;
        if (records[i].return_count > 0) {
            records[i].return_conds =
                new ("AppearData.cpp(188)") AppearCond[records[i].return_count];
            for (j = 0; j < records[i].return_count; j++) {
                MI_CpuCopy8(&src[pos], &records[i].return_conds[j].kind, 1);
                MI_CpuCopy8(&src[pos + 1], &records[i].return_conds[j].op, 1);
                MI_CpuCopy8(&src[pos + 2], &records[i].return_conds[j].operand, 4);
                pos += APPEAR_COND_FILE_SIZE;
            }
        }
    }
}

/* Evaluate one condition of record idx: the value the condition's kind names (a date
 * field, a game stat, a record slot, a shipping or fish total, ...) compared with the
 * condition's operand by its operator; a few kinds are fixed tests. */
bool AppearData::condition_eval(int idx, AppearCond *cond)
{
    FishDataBase *waterDatabase;
    GameState *game_state = GameState::instance();
    GameDate date;
    u32 value;
    GameDate currentDate;
    int i;

    game_date_get(&currentDate);
    value = 0;
    date = currentDate;

    switch (static_cast<u8>(cond->kind)) {
    case APPEAR_COND_DAY:
        value = date.day;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_WEEKDAY:
        value = date.weekday;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_SEASON:
        value = date.season;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_PLAYER_IS_GIRL:
        value = game_state->stat_get(STAT_PLAYER_IS_GIRL);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_DAYS_SINCE_CONTACT:
        value = game_state->inhabitant_days_since_contact_get(idx);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_AWAY_DAYS_LEFT:
        value = game_state->inhabitant_away_days_left_get(idx);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_INHABITANT_STATE:
        value = game_state->inhabitant_state_get(idx);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ENGAGED:
        value = (game_state->stat_get(STAT_FIANCE) != NPC_NONE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_RESIDENTS_MET:
        for (i = 0; i < NPC_RECORD_COUNT; i++) {
            if (InhabitantManager::instance()->is_resident(i) && i != NPC_MARK &&
                i != NPC_CHELSEA && i != NPC_CHILD_A && i != NPC_CHILD_B) {
                if (!game_state->inhabitant_met(i))
                    return false;
            }
        }
        return true;
    case APPEAR_COND_RESIDENTS_COMPLETE:
        return GameState::instance()->residents_all_come();
    case APPEAR_COND_CHARLIE_ARRIVAL_DAY: /* Charlie's arrival day: Year 1 Spring 3 only */
        return date.year == game_year(1) && date.season == SEASON_SPRING &&
               date.day == season_day(3);
    case APPEAR_COND_GANNON_ARRIVAL_DAYS: /* Year 1, from day 11 of any season */
        return date.day >= season_day(11) && date.year == game_year(1);
    case APPEAR_COND_MARK_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_MARK + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CHELSEA_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_CHELSEA + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_DENNY_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_DENNY + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_PIERRE_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_PIERRE + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_LANNA_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_LANNA + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_SABRINA_ENGAGED:
        value = game_state->stat_get(STAT_HEART_EVENTS_SABRINA + HEART_ENGAGED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_REGIS_STATE:
        value = game_state->inhabitant_state_get(NPC_REGIS);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_PIERRE_STATE:
        value = game_state->inhabitant_state_get(NPC_PIERRE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_NATHAN_STATE:
        value = game_state->inhabitant_state_get(NPC_NATHAN);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_LANNA_STATE:
        value = game_state->inhabitant_state_get(NPC_LANNA);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_GANNON_STATE:
        value = game_state->inhabitant_state_get(NPC_GANNON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MIRABELLE_STATE:
        value = game_state->inhabitant_state_get(NPC_MIRABELLE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_VANESSA_STATE:
        value = game_state->inhabitant_state_get(NPC_VANESSA);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROBIN_STATE:
        value = game_state->inhabitant_state_get(NPC_ROBIN);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_LUKE_STATE:
        value = game_state->inhabitant_state_get(NPC_LUKE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_SEAN_STATE:
        value = game_state->inhabitant_state_get(NPC_SEAN);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MADELYNN_STATE:
        value = game_state->inhabitant_state_get(NPC_MADELYNN);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_THELMA_STATE:
        value = game_state->inhabitant_state_get(NPC_THELMA);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_INHABITANTS_COME:
        /* How many of records 31..100 are not empty: the visitors who have come, and the Harvest
         * Sprites' records 31..37 with them, so no count of inhabitants alone. */
        value = 0;
        for (i = NPC_NOE; i < NPC_HORSE; i++) {
            if (game_state->inhabitant_state_get(i) != INHABITANT_NOT_COME)
                value++;
        }
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_LANCE_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_LANCE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_GERALD_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_GERALD);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_JON_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_JON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_KNOX_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_KNOX);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_NICOLE_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_NICOLE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MOIRA_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_MOIRA);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ANABELLE_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_ANABELLE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_WINONA_FRIENDSHIP:
        value = game_state->inhabitant_friendship_get(NPC_WINONA);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_INN_STAGE:
        value = game_state->stat_get(STAT_INN_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_HOTEL_STAGE:
        value = game_state->stat_get(STAT_HOTEL_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_FROM_RANCH_STAGE:
        value = game_state->stat_get(STAT_ROAD_FROM_RANCH_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_WEST_TOWN_MAIN_STAGE:
        value = game_state->stat_get(STAT_ROAD_WEST_TOWN_MAIN_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_TO_BEACH_STAGE:
        value = game_state->stat_get(STAT_ROAD_TO_BEACH_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_AT_REGIS_STAGE:
        value = game_state->stat_get(STAT_ROAD_AT_REGIS_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_PIERRE_INN_STAGE:
        value = game_state->stat_get(STAT_ROAD_PIERRE_INN_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_AT_INN_STAGE:
        value = game_state->stat_get(STAT_ROAD_AT_INN_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_CAFE_DINER_STAGE:
        value = game_state->stat_get(STAT_ROAD_CAFE_DINER_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ROAD_TO_MEADOW_STAGE:
        value = game_state->stat_get(STAT_ROAD_TO_MEADOW_STAGE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_OFFERING_LIKED:
        return game_state->stat_get(STAT_OFFERINGS_LIKED) != 0;
    case APPEAR_COND_OFFERINGS_LIKED_SEASON:
        value = game_state->stat_get(STAT_OFFERINGS_LIKED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_DISHES_COOKED_SEASON:
        value = game_state->stat_get(STAT_DISHES_COOKED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ITEMS_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_ITEMS_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FISH_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_FISH_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_VEGETABLES_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_VEGETABLES_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FRUIT_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_FRUIT_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ORE_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_ORE_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MAYONNAISE_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_MAYONNAISE_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CHEESE_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_CHEESE_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_YOGURT_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_YOGURT_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_BUTTER_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_BUTTER_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_YARN_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_YARN_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_RICE_SHIPPED_SEASON:
        value = game_state->stat_get(STAT_RICE_SHIPPED_SEASON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CROPS_SHIPPED_SPRING:
        value = game_state->shipping_total_crops(SEASON_SPRING);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CROPS_SHIPPED_SUMMER:
        value = game_state->shipping_total_crops(SEASON_SUMMER);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CROPS_SHIPPED_FALL:
        value = game_state->shipping_total_crops(SEASON_FALL);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FRUIT_SHIPPED_SUMMER:
        value = game_state->shipping_total_fruit(SEASON_SUMMER);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FRUIT_SHIPPED_FALL:
        value = game_state->shipping_total_fruit(SEASON_FALL);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_RICE_SHIPPED:
        value = game_state->shipping_total_rice();
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ORES_SHIPPED:
        value = game_state->shipping_total_ores();
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FISH_CAUGHT:
        value = game_state->fish_catches_total();
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FISH_CAUGHT_SPRING: {
        FishDataBase *fish_database = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (fish_database->is_in_season(i, SEASON_SPRING)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    }
    case APPEAR_COND_FISH_CAUGHT_SUMMER: {
        FishDataBase *fish_database = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (fish_database->is_in_season(i, SEASON_SUMMER)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    }
    case APPEAR_COND_FISH_CAUGHT_FALL: {
        FishDataBase *fish_database = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (fish_database->is_in_season(i, SEASON_FALL)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    }
    case APPEAR_COND_FISH_CAUGHT_WINTER: {
        FishDataBase *fish_database = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (fish_database->is_in_season(i, SEASON_WINTER)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    }
    case APPEAR_COND_FISH_CAUGHT_TOWN_WATERS:
        waterDatabase = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (waterDatabase->lives_in_map(i, MAP_WEST_TOWN_AREA) ||
                waterDatabase->lives_in_map(i, MAP_EAST_TOWN_AREA) ||
                waterDatabase->lives_in_map(i, MAP_JUNGLE_AREA) ||
                waterDatabase->lives_in_map(i, MAP_RANCH_AREA)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FISH_CAUGHT_FOREST:
        waterDatabase = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (waterDatabase->lives_in_map(i, MAP_FOREST_AREA)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FISH_CAUGHT_BEACH:
        waterDatabase = FishDataBase::instance();
        value = 0;
        for (i = 0; i <= FISH_SPECIES_KING_LAST; i++) {
            if (waterDatabase->lives_in_map(i, MAP_BEACH_AREA)) {
                value += game_state->fish_catches_get(i);
                value = min_u32(value, GAME_COUNTER_MAX);
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MINERALS_DUG:
        value = game_state->minerals_dug_total();
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_RECIPES_KNOWN:
        value = game_state->recipes_known_count();
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MAYONNAISE_MADE:
        value = game_state->stat_get(STAT_MAYONNAISE_MADE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CHEESE_MADE:
        value = game_state->stat_get(STAT_CHEESE_MADE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_YOGURT_MADE:
        value = game_state->stat_get(STAT_YOGURT_MADE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_BUTTER_MADE:
        value = game_state->stat_get(STAT_BUTTER_MADE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_YARN_MADE:
        value = game_state->stat_get(STAT_YARN_MADE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_GOLD_SPENT:
        value = game_state->stat_get(STAT_GOLD_SPENT);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_CHICKENS:
        value = 0;
        value += GameState::instance()->animal_count(ANIMAL_CHICK);
        value += GameState::instance()->animal_count(ANIMAL_CHICKEN);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_COWS_AND_SHEEP:
        value = 0;
        value += GameState::instance()->animal_count(ANIMAL_CALF);
        value += GameState::instance()->animal_count(ANIMAL_COW);
        value += GameState::instance()->animal_count(ANIMAL_COW_PREGNANT);
        value += GameState::instance()->animal_count(ANIMAL_LAMB);
        value += GameState::instance()->animal_count(ANIMAL_SHEEP);
        value += GameState::instance()->animal_count(ANIMAL_SHEEP_NAKED);
        value += GameState::instance()->animal_count(ANIMAL_SHEEP_PREGNANT);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_SPRING_DAYS_1_TO_25:
        return date.season == SEASON_SPRING && date.day >= season_day(1) &&
               date.day <= season_day(25);
    case APPEAR_COND_SUMMER_DAYS_1_TO_25:
        return date.season == SEASON_SUMMER && date.day >= season_day(1) &&
               date.day <= season_day(25);
    case APPEAR_COND_FALL_DAYS_1_TO_25:
        return date.season == SEASON_FALL && date.day >= season_day(1) &&
               date.day <= season_day(25);
    case APPEAR_COND_WINTER_DAYS_1_TO_25:
        return date.season == SEASON_WINTER && date.day >= season_day(1) &&
               date.day <= season_day(25);
    case APPEAR_COND_HOUSE_SIZE:
        value = game_state->stat_get(STAT_HOUSE_SIZE);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_BEN_MET:
        return game_state->stat_get(STAT_BEN_MET) != 0;
    case APPEAR_COND_NEIL_MET:
        return game_state->stat_get(STAT_NEIL_MET) != 0;
    case APPEAR_COND_MANFRED_MET:
        return game_state->stat_get(STAT_MANFRED_MET) != 0;
    case APPEAR_COND_KALEN_MET:
        return game_state->stat_get(STAT_KALEN_MET) != 0;
    case APPEAR_COND_SIX_SPRITES_MET:
        if (game_state->stat_get(STAT_BEN_MET) && game_state->stat_get(STAT_KALEN_MET) &&
            game_state->stat_get(STAT_MANFRED_MET) && game_state->stat_get(STAT_NEIL_MET) &&
            game_state->stat_get(STAT_EARL_MET) && game_state->stat_get(STAT_ROCK_MET))
            return true;
        return false;
    case APPEAR_COND_MINE_LOWEST_FLOOR:
        value = game_state->stat_get(STAT_MINE_LOWEST_FLOOR);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FESTIVALS_ENTERED:
        value = game_state->stat_get(STAT_FESTIVALS_ENTERED);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FESTIVALS_ENTERED_YEAR:
        value = game_state->stat_get(STAT_FESTIVALS_ENTERED_YEAR);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FESTIVALS_WON:
        value = game_state->stat_get(STAT_FESTIVALS_WON);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_FESTIVALS_WON_YEAR:
        value = game_state->stat_get(STAT_FESTIVALS_WON_YEAR);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_COOKING_FESTIVAL_WINS:
        value = game_state->stat_get(STAT_COOKING_FESTIVAL_WINS);
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_VAUGHN_SABRINA_RETURNED:
        if (game_state->stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_LEFT_FOR_BIRTH) &&
            game_state->stat_get(STAT_RIVAL_VAUGHN_SABRINA_RETURNED))
            value = 1;
        else
            value = 0;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ELLIOT_JULIA_RETURNED:
        if (game_state->stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_LEFT_FOR_BIRTH) &&
            game_state->stat_get(STAT_RIVAL_ELLIOT_JULIA_RETURNED))
            value = 1;
        else
            value = 0;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_DENNY_LANNA_RETURNED:
        if (game_state->stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_LEFT_FOR_BIRTH) &&
            game_state->stat_get(STAT_RIVAL_DENNY_LANNA_RETURNED))
            value = 1;
        else
            value = 0;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_PIERRE_NATALIE_RETURNED:
        if (game_state->stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_LEFT_FOR_BIRTH) &&
            game_state->stat_get(STAT_RIVAL_PIERRE_NATALIE_RETURNED))
            value = 1;
        else
            value = 0;
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_ANY_ENGAGEMENT:
        value = 0;
        for (i = NPC_MARK; i < NPC_NOE; i++) {
            if (GameState::instance()->engagement_state(i) != COUPLE_NONE) {
                value = 1;
                break;
            }
        }
        return condition_compare(cond->op, value, cond->operand);
    case APPEAR_COND_MIRABELLE_STAYED_5_DAYS:
        if (game_state->inhabitant_state_get(NPC_MIRABELLE) == INHABITANT_PRESENT &&
            game_state->inhabitant_days_on_island_get(NPC_MIRABELLE) >= MIRABELLE_STAYED_DAYS)
            return true;
        return false;
    case APPEAR_COND_NEVER_1:
        return false;
    case APPEAR_COND_NEVER_2:
        return false;
    default:
        return false;
    }
}
