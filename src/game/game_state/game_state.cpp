/* game_state.cpp: the saved game. The player's values, the ranch's animals, the inhabitants'
 * records, the stats and their limits, the morning events, the fish, recipe, mineral and shipping
 * counters, the ledger, the development score and the rancher titles.
 *
 * The constructor's only caller is the static initializer of the global objects. */
#include "game/game_state/game_state.hpp"

#include <string.h>
#include <nitro/mi/memory.h>

/* not sorted: the compiler's code depends on the order */
#include "common/event_ids.hpp"
#include "common/animal_types.hpp"
#include "common/item_ids.hpp"
#include "common/msl_algorithm.hpp"
#include "common/npc_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/message_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/animals/animal_record.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/festival_decoration.hpp"
#include "game/npcs/InhabitantManager.hpp"
#include "game/script/min_u32.hpp"
#include "game/game_state/game_state_record_banks.hpp"
#include "game/game_state/game_stat_limits.hpp"
#include "game/game_state/records_object.hpp"
#include "game/game_state/game_stat_bank_get.hpp"

#include "system/text/MessageManager.hpp"

#include "common/language.hpp"

// --------------------
// DATA
// --------------------

/* The Singleton instance pointers this file uses: MessageManager's, RecordsObject's,
 * InhabitantManager's and GameState's. */
template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

GameState::GameState() : init_once_done(0)
{
    language = USE_SYSTEM_LANGUAGE;
}

GameState::~GameState()
{
}

/* The new game's initialization of the whole state. Game.cpp's FieldScene constructor runs it every
 * time; init_once_done makes every call after the first only clear menu_lock and action_running. */
void GameState::init_once()
{
    menu_lock = 0;
    action_running = 0;
    if (init_once_done != 0)
        return;
    if (init_once_done == 0)
        init_once_done = 1;
    date_reset();
    clock_reset();
    weather_forecast_init();
    apply_defaults();
    field_cells_reset();
    forage_tables_reset();
    child_name_reset();
    inhabitant_records_reset();
    init_animals();
    init_wild_dog();
    init_eggs();
    ranch_name_reset();
    island_name_reset();
    stats_defaults_apply();
    pending_queues_init();
    fish_book_clear();
    recipe_journal_clear();
    minerals_dug_clear();
    shipping_records_clear();
    storage_clear();
    ledger_clear();
    unk_C914 = 0;
    wireless_active = false;
    init_finish();
}

/* The calendar back to the new game's first day: year 0, spring, stored day 1. Days are
 * 0-based, so that is Spring 2, a Monday: a new game starts on Spring 2. */
void GameState::date_reset()
{
    GameDate date = {0, 0, 1};

    game_date_set(&date);
}

/* The clock back to the new game's morning, running. */
void GameState::clock_reset()
{
    Clock clock = {6, 0};

    game_clock_set(&clock);
    game_clock_paused = 0;
}

void GameState::weather_forecast_init()
{
    GameDate date = {0, 0, 1};
    int i;

    for (i = 0; i < WEATHER_FORECAST_DAYS; i++) {
        weather[i] = weather_roll(&date);
        date.day++;
    }
}

/* Day 0..6 of the forecast, or yesterday's weather for -1. */
int GameState::weather_day_get(int day)
{
    if (day == -1)
        return weather_yesterday;
    return weather[day];
}

void GameState::weather_day_set(int day, int value)
{
    if (day == -1)
        weather_yesterday = value;
    else
        weather[day] = value;
}

/* The new player's values: full gauges, the default names, 500 G, and the Fullness drain first due
 * two hours from now. */
void GameState::apply_defaults()
{
    const char *names[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Mark",
        /* LANGUAGE_FRENCH */ "Mark",
        /* LANGUAGE_GERMAN */ "Mark",
        /* LANGUAGE_ITALIAN */ "Mark",
        /* LANGUAGE_SPANISH */ "Mark",
    };
    const char *nick_names[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Nickname",
        /* LANGUAGE_FRENCH */ "Surnom",
        /* LANGUAGE_GERMAN */ "Alias",
        /* LANGUAGE_ITALIAN */ "Soprannome",
        /* LANGUAGE_SPANISH */ "Mote",
    };
    GameDate today;
    Clock gauge_clock;
    int i;

    stamina_max_base_set(PLAYER_GAUGE_START);
    stamina_max_bonus_set(0);
    stamina_set(PLAYER_GAUGE_START);
    fullness_max_base_set(PLAYER_GAUGE_START);
    fullness_max_bonus_set(0);
    fullness_set(PLAYER_GAUGE_START);
    player_name_set(names[LANGUAGE_ENGLISH]);
    nickname_set(nick_names[LANGUAGE_ENGLISH]);
    money = NEW_GAME_MONEY;
    menu_lock = 0;
    pedometer_steps_set(0);
    pending_income = 0;
    right_handed_set(1);
    income_paid_set(0);
    VecFx32 origin = {0, 0, 0};
    player_pos = origin;
    current_map = MAP_NONE;
    friendship_scale = 1.0f;
    time_scale = 1.0f;
    player_facing_angle = 0;
    for (i = 0; i < HELD_ITEM_STACKS; i++) {
        held_items[i].item_id = -1;
        held_items[i].count = 0;
    }
    motion_set = MOTION_SET_ON_FOOT;
    menu_lock = 0;
    action_running = 0;
    game_date_get(&today);
    last_day_change_date.year = today.year;
    last_day_change_date.season = today.season;
    last_day_change_date.day = today.day;
    last_day_change_date.weekday = today.weekday;
    stamina_bar = 0.5f;
    memset(&gauge_clock, 0, sizeof(gauge_clock));
    stamina_drain_clock.hm = gauge_clock.hm;
    fullness_bar = 0.5f;
    gauge_clock.hm = game_clock_get()->hm;
    gauge_clock.hour += FULLNESS_DRAIN_HOURS;
    fullness_drain_clock.hm = gauge_clock.hm;
    fullness_drain_steps = 0;
    target_preview_visible_set(1);
}

/* The stamina maximum before the bonus, at most 250. */
void GameState::stamina_max_base_set(int value)
{
    if (value > PLAYER_GAUGE_LIMIT)
        value = PLAYER_GAUGE_LIMIT;
    stamina_base = value;
}

/* Within 0 and the stamina maximum (base + bonus). */
void GameState::stamina_set(s16 value)
{
    if (value < 0) {
        value = 0;
    } else {
        int limit = stamina_base + stamina_bonus;
        if (limit < value)
            value = (s16)limit;
    }
    stamina = value;
}

/* The fullness maximum before the bonus, at most 250. */
void GameState::fullness_max_base_set(int value)
{
    if (value > PLAYER_GAUGE_LIMIT)
        value = PLAYER_GAUGE_LIMIT;
    fullness_base = value;
}

/* Within 0 and the fullness maximum (base + bonus). */
void GameState::fullness_set(s16 value)
{
    if (value < 0) {
        value = 0;
    } else {
        int limit = fullness_base + fullness_bonus;
        if (limit < value)
            value = (s16)limit;
    }
    fullness = value;
}

/* The pendants' stamina bonus, so that base + bonus stays at most
 * 250. */
void GameState::stamina_max_bonus_set(int value)
{
    s16 base = stamina_base;

    if (value + base > PLAYER_GAUGE_LIMIT)
        value = (s16)(PLAYER_GAUGE_LIMIT - base);
    stamina_bonus = value;
}

/* The fullness bonus, as stamina_max_bonus_set. */
void GameState::fullness_max_bonus_set(int value)
{
    s16 base = fullness_base;

    if (value + base > PLAYER_GAUGE_LIMIT)
        value = (s16)(PLAYER_GAUGE_LIMIT - base);
    fullness_bonus = value;
}

/* The field is cleared first so a shorter name leaves no tail. */
void GameState::player_name_set(const char *name)
{
    MI_CpuFill8(player_name, 0, sizeof(player_name));
    MI_CpuCopy8(name, player_name, strlen(name));
}

/* At most 1,000,000,000. */
void GameState::pedometer_steps_set(int steps)
{
    if (steps > GAME_COUNTER_MAX)
        steps = GAME_COUNTER_MAX;
    pedometer_steps = steps;
}

void GameState::nickname_set(const char *name)
{
    MI_CpuFill8(nickname, 0, sizeof(nickname));
    MI_CpuCopy8(name, nickname, strlen(name));
}

/* Writes the player's title into rancher_title, by the rancher points. */
void GameState::rancher_title_refresh()
{
    MI_CpuFill8(rancher_title, 0, sizeof(rancher_title));
    rancher_title_format(stat_get(STAT_RANCHER_POINTS), rancher_title, -1);
}

/* toolbar_flags' TOOLBAR_PEDOMETER_CARRIED, the Pedometer is carried: in the rucksack or the
 * equipment slots (Player::pedometer_carried_update). */
void GameState::pedometer_carried_set(bool carried)
{
    if (carried)
        toolbar_flags |= TOOLBAR_PEDOMETER_CARRIED;
    else
        toolbar_flags &= ~TOOLBAR_PEDOMETER_CARRIED;
}

/* toolbar_flags' TOOLBAR_TARGET_PREVIEW, the target-cell preview is shown (SELECT toggles it). */
void GameState::target_preview_visible_set(bool visible)
{
    if (visible)
        toolbar_flags |= TOOLBAR_TARGET_PREVIEW;
    else
        toolbar_flags &= ~TOOLBAR_TARGET_PREVIEW;
}

/* play_flags' PLAY_RIGHT_HANDED (PlayerMenuIcon's side). */
void GameState::right_handed_set(bool right_handed)
{
    if (right_handed)
        play_flags |= PLAY_RIGHT_HANDED;
    else
        play_flags &= ~PLAY_RIGHT_HANDED;
}

/* play_flags' PLAY_INCOME_PAID, today's shipping income is paid
 * (Player::shipping_income_payout sets it, the day change clears it). */
void GameState::income_paid_set(bool paid)
{
    if (paid)
        play_flags |= PLAY_INCOME_PAID;
    else
        play_flags &= ~PLAY_INCOME_PAID;
}

/* The decorations Map3d puts on its map for the event `event` (Map3d::decoration_set,
 * SCRIPT_CMD_MAP_SET_FESTIVAL_DECORATION; SceneRequest's map for SCENE_SUB_EVENT): each festival's
 * events (EVENT_RICE_CAKE_FESTIVAL_CEREMONY .. EVENT_NEW_YEARS_EVE_FESTIVAL_SETUP) map to its
 * decorations (FestivalDecoration), any other event to FESTIVAL_DECORATION_NONE. The state is not
 * read. */
FestivalDecoration GameState::festival_decoration_get(int event)
{
    FestivalDecoration variant = FESTIVAL_DECORATION_NONE;

    switch (event) {
    case EVENT_RICE_CAKE_FESTIVAL_CEREMONY:
    case EVENT_RICE_CAKE_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_MOC;
        break;
    case EVENT_PLANNING_THE_H_G_FESTIVAL:
    case EVENT_H_GODDESS_FESTIVAL_TOMORROW_ANNOUNCEMENT:
    case EVENT_H_GODDESS_FESTIVAL_TOMORROW_UNUSED:
    case EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_REMINDER:
    case EVENT_LETS_GO_TO_THE_H_G_FESTIVAL_MISSED:
    case EVENT_THE_HARVEST_GODDESS_FESTIVAL_CEREMONY:
    case EVENT_THE_HARVEST_GODDESS_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_GOD;
        break;
    case EVENT_SPRING_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT:
    case EVENT_SPRING_THANKSGIVING_FESTIVAL_SPOUSE_GIFT:
        variant = FESTIVAL_DECORATION_SPR;
        break;
    case EVENT_SHEEP_FESTIVAL_TOMORROW:
    case EVENT_SHEEP_FESTIVAL_CONTEST:
    case EVENT_SHEEP_FESTIVAL_SETUP:
    case EVENT_YESTERDAYS_SHEEP_FESTIVAL:
        variant = FESTIVAL_DECORATION_RAM;
        break;
    case EVENT_COOKING_FESTIVAL_TOMORROW:
    case EVENT_COOKING_FESTIVAL_SIGN_UP_SETUP:
    case EVENT_COOKING_FESTIVAL_JUDGING:
    case EVENT_COOKING_FESTIVAL_AFTERNOON_SETUP:
        variant = FESTIVAL_DECORATION_COK;
        break;
    case EVENT_SPRING_CROP_FESTIVAL_INVITE:
    case EVENT_SPRING_CROP_FESTIVAL_CONTEST:
    case EVENT_SPRING_CROP_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_SPR;
        break;
    case EVENT_CHICKEN_FESTIVAL_INVITATION:
    case EVENT_CHICKEN_FESTIVAL_SETUP:
    case EVENT_CHICKEN_FESTIVAL_CONTEST:
    case EVENT_YESTERDAYS_CHICKEN_FEST:
        variant = FESTIVAL_DECORATION_HEN;
        break;
    case EVENT_MINING_FESTIVAL_INVITATION:
    case EVENT_MINING_FESTIVAL_CONTEST:
    case EVENT_MINING_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_ORE;
        break;
    case EVENT_HORSE_FESTIVAL_TOMORROW:
    case EVENT_HORSE_FESTIVAL_CONTEST:
    case EVENT_HORSE_FESTIVAL_SETUP:
    case EVENT_YESTERDAYS_HORSE_FESTIVAL:
        variant = FESTIVAL_DECORATION_HOR;
        break;
    case EVENT_FIREWORKS_FESTIVAL_TOMORROW:
    case EVENT_FIREWORKS_FESTIVAL_WITH_PARTNER:
    case EVENT_FIREWORKS_FESTIVAL_ALONE:
    case EVENT_FIREWORKS_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_FIR;
        break;
    case EVENT_SUMMER_CROP_FESTIVAL_INVITE:
    case EVENT_SUMMER_CROP_FESTIVAL_CONTEST:
    case EVENT_SUMMER_CROP_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_SUM;
        break;
    case EVENT_HARVEST_FESTIVAL_TOMORROW:
    case EVENT_HARVEST_FESTIVAL_CEREMONY:
    case EVENT_HARVEST_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_HAR;
        break;
    case EVENT_COW_FESTIVAL_TOMORROW:
    case EVENT_COW_FESTIVAL_CONTEST:
    case EVENT_COW_FESTIVAL_SETUP:
    case EVENT_YESTERDAYS_COW_FESTIVAL:
        variant = FESTIVAL_DECORATION_COW;
        break;
    case EVENT_RICE_FESTIVAL_INVITATION:
    case EVENT_RICE_FESTIVAL_CEREMONY:
    case EVENT_RICE_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_RIC;
        break;
    case EVENT_FALL_CROP_FESTIVAL_INVITE:
    case EVENT_FALL_CROP_FESTIVAL_CONTEST:
    case EVENT_FALL_CROP_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_AUT;
        break;
    case EVENT_SNOW_FESTIVAL_INVITE:
    case EVENT_SNOW_FESTIVAL_CEREMONY:
    case EVENT_SNOW_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_SNO;
        break;
    case EVENT_DOG_FESTIVAL_TOMORROW:
    case EVENT_DOG_FESTIVAL_CONTEST:
    case EVENT_DOG_FESTIVAL_SETUP:
    case EVENT_YESTERDAYS_DOG_FESTIVAL:
        variant = FESTIVAL_DECORATION_DOG;
        break;
    case EVENT_WINTER_THANKSGIVING_FESTIVAL_DOORSTEP_GIFT:
    case EVENT_WINTER_THANKSGIVING_FESTIVAL_SPOUSE_GIFT:
        variant = FESTIVAL_DECORATION_WIN;
        break;
    case EVENT_FISHING_CONTEST_INVITE:
    case EVENT_FISHING_CONTEST:
    case EVENT_FISHING_CONTEST_SETUP:
        variant = FESTIVAL_DECORATION_FIS;
        break;
    case EVENT_NEW_YEARS_EVE_FESTIVAL_CEREMONY:
    case EVENT_NEW_YEARS_EVE_FESTIVAL_SETUP:
        variant = FESTIVAL_DECORATION_SOB;
        break;
    }
    return variant;
}

/* The child's name back to "child1". */
void GameState::child_name_reset()
{
    char name[] = "child1";

    child_name_set(name);
}

/* The field is cleared first so a shorter name leaves no tail (SCRIPT_CMD_CHILD_SET_NAME). */
void GameState::child_name_set(const char *name)
{
    MI_CpuFill8(child_name, 0, sizeof(child_name));
    MI_CpuCopy8(name, child_name, strlen(name));
}

/* The child's age in nights, which child_growth_tick counts (SCRIPT_CMD_CHILD_GROWTH_DAYS pushes
 * it). */
int GameState::child_nights_get()
{
    return (s16)stat_get(STAT_CHILD_NIGHTS);
}

/* One more night for the child (InhabitantManager's daily update): STAT_CHILD_STAGE becomes
 * CHILD_STAGE_TODDLER at CHILD_TODDLER_NIGHTS and CHILD_STAGE_CHILD at CHILD_CHILD_NIGHTS. */
void GameState::child_growth_tick()
{
    int nights;

    stat_add_clamped(STAT_CHILD_NIGHTS, 1);
    nights = stat_get(STAT_CHILD_NIGHTS);
    if (nights == CHILD_CHILD_NIGHTS)
        stat_set(STAT_CHILD_STAGE, CHILD_STAGE_CHILD);
    else if (nights == CHILD_TODDLER_NIGHTS)
        stat_set(STAT_CHILD_STAGE, CHILD_STAGE_TODDLER);
}

/* A ChildStage; the schedule picks the child's model by it. */
int GameState::child_growth_stage_get()
{
    return stat_get(STAT_CHILD_STAGE);
}

/* Every inhabitant record cleared (state INHABITANT_NOT_COME, schedule -1), then NPC_ELLIOT,
 * NPC_NATALIE, NPC_FELICIA, NPC_TARO and NPC_NOE start INHABITANT_PRESENT with days_on_island 1;
 * init_once's step. */
void GameState::inhabitant_records_reset()
{
    int i;

    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        inhabitant_records[i].new_icon_off = false;
        inhabitant_records[i].friendship = 0;
        inhabitant_records[i].status.days_since_contact = 0;
        inhabitant_records[i].status.talked_today = 0;
        inhabitant_records[i].status.talked_here = 0;
        inhabitant_records[i].status.neglect = 0;
        inhabitant_records[i].status.gift_today = 0;
        inhabitant_records[i].status.away_days_left = 0;
        inhabitant_records[i].status.state = INHABITANT_NOT_COME;
        inhabitant_records[i].status.met = 0;
        inhabitant_records[i].days_on_island = 0;
        inhabitant_records[i].schedule = -1;
    }
    inhabitant_records[NPC_ELLIOT].status.state = INHABITANT_PRESENT;
    inhabitant_records[NPC_ELLIOT].days_on_island = 1;
    inhabitant_records[NPC_NATALIE].status.state = INHABITANT_PRESENT;
    inhabitant_records[NPC_NATALIE].days_on_island = 1;
    inhabitant_records[NPC_FELICIA].status.state = INHABITANT_PRESENT;
    inhabitant_records[NPC_FELICIA].days_on_island = 1;
    inhabitant_records[NPC_TARO].status.state = INHABITANT_PRESENT;
    inhabitant_records[NPC_TARO].days_on_island = 1;
    inhabitant_records[NPC_NOE].status.state = INHABITANT_PRESENT;
    inhabitant_records[NPC_NOE].days_on_island = 1;
}

/* The record's friendship points plus amount scaled by friendship_scale, within 0 and 0xFFFF
 * for a resident or 0xFF for a visitor; nothing while the inhabitant is engaged (engagement_state).
 */
void GameState::inhabitant_friendship_add(int npc, int amount)
{
    s32 friendship;

    /* NPC_CHILD is not mapped to NPC_CHILD_A / _B here as in inhabitant_friendship_get, and it lies
     * past the end of inhabitant_records: pass the child's own record. */
    if (engagement_state(npc) != COUPLE_NONE)
        return;
    /* The scale applies to losses too: Friendship Pendants multiply neglect, littering and
     * bad-gift losses as well as gains. */
    float scale = friendship_scale;
    /* The cast truncates toward zero: a visitor's 1-point talk (VISITOR_TALK_FRIENDSHIP) stays 1
     * under the S or M pendant (1.2, 1.5). */
    friendship = inhabitant_records[npc].friendship + (s32)((float)amount * scale);
    friendship = std::max<s32>(friendship, 0);
    if (InhabitantManager::instance()->is_resident(npc))
        friendship = std::min<s32>(friendship, 0xFFFF);
    else
        friendship = std::min<s32>(friendship, 0xFF);
    inhabitant_records[npc].friendship = friendship;
}

/* Set the record's friendship points, unless the inhabitant is engaged (engagement_state). No
 * clamp, unlike inhabitant_friendship_add: is_resident's answer is unused, so a visitor can be set
 * above 0xFF. */
void GameState::inhabitant_friendship_set(NpcId npc, int value)
{
    if (engagement_state(npc) != COUPLE_NONE)
        return;
    InhabitantManager::instance()->is_resident(npc);
    inhabitant_records[npc].friendship = value;
}

/* The record's friendship points; NPC_CHILD is record NPC_CHILD_A or _B by STAT_CHILD_IS_GIRL. */
u32 GameState::inhabitant_friendship_get(int npc)
{
    if (npc == NPC_CHILD)
        npc = stat_get(STAT_CHILD_IS_GIRL) == 0 ? NPC_CHILD_A : NPC_CHILD_B;
    return inhabitant_records[npc].friendship;
}

void GameState::inhabitant_state_set(int npc, int state)
{
    inhabitant_records[npc].status.state = state;
}

int GameState::inhabitant_state_get(int npc)
{
    return inhabitant_records[npc].status.state;
}

/* How many inhabitants have come to the island, on it now or away. */
u8 GameState::inhabitants_come_count()
{
    u8 count = 0;
    int i;

    for (i = 0; i < NPC_RECORD_COUNT; i++) {
        int state = inhabitant_records[i].status.state;
        if (state == INHABITANT_PRESENT || state == INHABITANT_AWAY)
            count++;
    }
    return count;
}

void GameState::inhabitant_days_since_contact_set(int npc, int value)
{
    inhabitant_records[npc].status.days_since_contact = value;
}

/* At most 30. */
void GameState::inhabitant_days_since_contact_inc(int npc)
{
    if (inhabitant_records[npc].status.days_since_contact < INHABITANT_CONTACT_DAYS_MAX)
        inhabitant_records[npc].status.days_since_contact++;
}

int GameState::inhabitant_days_since_contact_get(int npc)
{
    return inhabitant_records[npc].status.days_since_contact;
}

void GameState::inhabitant_talked_today_set(int npc, bool value)
{
    inhabitant_records[npc].status.talked_today = value;
}

bool GameState::inhabitant_talked_today(int npc)
{
    return inhabitant_records[npc].status.talked_today == 1;
}

void GameState::inhabitant_talked_here_set(int npc, bool value)
{
    inhabitant_records[npc].status.talked_here = value;
}

bool GameState::inhabitant_talked_here(NpcId npc)
{
    return inhabitant_records[npc].status.talked_here == 1;
}

/* Within 0..10 (the field is written, then clamped as read back). */
void GameState::inhabitant_neglect_set(int npc, int value)
{
    InhabitantStatus *status = &inhabitant_records[npc].status;
    int level;

    status->neglect = value;
    level = status->neglect;
    if (level <= 0)
        level = 0;
    status->neglect = level;
    level = status->neglect;
    if (level >= INHABITANT_NEGLECT_MAX)
        level = INHABITANT_NEGLECT_MAX;
    status->neglect = level;
}

int GameState::inhabitant_neglect_get(int npc)
{
    return inhabitant_records[npc].status.neglect;
}

/* Within 0..30, as inhabitant_neglect_set. */
void GameState::inhabitant_away_days_left_set(int npc, int value)
{
    InhabitantStatus *status = &inhabitant_records[npc].status;
    int days;

    status->away_days_left = value;
    days = status->away_days_left;
    if (days <= 0)
        days = 0;
    status->away_days_left = days;
    days = status->away_days_left;
    if (days >= INHABITANT_AWAY_DAYS_MAX)
        days = INHABITANT_AWAY_DAYS_MAX;
    status->away_days_left = days;
}

int GameState::inhabitant_away_days_left_get(int npc)
{
    return inhabitant_records[npc].status.away_days_left;
}

void GameState::inhabitant_days_on_island_set(int npc, int value)
{
    inhabitant_records[npc].days_on_island = value;
}

/* At most 16. */
void GameState::inhabitant_days_on_island_inc(int npc)
{
    int value = ++inhabitant_records[npc].days_on_island;

    if (value >= INHABITANT_ISLAND_DAYS_MAX)
        value = INHABITANT_ISLAND_DAYS_MAX;
    inhabitant_records[npc].days_on_island = value;
}

int GameState::inhabitant_days_on_island_get(int npc)
{
    return inhabitant_records[npc].days_on_island;
}

bool GameState::inhabitant_new_icon_off(int npc)
{
    return inhabitant_records[npc].new_icon_off != false;
}

void GameState::inhabitant_new_icon_clear(int npc)
{
    inhabitant_records[npc].new_icon_off = true;
}

/* The records object hears of it (RecordsObject::birthday_gift_add) when the field goes
 * from 0 to set. */
void GameState::inhabitant_gift_today_set(int npc, bool value)
{
    if (value) {
        if (inhabitant_records[npc].status.gift_today == 0)
            RecordsObject::instance()->birthday_gift_add(npc, 1);
    }
    inhabitant_records[npc].status.gift_today = value;
}

bool GameState::inhabitant_gift_today(int npc)
{
    return inhabitant_records[npc].status.gift_today == 1;
}

void GameState::inhabitant_met_set(int npc, int value)
{
    inhabitant_records[npc].status.met = value;
}

bool GameState::inhabitant_met(int npc)
{
    return inhabitant_records[npc].status.met == 1;
}

/* The index of the schedule ScheduleLoader chose for inhabitant `npc` this morning. */
void GameState::inhabitant_schedule_set(int npc, int schedule)
{
    inhabitant_records[npc].schedule = schedule;
}

int GameState::inhabitant_schedule_get(int npc)
{
    return inhabitant_records[npc].schedule;
}

/* Whether the inhabitant is engaged, a CoupleState: to the player (STAT_FIANCE holds the fiance(e)
 * until the wedding, SCRIPT_CMD_WEDDING, clears it), to the rival (a rival couple once its fourth
 * event is seen and before its wedding). inhabitant_friendship_add and _set leave the record alone
 * while the inhabitant is engaged. */
CoupleState GameState::engagement_state(int inhabitant)
{
    if (stat_get(STAT_FIANCE) == inhabitant) {
        return COUPLE_WITH_PLAYER;
    }

    switch (inhabitant) {
    case NPC_VAUGHN:
    case NPC_SABRINA:
        if (stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EVENT_4_SEEN) == 1 &&
            stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_WEDDING_HELD) == 0) {
            return COUPLE_WITH_RIVAL;
        }
        break;
    case NPC_ELLIOT:
    case NPC_JULIA:
        if (stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EVENT_4_SEEN) == 1 &&
            stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_WEDDING_HELD) == 0) {
            return COUPLE_WITH_RIVAL;
        }
        break;
    case NPC_DENNY:
    case NPC_LANNA:
        if (stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EVENT_4_SEEN) == 1 &&
            stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_WEDDING_HELD) == 0) {
            return COUPLE_WITH_RIVAL;
        }
        break;
    case NPC_PIERRE:
    case NPC_NATALIE:
        if (stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EVENT_4_SEEN) == 1 &&
            stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_WEDDING_HELD) == 0) {
            return COUPLE_WITH_RIVAL;
        }
        break;
    }
    return COUPLE_NONE;
}

/* Whether the inhabitant is married, a CoupleState: to the player (SCRIPT_CMD_WEDDING sets
 * STAT_MARRIED and STAT_SPOUSE), to the rival (a rival couple once its wedding is held). */
CoupleState GameState::marriage_state(int inhabitant)
{
    if (stat_get(STAT_MARRIED) != 0) {
        if (stat_get(STAT_SPOUSE) == inhabitant)
            return COUPLE_WITH_PLAYER;
    }
    switch (inhabitant) {
    case NPC_VAUGHN:
    case NPC_SABRINA:
        if (stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_WEDDING_HELD) == 1)
            return COUPLE_WITH_RIVAL;
        break;
    case NPC_ELLIOT:
    case NPC_JULIA:
        if (stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_WEDDING_HELD) == 1)
            return COUPLE_WITH_RIVAL;
        break;
    case NPC_DENNY:
    case NPC_LANNA:
        if (stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_WEDDING_HELD) == 1)
            return COUPLE_WITH_RIVAL;
        break;
    case NPC_PIERRE:
    case NPC_NATALIE:
        if (stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_WEDDING_HELD) == 1)
            return COUPLE_WITH_RIVAL;
        break;
    }
    return COUPLE_NONE;
}

/* Whether a family is expecting a child: its expecting stat reads 1 and its born stat 0. The
 * nightly refresh counts the days the player's family is expecting while this holds; the others are
 * the rival couples, from the doctor's news until they leave for the birth. */
bool GameState::expecting_child(ExpectingFamily family)
{
    if (family == FAMILY_PLAYER) {
        if (stat_get(STAT_EXPECTING) == 1) {
            if (stat_get(STAT_BIRTH_DONE) == 0) {
                return true;
            }
        }
        return false;
    }

    switch (family) {
    case FAMILY_ELLIOT_JULIA:
        if (stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_EXPECTING) == 1) {
            if (stat_get(STAT_RIVAL_EVENTS_ELLIOT_JULIA + RIVAL_LEFT_FOR_BIRTH) == 0) {
                return true;
            }
        }
        return false;
    case FAMILY_VAUGHN_SABRINA:
        if (stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_EXPECTING) == 1) {
            if (stat_get(STAT_RIVAL_EVENTS_VAUGHN_SABRINA + RIVAL_LEFT_FOR_BIRTH) == 0) {
                return true;
            }
        }
        return false;
    case FAMILY_DENNY_LANNA:
        if (stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_EXPECTING) == 1) {
            if (stat_get(STAT_RIVAL_EVENTS_DENNY_LANNA + RIVAL_LEFT_FOR_BIRTH) == 0) {
                return true;
            }
        }
        return false;
    case FAMILY_PIERRE_NATALIE:
        if (stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_EXPECTING) == 1) {
            if (stat_get(STAT_RIVAL_EVENTS_PIERRE_NATALIE + RIVAL_LEFT_FOR_BIRTH) == 0) {
                return true;
            }
        }
        return false;
    }
    return false;
}

/* The other protagonist (NPC_CHELSEA, or NPC_MARK by STAT_PLAYER_IS_GIRL), a child (NPC_CHILD_A or
 * NPC_CHILD_B) and every resident (residents_all_come) have come. */
bool GameState::residents_and_family_come()
{
    if (stat_get(STAT_PLAYER_IS_GIRL) == 0) {
        if (inhabitant_state_get(NPC_CHELSEA) == INHABITANT_NOT_COME)
            return false;
    } else if (inhabitant_state_get(NPC_MARK) == INHABITANT_NOT_COME) {
        return false;
    }
    if (inhabitant_state_get(NPC_CHILD_A) == INHABITANT_NOT_COME &&
        inhabitant_state_get(NPC_CHILD_B) == INHABITANT_NOT_COME)
        return false;
    if (!residents_all_come())
        return false;
    return true;
}

/* Every resident (NPC_VAUGHN .. NPC_HARVEST_GODDESS) has come, but the children and Karen, Popuri,
 * Dr. Trent and Cliff. */
bool GameState::residents_all_come()
{
    int i;

    for (i = NPC_VAUGHN; i < NPC_NOE; i++) {
        if (i == NPC_KAREN || i == NPC_POPURI || i == NPC_DR_TRENT || i == NPC_CLIFF ||
            i == NPC_CHILD_A || i == NPC_CHILD_B)
            continue;
        if (inhabitant_state_get(i) == INHABITANT_NOT_COME)
            return false;
    }
    return true;
}

/* Every visitor (NPC_KIPP .. NPC_BEA) has come: the records from NPC_NOE to NPC_BROOK but the
 * Harvest Sprites (NPC_NOE .. NPC_MANFRED) and the babies (NPC_EMMA .. NPC_BROOK). */
bool GameState::visitors_all_come()
{
    int i;

    for (i = NPC_NOE; i < NPC_HORSE; i++) {
        if ((i >= NPC_NOE && i <= NPC_MANFRED) || (i >= NPC_EMMA && i <= NPC_BROOK))
            continue;
        if (inhabitant_state_get(i) == INHABITANT_NOT_COME)
            return false;
    }
    return true;
}

/* The animals' step of init_once (nothing to do; the records start free). */
void GameState::init_animals()
{
}

/* Sets up the first free animal record (AnimalRecord::init); its index, or -1 when all 26 are in
 * use. */
int GameState::animal_add(int name, int type, int friendship)
{
    unsigned int i;
    AnimalRecord *object = animals;

    for (i = 0; i < ANIMAL_RECORD_COUNT; i++) {
        if (object->is_free()) {
            animals[i].init(name, type, friendship);
            return i;
        }
        object++;
    }
    return -1;
}

/* The night's step of the animals: frees the egg records, steps every animal
 * (AnimalRecord::night_update), then keeps the new day's weather for them. */
void GameState::animals_night_update()
{
    unsigned int i;
    EggRecord *egg;
    unsigned int j;
    AnimalRecord *animal;

    /* An egg left lying is lost: every slot is freed before tonight's hens lay. */
    egg = eggs;
    for (i = 0; i < EGG_RECORD_COUNT; i++) {
        egg->set_free();
        egg++;
    }
    animal = animals;
    for (j = 0; j < ANIMAL_RECORD_COUNT; j++) {
        if (!animal->is_free())
            animal->night_update();
        animal++;
    }
    animal_weather_store();
}

/* Whether the player has an animal of this type. */
bool GameState::has_animal(AnimalType type)
{
    return find_if(animals_begin(), animals_end(), AnimalTypeIs(type)) != animals_end();
}

/* How many animals of this type the player has. */
u32 GameState::animal_count(AnimalType type)
{
    return count_if(animals_begin(), animals_end(), AnimalTypeIs(type));
}

/* The animals of `category`'s kind, as the records screens count them: an AnimalType names its kind
 * (the chickens, the cows, the sheep, the dog or the horse); 0 for any other. */
int GameState::animal_category_count(AnimalType category)
{
    int count = 0;

    switch (category) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        count = animal_count(ANIMAL_CHICK);
        count += animal_count(ANIMAL_CHICKEN);
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        count = animal_count(ANIMAL_CALF);
        count += animal_count(ANIMAL_COW);
        count += animal_count(ANIMAL_COW_PREGNANT);
        break;
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        count = animal_count(ANIMAL_LAMB);
        count += animal_count(ANIMAL_SHEEP);
        count += animal_count(ANIMAL_SHEEP_NAKED);
        count += animal_count(ANIMAL_SHEEP_PREGNANT);
        break;
    case ANIMAL_DOG:
        count = animal_count(ANIMAL_DOG);
        break;
    case ANIMAL_HORSE:
        count = animal_count(ANIMAL_HORSE);
        break;
    }
    return count;
}

/* The serial of the first animal of this type, -1 when none. */
int GameState::animal_serial_by_type(AnimalType type)
{
    AnimalRecord *record = find_if(animals_begin(), animals_end(), AnimalTypeIs(type));

    /* The serial doubles as the animals index: these 26 are the only AnimalRecords, numbered
     * in order as they are constructed. */
    return record != animals_end() ? record->serial : -1;
}

AnimalEventGroupSlots::AnimalEventGroupSlots()
{
    clear();
}

AnimalEventGroupSlots::~AnimalEventGroupSlots()
{
}

bool AnimalEventGroupSlots::slot_alloc(int index)
{
    unsigned int i = 0;

    do {
        if (!slot_used(i)) {
            slot_set(i, index);
            return true;
        }
        i++;
    } while (i < ANIMAL_EVENT_GROUP_SLOTS);
    return false;
}

void AnimalEventGroupSlots::clear()
{
    unsigned int i;

    for (i = 0; i < ANIMAL_EVENT_GROUP_SLOTS; i++) {
        slot_clear(i);
    }
}

bool AnimalEventGroupSlots::any_used()
{
    unsigned int i;

    for (i = 0; i < ANIMAL_EVENT_GROUP_SLOTS; i++) {
        if (slot_used(i))
            return true;
    }
    return false;
}

/* The animal in `slot`, or 0 when the slot is free. */
AnimalRecord *AnimalEventGroupSlots::slot_animal(unsigned int slot)
{
    if (!slot_used(slot))
        return 0;
    return &GameState::instance()->animals[slots[slot]];
}

void AnimalEventGroupSlots::slot_set(unsigned int slot, int index)
{
    slots[slot] = index;
}

void AnimalEventGroupSlots::slot_clear(unsigned int slot)
{
    slots[slot] = -1;
}

bool AnimalEventGroupSlots::slot_used(unsigned int slot)
{
    return slots[slot] != -1;
}

WildDogRecord::WildDogRecord()
{
    x = 0;
    z = 0;
    patience = 0;
    prowling = false;
}

/* The wild dog's step of init_once (nothing to do; the constructor zeroed the
 * record). */
void GameState::init_wild_dog()
{
}

/* The wild dog's position when it left the map. */
void GameState::wild_dog_pos_set(int x, int z)
{
    wild_dog.x = x;
    wild_dog.z = z;
}

void GameState::wild_dog_patience_set(int value)
{
    wild_dog.patience = value;
}

void GameState::wild_dog_prowling_set(bool value)
{
    wild_dog.prowling = value;
}

void GameState::wild_dog_pos_get(int *x, int *z)
{
    *x = wild_dog.x;
    *z = wild_dog.z;
}

u8 GameState::wild_dog_patience_get()
{
    return wild_dog.patience;
}

bool GameState::wild_dog_is_prowling()
{
    return wild_dog.prowling;
}

/* The eggs' step of init_once (nothing to do; the constructor freed the
 * records). */
void GameState::init_eggs()
{
}

/* Puts a laying chicken's egg in the first free egg record and returns its index, or
 * -1 when all twelve are used (AnimalRecord::egg_lay). */
int GameState::egg_add(AnimalRecord *animal)
{
    unsigned int i;

    for (i = 0; i < EGG_RECORD_COUNT; i++) {
        if (eggs[i].is_free()) {
            eggs[i].init_from_animal(animal);
            return i;
        }
    }
    return -1;
}

void GameState::ranch_name_reset()
{
    char name[] = "Farm2";

    ranch_name_set(name);
}

/* The field is cleared first so a shorter name leaves no tail. */
void GameState::ranch_name_set(const char *name)
{
    MI_CpuFill8(ranch_name, 0, sizeof(ranch_name));
    MI_CpuCopy8(name, ranch_name, strlen(name));
}

/* Copies the whole table and takes the first name. */
void GameState::island_name_reset()
{
    const char *names[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Sunny",
        /* LANGUAGE_FRENCH */ "Sunny",
        /* LANGUAGE_GERMAN */ "Sonnen",
        /* LANGUAGE_ITALIAN */ "Solare",
        /* LANGUAGE_SPANISH */ "Sunny",
    };

    island_name_set(names[LANGUAGE_ENGLISH]);
}

void GameState::island_name_set(const char *name)
{
    MI_CpuFill8(island_name, 0, sizeof(island_name));
    MI_CpuCopy8(name, island_name, strlen(name));
}

/* Every game stat back to its default. */
void GameState::stats_defaults_apply()
{
    int i;

    for (i = 0; i < STAT_ID_COUNT; i++) {
        switch (game_stat_bank_get(i)) {
        case STAT_BANK_BITS:
            if (game_stat_default_get(i) != 0)
                stat_bits[i / STAT_BITS_PER_WORD] |= 1 << (i % STAT_BITS_PER_WORD);
            else
                stat_bits[i / STAT_BITS_PER_WORD] &= ~(1 << (i % STAT_BITS_PER_WORD));
            break;
        case STAT_BANK_BYTES:
            stat_bytes[i - STAT_BANK_BYTES_FIRST] = game_stat_default_get(i);
            break;
        case STAT_BANK_HALVES:
            stat_halves[i - STAT_BANK_HALVES_FIRST] = game_stat_default_get(i);
            break;
        case STAT_BANK_WORDS:
            stat_words[i - STAT_BANK_WORDS_FIRST] = game_stat_default_get(i);
            break;
        }
    }
}

/* No clamp to the stat's maximum: the value is only cut to its bank's width (a byte stat keeps
 * the low 8 bits, a bit stat stores any nonzero as 1). */
void GameState::stat_set(int id, int value)
{
    switch (game_stat_bank_get(id)) {
    case STAT_BANK_BITS:
        if (value != 0)
            stat_bits[id / STAT_BITS_PER_WORD] |= 1 << (id % STAT_BITS_PER_WORD);
        else
            stat_bits[id / STAT_BITS_PER_WORD] &= ~(1 << (id % STAT_BITS_PER_WORD));
        return;
    case STAT_BANK_BYTES:
        stat_bytes[id - STAT_BANK_BYTES_FIRST] = value;
        return;
    case STAT_BANK_HALVES:
        stat_halves[id - STAT_BANK_HALVES_FIRST] = value;
        return;
    case STAT_BANK_WORDS:
        stat_words[id - STAT_BANK_WORDS_FIRST] = value;
        return;
    }
}

/* Unsigned: the callers compare stats unsigned. */
u32 GameState::stat_get(int id)
{
    switch (game_stat_bank_get(id)) {
    case STAT_BANK_BITS:
        return (stat_bits[id / STAT_BITS_PER_WORD] & (1u << (id % STAT_BITS_PER_WORD))) != 0;
    case STAT_BANK_BYTES:
        return stat_bytes[id - STAT_BANK_BYTES_FIRST];
    case STAT_BANK_HALVES:
        return stat_halves[id - STAT_BANK_HALVES_FIRST];
    case STAT_BANK_WORDS:
        return stat_words[id - STAT_BANK_WORDS_FIRST];
    default:
        return 0;
    }
}

/* Capped at the stat's maximum (the bit bank has no arithmetic). */
void GameState::stat_add_clamped(int id, unsigned int amount)
{
    /* amount is unsigned: subtract with stat_sub_clamped, as SCRIPT_CMD_STAT_ADD does for a
     * negative value. */
    s32 max = game_stat_max_get(id);

    switch (game_stat_bank_get(id)) {
    case STAT_BANK_BYTES:
        if (max - stat_bytes[id - STAT_BANK_BYTES_FIRST] < amount)
            stat_bytes[id - STAT_BANK_BYTES_FIRST] = max;
        else
            stat_bytes[id - STAT_BANK_BYTES_FIRST] += amount;
        return;
    case STAT_BANK_HALVES:
        if (max - stat_halves[id - STAT_BANK_HALVES_FIRST] < amount)
            stat_halves[id - STAT_BANK_HALVES_FIRST] = max;
        else
            stat_halves[id - STAT_BANK_HALVES_FIRST] += amount;
        return;
    case STAT_BANK_WORDS:
        if ((unsigned int)(max - stat_words[id - STAT_BANK_WORDS_FIRST]) < amount)
            stat_words[id - STAT_BANK_WORDS_FIRST] = max;
        else
            stat_words[id - STAT_BANK_WORDS_FIRST] += amount;
        return;
    case STAT_BANK_BITS:
        return;
    }
}

/* Floored at zero. */
void GameState::stat_sub_clamped(int id, unsigned int amount)
{
    switch (game_stat_bank_get(id)) {
    case STAT_BANK_BITS:
        break;
    case STAT_BANK_BYTES:
        if (stat_bytes[id - STAT_BANK_BYTES_FIRST] < amount)
            stat_bytes[id - STAT_BANK_BYTES_FIRST] = 0;
        else
            stat_bytes[id - STAT_BANK_BYTES_FIRST] -= amount;
        break;
    case STAT_BANK_HALVES:
        if (stat_halves[id - STAT_BANK_HALVES_FIRST] < amount)
            stat_halves[id - STAT_BANK_HALVES_FIRST] = 0;
        else
            stat_halves[id - STAT_BANK_HALVES_FIRST] -= amount;
        break;
    case STAT_BANK_WORDS:
        if ((unsigned int)stat_words[id - STAT_BANK_WORDS_FIRST] < amount)
            stat_words[id - STAT_BANK_WORDS_FIRST] = 0;
        else
            stat_words[id - STAT_BANK_WORDS_FIRST] -= amount;
        break;
    }
}

/* The stat's maximum (a milestone check stops at it). */
int GameState::stat_max_get(GameStatId id)
{
    return game_stat_max_get(id);
}

/* Empty the morning events and the deferred events. */
void GameState::pending_queues_init()
{
    int i;

    MIi_CpuClear16(0xffff, morning_events, sizeof morning_events);
    for (i = 0; i < PENDING_EVENT_COUNT; i++) {
        pending_events[i].id = -1;
        pending_events[i].event_arg_a = 0;
    }
}

/* Queue a Script.bin event id (an inhabitant's morning scene, one plays per
 * morning) unless it is queued already or the queue is full. */
void GameState::morning_event_add(int id)
{
    int i;

    for (i = 0; i < MORNING_EVENT_COUNT; i++) {
        if (morning_events[i] == id)
            return;
        if (morning_events[i] == -1) {
            morning_events[i] = id;
            return;
        }
    }
}

/* Take the head; the rest move up one slot. */
int GameState::morning_event_pop()
{
    short first = morning_events[0];
    long i;

    for (i = 1; i < MORNING_EVENT_COUNT; i++)
        morning_events[i - 1] = morning_events[i];
    morning_events[MORNING_EVENT_COUNT - 1] = -1;
    return first;
}

/* The head, or -1 when the queue is empty. */
int GameState::morning_event_peek()
{
    if (morning_events_empty())
        return -1;
    return morning_events[0];
}

bool GameState::morning_events_empty()
{
    return (morning_events[0] == -1);
}

/* Queue a deferred event unless it is queued already. */
void GameState::pending_event_add(int id, int param_a, int param_b)
{
    int i;

    for (i = 0; i < PENDING_EVENT_COUNT; i++) {
        /* Matched by id alone: an event already waiting with other arguments drops this one, and
         * so does a full queue (PENDING_EVENT_COUNT). */
        if (pending_events[i].id == id)
            return;
        if (pending_events[i].id == -1) {
            pending_events[i].id = id;
            pending_events[i].event_arg_a = param_a;
            pending_events[i].event_arg_b = param_b;
            return;
        }
    }
}

/* Take the first deferred event: its id, its parameters to out_a / out_b. */
EventId GameState::pending_event_pop(int *out_a, int *out_b)
{
    short id = pending_events[0].id;
    int i;

    *out_a = pending_events[0].event_arg_a;
    *out_b = pending_events[0].event_arg_b;
    for (i = 1; i < PENDING_EVENT_COUNT; i++) {
        pending_events[i - 1].id = pending_events[i].id;
        pending_events[i - 1].event_arg_a = pending_events[i].event_arg_a;
        pending_events[i - 1].event_arg_b = pending_events[i].event_arg_b;
    }
    pending_events[PENDING_EVENT_COUNT - 1].id = -1;
    return (EventId)id;
}

bool GameState::pending_events_empty()
{
    return (pending_events[0].id == -1);
}

void GameState::fish_book_clear()
{
    MI_CpuFill8(fish_book, 0, sizeof(fish_book));
}

const s32 fish_book_record_max = GAME_COUNTER_MAX;
const u32 fish_book_total_max = 4000000000u;

/* Kept within the book's bounds. */
void GameState::fish_catches_add(int fish, int count)
{
    fish_book[fish].catches += count;
    fish_book[fish].catches = std::min<s32>(fish_book[fish].catches, fish_book_record_max);
    fish_book[fish].catches = std::max<s32>(fish_book[fish].catches, 0);
}

int GameState::fish_catches_get(int fish)
{
    return fish_book[fish].catches;
}

void GameState::fish_best_size_set(int fish, u8 size)
{
    fish_book[fish].best_size = size;
}

u8 GameState::fish_best_size_get(int fish)
{
    return fish_book[fish].best_size;
}

void GameState::fish_rank_set(int fish, s8 rank)
{
    fish_book[fish].rank = rank;
}

int GameState::fish_rank_get(unsigned int fish)
{
    return fish_book[fish].rank;
}

/* Every fish's catches, the sum capped at fish_book_total_max (4,000,000,000). The sum is returned
 * as an int, so above 2,147,483,647 it comes out negative. */
int GameState::fish_catches_total()
{
    u32 total = 0;
    int i;

    for (i = 0; i < FISH_BOOK_COUNT; i++) {
        total += fish_catches_get(i);
        total = min_u32(total, fish_book_total_max);
    }
    return total;
}

/* The fish caught at least once. */
int GameState::fish_species_caught()
{
    int count = 0;
    int i;

    for (i = 0; i < FISH_BOOK_COUNT; i++) {
        if (fish_book[i].catches != 0)
            count++;
    }
    return count;
}

/* An empty journal, every recorded ingredient -1. */
void GameState::recipe_journal_clear()
{
    int i, j;

    MI_CpuFill8(recipe_journal, 0, sizeof(recipe_journal));
    for (i = 0; i < RECIPE_JOURNAL_COUNT; i++) {
        for (j = 0; j < RECIPE_INGREDIENTS; j++)
            recipe_journal[i].ingredients[j] = -1;
    }
}

void GameState::recipe_known_set(int dish, int known)
{
    recipe_journal[recipe_index(dish)].known = known;
}

bool GameState::recipe_known_get(int dish)
{
    return recipe_journal[recipe_index(dish)].known != 0;
}

void GameState::recipe_best_set(int dish, const u8 *grades)
{
    int index = recipe_index(dish);
    DishGrades *best = &recipe_journal[index].best;

    best->quality = grades[ITEM_GRADE_QUALITY];
    best->size = grades[ITEM_GRADE_SIZE];
    best->freshness = grades[ITEM_GRADE_FRESHNESS];
}

DishGrades *GameState::recipe_best_get(int dish)
{
    return &recipe_journal[recipe_index(dish)].best;
}

/* The learned recipes, Mayonnaise, Yogurt, Butter and the dishes ITEM_SALAD up to the
 * Failed Dish. */
int GameState::recipes_known_count()
{
    int count = 0;
    int i;

    if (recipe_known_get(ITEM_MAYONNAISE))
        count++;
    if (recipe_known_get(ITEM_YOGURT))
        count++;
    if (recipe_known_get(ITEM_BUTTER))
        count++;
    for (i = ITEM_SALAD; i < ITEM_FAILED_DISH; i++) {
        if (recipe_known_get(i))
            count++;
    }
    return count;
}

/* A dish's record in the journal and in cookstuff.bin / cooktopping.bin: the dishes
 * ITEM_SALAD..ITEM_FAILED_DISH - 1 are 0..191, then Mayonnaise, Yogurt, Butter; anything else (the
 * Failed Dish too) 0. */
int GameState::recipe_index(int dish)
{
    if (dish >= ITEM_SALAD && dish < ITEM_FAILED_DISH)
        return dish - ITEM_SALAD;
    if (dish == ITEM_MAYONNAISE)
        return RECIPE_JOURNAL_MAYONNAISE;
    if (dish == ITEM_YOGURT)
        return RECIPE_JOURNAL_YOGURT;
    if (dish == ITEM_BUTTER)
        return RECIPE_JOURNAL_BUTTER;
    /* Row 0 is ITEM_SALAD's: any other item reads and writes the Salad's journal entry. */
    return 0;
}

/* Written in the recipe book. */
bool GameState::recipe_recorded_get(int dish)
{
    return recipe_journal[recipe_index(dish)].recorded != 0;
}

void GameState::recipe_recorded_set(int dish, bool recorded)
{
    if (recorded)
        recipe_journal[recipe_index(dish)].recorded = 1;
    else
        recipe_journal[recipe_index(dish)].recorded = 0;
}

int GameState::recipe_ingredient_get(int dish, int index)
{
    return recipe_journal[recipe_index(dish)].ingredients[index];
}

void GameState::recipe_ingredient_set(int dish, int item, int index)
{
    recipe_journal[recipe_index(dish)].ingredients[index] = item;
}

void GameState::recipe_ingredients_clear(int dish)
{
    int index = recipe_index(dish);
    int i;

    for (i = 0; i < RECIPE_INGREDIENTS; i++)
        recipe_journal[index].ingredients[i] = -1;
}

void GameState::minerals_dug_clear()
{
    MI_CpuFill8(minerals_dug, 0, sizeof(minerals_dug));
}

const s32 minerals_dug_max = GAME_COUNTER_MAX;

/* The counters are the ores (ITEM_JUNK_ORE and up) and ITEM_LITHOGRAPH, the last. */
void GameState::minerals_dug_add(int item, int count)
{
    /* No range check: an item outside the ores and ITEM_LITHOGRAPH lands outside
     * minerals_dug. The caller filters (Player's hoe dig). */
    int slot = (item != ITEM_LITHOGRAPH) ? item - ITEM_JUNK_ORE : MINERALS_DUG_LITHOGRAPH_SLOT;

    minerals_dug[slot] += count;
    minerals_dug[slot] = std::min<s32>(minerals_dug[slot], minerals_dug_max);
    minerals_dug[slot] = std::max<s32>(minerals_dug[slot], 0);
}

int GameState::minerals_dug_get(int item)
{
    int slot = (item != ITEM_LITHOGRAPH) ? item - ITEM_JUNK_ORE : MINERALS_DUG_LITHOGRAPH_SLOT;

    return minerals_dug[slot];
}

int GameState::minerals_dug_total()
{
    s32 total = 0;
    int i;

    for (i = 0; i < MINERALS_DUG_COUNT; i++) {
        total += minerals_dug[i];
        total = std::min<s32>(total, minerals_dug_max);
    }
    return total;
}

int GameState::minerals_dug_kinds()
{
    int count = 0;
    int i;

    for (i = 0; i < MINERALS_DUG_COUNT; i++) {
        if (minerals_dug[i] != 0)
            count++;
    }
    return count;
}

void GameState::shipping_records_clear()
{
    MI_CpuFill8(shipping_records, 0, sizeof(shipping_records));
}

int GameState::shipping_kinds()
{
    int count = 0;
    int i;

    for (i = 0; i < SHIPPING_RECORD_COUNT; i++) {
        if (shipping_records[i].count != 0)
            count++;
    }
    return count;
}

void GameState::shipping_rank_set(int item, s8 rank)
{
    shipping_records[item - ITEM_TURNIP].rank = rank;
}

s8 GameState::shipping_rank_get(int item)
{
    return shipping_records[item - ITEM_TURNIP].rank;
}

const s32 shipping_total_max = GAME_COUNTER_MAX;

/* ITEM_ALEXANDRITE_2 counts as ITEM_ALEXANDRITE; a shipment also raises the season's shipping stats
 * (STAT_ITEMS_SHIPPED_SEASON, then by kind) and the records object's. */
void GameState::shipping_add(int item, int count)
{
    s32 *shipped;

    /* BUG: seeds thrown into the bin can teach a recipe. `item` is not tested: the records start at
     * ITEM_TURNIP, but the bin's script passes whatever was thrown in. A tool or a seed bag, below
     * ITEM_TURNIP, adds its count to recipe_journal or minerals_dug in front of the records (for
     * Turnip Seeds the byte that says Cooked Rice is known), and a number past the records adds to
     * what follows them. A rock of the mine on the ranch can give a number far below zero
     * (break_object_yield): three of -314 count up the words of the player's engagement, and six
     * nights later there is a wedding with Chelsea. */
    /* Only the count folds ITEM_ALEXANDRITE_2 into ITEM_ALEXANDRITE; shipping_best_set and
     * shipping_milestone_check take the id as given. */
    if (item == ITEM_ALEXANDRITE_2)
        item = ITEM_ALEXANDRITE;
    shipped = &shipping_records[item - ITEM_TURNIP].count;
    *shipped += count;
    *shipped = std::min<s32>(*shipped, shipping_total_max);
    *shipped = std::max<s32>(*shipped, 0);
    if (count > 0) {
        stat_add_clamped(STAT_ITEMS_SHIPPED_SEASON, count);
        if ((u32)(item - ITEM_FISH_S) <= ITEM_FISH_L - ITEM_FISH_S)
            stat_add_clamped(STAT_FISH_SHIPPED_SEASON, count);
        if (item == ITEM_RICE || item == ITEM_RAW_RICE) {
            stat_add_clamped(STAT_RICE_SHIPPED_SEASON, count);
            stat_add_clamped(STAT_RICE_SHIPPED_YEAR, count);
        }
        if (item >= ITEM_JUNK_ORE && item < ITEM_THE_SPRING_SUN)
            stat_add_clamped(STAT_ORE_SHIPPED_SEASON, count);
        if (item >= ITEM_TURNIP && item <= ITEM_BELL_PEPPER)
            stat_add_clamped(STAT_VEGETABLES_SHIPPED_SEASON, count);
        if (item >= ITEM_PEACH && item <= ITEM_GRAPE)
            stat_add_clamped(STAT_FRUIT_SHIPPED_SEASON, count);
        if (item == ITEM_CHEESE)
            stat_add_clamped(STAT_CHEESE_SHIPPED_SEASON, count);
        if (item == ITEM_YARN)
            stat_add_clamped(STAT_YARN_SHIPPED_SEASON, count);
        if (item == ITEM_MAYONNAISE)
            stat_add_clamped(STAT_MAYONNAISE_SHIPPED_SEASON, count);
        if (item == ITEM_YOGURT)
            stat_add_clamped(STAT_YOGURT_SHIPPED_SEASON, count);
        if (item == ITEM_BUTTER)
            stat_add_clamped(STAT_BUTTER_SHIPPED_SEASON, count);
    }
    RecordsObject::instance()->shipping_stat_add(item, count);
}

s32 GameState::shipping_count_get(int item)
{
    return shipping_records[item - ITEM_TURNIP].count;
}

int GameState::shipping_total()
{
    s32 total = 0;
    int i;

    for (i = 0; i < SHIPPING_RECORD_COUNT; i++) {
        total += shipping_records[i].count;
        total = std::min<s32>(total, shipping_total_max);
    }
    return total;
}

int GameState::shipping_total_rice()
{
    s32 total = 0;
    int rice = shipping_count_get(ITEM_RICE);
    int raw_rice = shipping_count_get(ITEM_RAW_RICE);

    total = rice + raw_rice;
    total = std::min<s32>(total, shipping_total_max);
    return total;
}

int GameState::shipping_total_ores()
{
    s32 total = 0;
    int id;

    for (id = ITEM_JUNK_ORE; id < ITEM_THE_SPRING_SUN; id++) {
        total += shipping_count_get(id);
        total = std::min<s32>(total, shipping_total_max);
    }
    return total;
}

/* The vegetables of one season (winter has none). */
int GameState::shipping_total_crops(Season season)
{
    bool (*is_crop)(int);
    s32 total = 0;
    int i;
    int id;

    switch (season) {
    case SEASON_SPRING:
        is_crop = crop_type_is_spring;
        break;
    case SEASON_SUMMER:
        is_crop = crop_type_is_summer;
        break;
    case SEASON_FALL:
        is_crop = crop_type_is_fall;
        break;
    case SEASON_WINTER:
        return 0;
    default:
        return 0;
    }
    for (i = 0, id = ITEM_TURNIP; id <= ITEM_BELL_PEPPER; i++, id++) {
        if (is_crop(i) != 0) {
            total += shipping_count_get(id);
            total = std::min<s32>(total, shipping_total_max);
        }
    }
    return total;
}

/* The fruits of one season: they grow in summer and fall. */
int GameState::shipping_total_fruit(Season season)
{
    s32 total = 0;

    switch (season) {
    case SEASON_SPRING:
        break;
    case SEASON_SUMMER:
        total = shipping_count_get(ITEM_ORANGE) +
                (shipping_count_get(ITEM_PEACH) + shipping_count_get(ITEM_BANANA));
        total = std::min<s32>(total, shipping_total_max);
        break;
    case SEASON_FALL:
        total = shipping_count_get(ITEM_APPLE) + shipping_count_get(ITEM_GRAPE);
        total = std::min<s32>(total, shipping_total_max);
        break;
    case SEASON_WINTER:
        break;
    }
    return total;
}

/* The item's best quality, size and freshness. The records object's quality stat of the item rises
 * to their sum when that beats it. */
void GameState::shipping_best_set(int item, u8 *grades)
{
    shipping_records[item - ITEM_TURNIP].best[ITEM_GRADE_QUALITY] = grades[ITEM_GRADE_QUALITY];
    shipping_records[item - ITEM_TURNIP].best[ITEM_GRADE_SIZE] = grades[ITEM_GRADE_SIZE];
    shipping_records[item - ITEM_TURNIP].best[ITEM_GRADE_FRESHNESS] = grades[ITEM_GRADE_FRESHNESS];
    RecordsObject::instance()->shipping_quality_stat_raise(
        item, grades[ITEM_GRADE_QUALITY] + grades[ITEM_GRADE_SIZE] + grades[ITEM_GRADE_FRESHNESS]);
}

u8 *GameState::shipping_best_get(int item)
{
    return shipping_records[item - ITEM_TURNIP].best;
}

void GameState::ledger_clear()
{
    int i;

    ledger_unused.income = 0;
    ledger_unused.expense = 0;
    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        ledger_days[i].income = 0;
        ledger_days[i].expense = 0;
    }
    for (i = 0; i < SEASON_COUNT; i++) {
        ledger_seasons[i].income = 0;
        ledger_seasons[i].expense = 0;
    }
}

/* The hour the ledger's day starts, 06:00 (ledger_day_add; the season's totals have a constant of
 * their own, ledger_season_cutoff). */
static const Clock ledger_day_cutoff = {6, 0};

/* Before 06:00 the money counts for the day before (day 0's for the last day,
 * 29); both clamp at 1e9, and an expense raises the records object's expense stat. */
void GameState::ledger_day_add(int income, int expense)
{
    GameDate date;
    int day;
    Clock *now;
    int cutoff;
    bool before_cutoff;

    game_date_get(&date);
    day = date.day;
    now = game_clock_get();
    cutoff = game_clock_hhmm_to_seconds(ledger_day_cutoff.v);
    before_cutoff = cutoff > game_clock_hhmm_to_seconds(&now->hour);
    if (before_cutoff == true)
        day--;
    if (day == -1)
        day = SEASON_DAY_COUNT - 1;
    ledger_days[day].income += income;
    ledger_days[day].expense += expense;
    if (ledger_days[day].income > GAME_COUNTER_MAX)
        ledger_days[day].income = GAME_COUNTER_MAX;
    if (ledger_days[day].expense > GAME_COUNTER_MAX)
        ledger_days[day].expense = GAME_COUNTER_MAX;
    if (expense != 0)
        RecordsObject::instance()->star_shopper_add(expense);
}

/* A third 06:00 of the ledger's; no code reads it. */
static const Clock ledger_unused_cutoff_clock = {6, 0};

LedgerEntry *GameState::ledger_day(int day)
{
    return &ledger_days[day];
}

LedgerEntry *GameState::ledger_season(int season)
{
    return &ledger_seasons[season];
}

void GameState::ledger_days_clear()
{
    int i;

    for (i = 0; i < SEASON_DAY_COUNT; i++) {
        ledger_days[i].income = 0;
        ledger_days[i].expense = 0;
    }
}

void GameState::ledger_season_clear()
{
    ledger_seasons[game_date_season_get()].income = 0;
    ledger_seasons[game_date_season_get()].expense = 0;
}

static const Clock ledger_season_cutoff = {6, 0};

/* The same 06:00 rule as ledger_day_add, and before 06:00 on the season's first day
 * the season before; the season's totals are mirrored into season_history[0]. */
void GameState::ledger_season_add()
{
    GameDate date;
    int day;
    int season;
    Clock *now;
    int cutoff;
    bool before_cutoff;

    game_date_get(&date);
    day = date.day;
    now = game_clock_get();
    cutoff = game_clock_hhmm_to_seconds(ledger_season_cutoff.v);
    before_cutoff = cutoff > game_clock_hhmm_to_seconds(&now->hour);
    season = game_date_season_get();
    /* BUG: the day that ends is left out when the player falls asleep at 06:00 after a night up
     * (Player::up_all_night_check): the clock is then no longer before 06:00, so the day that
     * begins is added, which is still empty. After a season's last day the wrong season is taken,
     * too: the new one's total of a year ago, with the ended season's first day added. */
    if (before_cutoff == true)
        day--;
    if (before_cutoff) {
        if (day == -1) {
            day = SEASON_DAY_COUNT - 1;
            if (season == 0)
                season = SEASON_WINTER;
            else
                season = game_date_season_get() - 1;
        }
    }
    ledger_seasons[season].income += ledger_days[day].income;
    ledger_seasons[season].expense += ledger_days[day].expense;
    if (ledger_seasons[season].income > GAME_COUNTER_MAX)
        ledger_seasons[season].income = GAME_COUNTER_MAX;
    if (ledger_seasons[season].expense > GAME_COUNTER_MAX)
        ledger_seasons[season].expense = GAME_COUNTER_MAX;
    season_history[0] = ledger_seasons[season];
}

/* A new season's history slot (the date read is unused). */
void GameState::ledger_history_shift()
{
    GameDate date;

    game_date_get(&date);
    season_history[3].income = season_history[2].income;
    season_history[3].expense = season_history[2].expense;
    season_history[2].income = season_history[1].income;
    season_history[2].expense = season_history[1].expense;
    season_history[1].income = season_history[0].income;
    season_history[1].expense = season_history[0].expense;
    season_history[0].income = 0;
    season_history[0].expense = 0;
}

void GameState::init_finish()
{
    save_slot = -1;
    continued = 0;
    init_state = 1;
    ready_marker = GAME_STATE_READY_MARKER;
}

bool GameState::is_ready()
{
    return init_state == 1 && ready_marker == GAME_STATE_READY_MARKER;
}

void GameState::save_slot_clear()
{
    save_slot = -1;
}

void GameState::save_slot_set(int slot)
{
    save_slot = slot;
}

s8 GameState::save_slot_get()
{
    return save_slot;
}

bool GameState::is_new_game()
{
    return (u8)continued == 0;
}

void GameState::continued_raise()
{
    continued = 1;
}

void GameState::continued_set(bool value)
{
    continued = value;
}

/* The saved block's size. */
int GameState::save_size()
{
    return save_end - &init_state;
}

u8 *GameState::save_data()
{
    return &init_state;
}

u8 *GameState::save_data_for_load()
{
    return &init_state;
}

/* development_score's points: a road, a bridge or Gannon on the island; a house or a building
 * stage. */
#define DEVELOPMENT_POINTS_MAJOR 3
#define DEVELOPMENT_POINTS_MINOR 1

/* The island's development score, the assets book's "<island> Development N%" (SubShisanMain), also
 * kept in the diary's save slot record: half the inhabitants who have come (rounded up), 3 for each
 * finished road and bridge and for Gannon having come, 1 for each house built and building
 * remodeled, plus the Inn's, the Hotel's and the mansion's stages. */
u8 GameState::development_score()
{
    int score = inhabitants_come_count();

    score = (score + 1) >> 1;
    if (stat_get(STAT_ROAD_FROM_RANCH_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_WEST_TOWN_MAIN_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_TO_BEACH_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_AT_REGIS_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_PIERRE_INN_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_AT_INN_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_CAFE_DINER_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_ROAD_TO_MEADOW_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    int gannon = inhabitant_records[NPC_GANNON].status.state;
    if (gannon == INHABITANT_PRESENT || gannon == INHABITANT_AWAY)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_BRIDGE_B_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_BRIDGE_A_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_BRIDGE_C_STAGE) == BUILD_DONE)
        score += DEVELOPMENT_POINTS_MAJOR;
    if (stat_get(STAT_PIERRE_HOUSE_BUILT) != 0)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_LANNA_HOUSE_BUILT) != 0)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_CHURCH_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_CHEN_STORE_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_TARO_HOUSE_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_GANNON_SHOP_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_MIRABELLE_SHOP_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_DINER_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    if (stat_get(STAT_CAFE_STAGE) == DEVELOPMENT_REMODELED)
        score += DEVELOPMENT_POINTS_MINOR;
    score += stat_get(STAT_INN_STAGE);
    score += stat_get(STAT_HOTEL_STAGE);
    score += stat_get(STAT_MANSION_STAGE);
    return score;
}

/* The rancher points each title starts at. */
u32 rancher_title_points[RANCHER_TITLE_COUNT] = {
    0,       500,     1000,     2000,     3000,     4000,     5000,     6000,      7000,
    10000,   11000,   12000,    13000,    14000,    15000,    20000,    22000,     24000,
    26000,   28000,   30000,    40000,    42000,    44000,    46000,    48000,     50000,
    60000,   100000,  110000,   120000,   130000,   140000,   150000,   170000,    200000,
    300000,  500000,  700000,   900000,   1200000,  1500000,  1900000,  2300000,   2800000,
    3300000, 4000000, 10000000, 20000000, 30000000, 40000000, 50000000, 100000000,
};
/* The text between a prefix word and the title. */
static const char *rancher_title_separators[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ " ",
    /* LANGUAGE_FRENCH */ " de ",
    /* LANGUAGE_GERMAN */ " - ",
    /* LANGUAGE_ITALIAN */ " - ",
    /* LANGUAGE_SPANISH */ " de ",
};

/* The ranges of inhabitant records a prefix's group is picked from. */
const RancherTitleGroup rancher_title_groups[RANCHER_TITLE_GROUP_COUNT] = {
    {NPC_MEGAN, NPC_REBECCA}, /* the farmers */
    {NPC_KIPP, NPC_GRAHAM},   /* the ranchers */
    {NPC_KALEB, NPC_HARVEY},  /* the fishers */
    {NPC_BRENT, NPC_JAMES},   /* the miners */
    {NPC_MADELYNN, NPC_BEA},  /* the old women */
};
/* The points per level, from title RANCHER_TITLE_LEVELED_FIRST on. */
const u32 rancher_title_level_steps[RANCHER_TITLE_COUNT - RANCHER_TITLE_LEVELED_FIRST] = {
    1000, 1000,  2000,  2000,  3000,  3000,  4000,  4000,
    5000, 10000, 50000, 50000, 50000, 50000, 50000, 100000,
};

/* The title `points` rancher points earn, as text in `out` (at most 25 characters). The title is
 * the highest of rancher_title_points that `points` reaches (MSG_BANK_LABELS,
 * MSG_LABEL_RANCHER_TITLES + the title); titles 28..45 take a prefix word first (then a separator):
 * `prefix` >= 0 names it (group * 7 + word), else the group is the one of rancher_title_groups with
 * the most inhabitants on the island (ties broken by last season's expense) and the word last
 * season's income % 7. Titles from 37 on add a level 1..99 (one per rancher_title_level_steps
 * points past the threshold). Returns the prefix, 0 without one. */
int GameState::rancher_title_format(int points, char *out, int prefix)
{
    int counts[RANCHER_TITLE_GROUP_COUNT];
    int best[RANCHER_TITLE_GROUP_COUNT];
    char name[16];
    char prefix_text[8];
    int level;
    char *start;
    int title;
    int title_prefix = 0;

    level = 0;
    start = out;
    for (title = 0; title < RANCHER_TITLE_COUNT - 1; title++) {
        if (points < rancher_title_points[title + 1])
            break;
    }
    if (title >= RANCHER_TITLE_PREFIXED_FIRST && title < RANCHER_TITLE_PREFIXED_END) {
        int group;
        int word;
        int number; /* how many groups tie for the most; then the separator's length */

        if (prefix < 0) {
            int i;

            for (i = 0; i < RANCHER_TITLE_GROUP_COUNT; i++) {
                int last = rancher_title_groups[i].last + 1;
                int record = rancher_title_groups[i].first;

                counts[i] = 0;
                for (; record < last; record++) {
                    if (inhabitant_state_get(record) == INHABITANT_PRESENT)
                        counts[i]++;
                }
            }
            number = 1;
            best[0] = 0;
            for (i = 1; i < RANCHER_TITLE_GROUP_COUNT; i++) {
                if (counts[best[0]] < counts[i]) {
                    number = 1;
                    best[0] = i;
                } else if (counts[best[0]] == counts[i]) {
                    best[number++] = i;
                }
            }
            if (number > 1)
                best[0] = best[season_history[1].expense % number];
            word = season_history[1].income % RANCHER_TITLE_WORD_COUNT;
            group = best[0];
        } else {
            group = prefix / RANCHER_TITLE_WORD_COUNT;
            word = prefix % RANCHER_TITLE_WORD_COUNT;
        }
        MessageManager::instance()->copy_text(
            MSG_BANK_LABELS, MSG_LABEL_TITLE_WORDS + group * RANCHER_TITLE_WORD_COUNT + word,
            prefix_text, 8);
        int len = (u8)strlen(prefix_text);
        MI_CpuCopy8(prefix_text, out, len);
        const char *separator = rancher_title_separators[LANGUAGE_ENGLISH];
        number = (u8)strlen(separator);
        MI_CpuCopy8(separator, out + len, number);
        title_prefix = word + group * RANCHER_TITLE_WORD_COUNT;
        out += (u8)(len + number);
    }
    if (title >= RANCHER_TITLE_LEVELED_FIRST) {
        level = (points - rancher_title_points[title]) /
                    rancher_title_level_steps[title - RANCHER_TITLE_LEVELED_FIRST] +
                1;
        if (level > RANCHER_TITLE_LEVEL_MAX)
            level = RANCHER_TITLE_LEVEL_MAX;
    }
    MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_RANCHER_TITLES + title, name,
                                          16);
    int name_len = strlen(name);
    MI_CpuCopy8(name, out, name_len);
    out += name_len;
    if (level > 0) {
        out[0] = level / 10 + '0';
        out[1] = level % 10 + '0';
        out += RANCHER_TITLE_LEVEL_DIGITS;
    }
    *out = 0;
    if ((u32)(out - start) > RANCHER_TITLE_TEXT_MAX - 1)
        start[RANCHER_TITLE_TEXT_MAX] = 0;
    return title_prefix;
}

/* Two halfwords, 100 and 100; no code reads them, purpose unknown. */
static const u16 s_unk_020c6cf0[] = {100, 100};
