/* The game state (game_state.cpp), a Singleton<GameState>: GameState::instance().
 *
 * Fields whose use is not known yet are unk_<offset> padding, so the named offsets stay exact. */
#ifndef IOH_GAME_STATE_H
#define IOH_GAME_STATE_H

#include "common/animal_types.hpp"
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/singleton.h"
#include "common/types.h"

#include "game/animals/animal_record.hpp"
#include "game/animals/egg_record.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/development/StructureData.hpp"
#include "game/field/festival_decoration.hpp"
#include "game/field/ground.hpp"
#include "game/items/item_stack.hpp"

/* One day of the ledger: the day's income and expenses, each clamped at 1e9
 * (GameState::ledger_day_add). */
struct LedgerEntry {
    u32 income;
    u32 expense;
};

/* One of the 58 fish-book records (GameState::fish_*). */
struct FishBookRecord {
    s32 catches; /* how many were caught (fish_catches_add) */
    /* the largest caught: SubFishing draws it, highlighted when it is the fish's maximum size;
     * SCRIPT_CMD_FISH_IS_NEW_RECORD compares it, SCRIPT_CMD_FISH_SET_BEST_SIZE stores it */
    u8 best_size;
    s8 rank; /* the fish-book ranks reached, 0..6 (fish_book_milestone_check) */
};
IOH_CHECK_SIZE(FishBookRecord, 0x08);

/* GameState::language until MessageManager::text_load stores the console's (no title code requests
 * the language page, so the player never picks one). */
enum { USE_SYSTEM_LANGUAGE = 6 };

/* An inhabitant record's presence on the island (InhabitantStatus::state;
 * GameState::inhabitant_state_get / _set). Every record starts at INHABITANT_NOT_COME but those of
 * the five who are there from the start: Elliot, Natalie, Felicia, Taro and Noe
 * (inhabitant_records_reset); InhabitantManager::presence_arrive sets INHABITANT_PRESENT,
 * presence_leave INHABITANT_AWAY with 30 nights to count down, presence_return INHABITANT_PRESENT
 * again; appear.xbb's rule groups 0, 1 and 2 are read in these states
 * (InhabitantManager::appear_process). */
enum InhabitantState {
    INHABITANT_NOT_COME = 0, /* not (yet) on the island */
    INHABITANT_PRESENT = 1,  /* lives on the island */
    INHABITANT_AWAY = 2, /* has left the island for a while (InhabitantStatus::away_days_left) */
};

/* The caps of an inhabitant record's counters (GameState::inhabitant_*). */
#define INHABITANT_CONTACT_DAYS_MAX 30 /* InhabitantStatus::days_since_contact */
#define INHABITANT_NEGLECT_MAX 10      /* InhabitantStatus::neglect */
#define INHABITANT_AWAY_DAYS_MAX 30    /* InhabitantStatus::away_days_left */
#define INHABITANT_ISLAND_DAYS_MAX 16  /* InhabitantRecord::days_on_island */

/* The inhabitant ids past NPC_ID_COUNT that stand for a record picked by the player's or the
 * child's sex: ShisanInhabitantLabel::inhabitant_resolve maps both (rom/shisan/inhabitant.bin lists
 * them), GameState::inhabitant_friendship_get only NPC_CHILD. */
enum {
    NPC_OTHER_PROTAGONIST = 0x9D, /* NPC_CHELSEA for a boy player, NPC_MARK for a girl */
    NPC_CHILD = 0x9E,             /* NPC_CHILD_A or NPC_CHILD_B by STAT_CHILD_IS_GIRL */
};

/* Who an inhabitant is engaged or married to (GameState::engagement_state, marriage_state). */
enum CoupleState {
    COUPLE_NONE,
    COUPLE_WITH_PLAYER,
    COUPLE_WITH_RIVAL, /* the rival couple's partner */
};

/* GameState::expecting_child's families: the player's, then the rival couples. */
enum ExpectingFamily {
    FAMILY_PLAYER = 0,
    FAMILY_ELLIOT_JULIA = 8,
    FAMILY_PIERRE_NATALIE = 9,
    FAMILY_DENNY_LANNA = 10,
    FAMILY_VAUGHN_SABRINA = 11,
};

/* STAT_CHILD_STAGE by STAT_CHILD_NIGHTS (GameState::child_growth_tick). */
enum ChildStage {
    CHILD_STAGE_BABY,
    CHILD_STAGE_TODDLER,
    CHILD_STAGE_CHILD,
};
#define CHILD_TODDLER_NIGHTS 240
#define CHILD_CHILD_NIGHTS 480

/* An inhabitant record's status word (every bitfield is read sign-extended). Its own struct: the
 * setters that read the word back address it once, as &record.status. InhabitantManager::
 * relationship_daily_update runs the night over them. */
struct InhabitantStatus {       /* 0x4 B */
    s32 days_since_contact : 7; /* 0 after a talk or a gift, else +1 a night, at most 30 */
    s32 talked_today : 2;       /* set when a talk ends; cleared each night */
    /* talked to since the inhabitant was set up on this map: set when a talk ends, cleared by
     * Inhabitant::setup and each night; a festival talk's +300 needs it clear */
    s32 talked_here : 2;
    /* a resident's, 0..10: +1 a night without contact, -1 with; 5 or more refuses gifts */
    s32 neglect : 6;
    s32 gift_today : 2;     /* set when a talk ends with a gift; cleared each night */
    s32 away_days_left : 7; /* 30 when the inhabitant goes away, -1 a night while INHABITANT_AWAY */
    s32 state : 4;          /* InhabitantState */
    s32 met : 2;            /* the player has met the inhabitant */
};

/* A marriage candidate's heart color on the portrait steps every 10000 friendship points
 * (InhabitantRecord::friendship): black below HEART_PURPLE_FRIENDSHIP, then purple, blue, green,
 * yellow, orange, red from HEART_RED_FRIENDSHIP (the proposal needs a red heart). */
#define HEART_PURPLE_FRIENDSHIP 10000
#define HEART_BLUE_FRIENDSHIP 20000
#define HEART_GREEN_FRIENDSHIP 30000
#define HEART_YELLOW_FRIENDSHIP 40000
#define HEART_ORANGE_FRIENDSHIP 50000
#define HEART_RED_FRIENDSHIP 60000

/* The heart colors in that order (MsgCharacter::hearts_show: the heart cell's palette is the color
 * + 1). */
enum HeartColor {
    HEART_BLACK,
    HEART_PURPLE,
    HEART_BLUE,
    HEART_GREEN,
    HEART_YELLOW,
    HEART_ORANGE,
    HEART_RED,
};

/* An inhabitant's record, one for each id below NPC_RECORD_COUNT; the GameState::inhabitant_*
 * members read and write it. */
struct InhabitantRecord {
    /* the assets book no longer shows the New icon beside the inhabitant (inhabitant_new_icon_clear
     * sets it, inhabitant_new_icon_off reads it) */
    bool new_icon_off;
    u16 friendship; /* in points: GameState::inhabitant_friendship_get / _set / _add */
    InhabitantStatus status;
    s32 days_on_island : 6; /* +1 a night on the island, at most 16 */
    /* the schedule (day plan) chosen this morning, -1 none: GameState::inhabitant_schedule_get /
     * _set */
    s32 schedule : 26;
};
IOH_CHECK_OFFSET(InhabitantRecord, friendship, 0x02);

/* A dish's three values (its ItemStack's quality, size and freshness), as a recipe's best:
 * CookIngredient::recipe_best_set copies the dish's three in when their sum beats the recorded
 * one's (GameState::recipe_best_get / _set). The array member makes a C++ copy one block copy. */
union DishGrades {
    struct {
        u8 quality;
        u8 size;
        u8 freshness;
    };
    u8 v[3];
};

#define RECIPE_INGREDIENTS 5 /* a dish's recorded ingredients */

struct RecipeJournalEntry {              /* 0x10 B */
    s8 known;                            /* GameState::recipe_known_get / _set */
    s8 recorded;                         /* GameState::recipe_recorded_get / _set */
    s16 ingredients[RECIPE_INGREDIENTS]; /* -1 = empty */
    DishGrades best;                     /* the recipe's best dish so far */
};
IOH_CHECK_SIZE(RecipeJournalEntry, 0x10);

/* One shippable item's shipping record: how many were shipped (GameState::shipping_count_get) and
 * the best grades (shipping_best_set). */
struct ShippingRecordEntry {
    u8 unk_00; /* no code touches it (the save keeps it) */
    s8 rank;   /* GameState::shipping_rank_get / _set */
    s32 count;
    u8 best[ITEM_GRADE_COUNT];
};

/* A deferred event (GameState::pending_events): queued by pending_event_add (shipping ranks,
 * achievements, the fish book, SCRIPT_CMD_PENDING_EVENT_ADD), taken in order by FieldScene's update
 * (pending_event_pop) and run as its event. */
struct PendingEvent { /* 0xC B */
    s16 id;           /* -1 = free */
    /* start_event's arguments a and b, the event's first two (a milestone's rank, the fish book's
     * count and fish). */
    s32 event_arg_a;
    s32 event_arg_b;
};
IOH_CHECK_OFFSET(PendingEvent, event_arg_a, 0x04);

/* The groups GameState keeps (AnimalEventGroup): the fourth is never used. */
#define ANIMAL_EVENT_GROUP_COUNT 4
/* The slots of one group. */
#define ANIMAL_EVENT_GROUP_SLOTS 4

/* The groups of animals something happened to in the night: the night's rolls fill them, the
 * morning's events read them (SCRIPT_CMD_ANIMAL_GROUP_*). */
enum AnimalEventGroup {
    ANIMAL_GROUP_ILLNESS_DEATH, /* AnimalRecord::illness_death_roll */
    ANIMAL_GROUP_OLD_AGE,       /* AnimalRecord::old_age_roll */
    ANIMAL_GROUP_BIRTH          /* AnimalRecord::birth_due_check */
};

struct AnimalEventGroupSlots {
    AnimalEventGroupSlots();    /* clear() */
    ~AnimalEventGroupSlots();   /* empty */
    bool slot_alloc(int index); /* into the first free slot; 0 when all four are used */
    void clear();
    bool any_used();
    AnimalRecord *slot_animal(unsigned int slot);
    void slot_set(unsigned int slot, int index);
    void slot_clear(unsigned int slot);
    bool slot_used(unsigned int slot);

    s32 slots[ANIMAL_EVENT_GROUP_SLOTS];
};

/* The wild dog's saved state: while one is about, AnimalManager stores its position and countdown
 * every frame (AnimalManager::wild_dog_state_save), and spawn_wild_dog builds a WildDogActor from
 * them when the map is entered again. */
struct WildDogRecord {
    WildDogRecord(); /* all zero */

    s32 x;
    s32 z;
    u8 patience; /* WildDogActor::patience */
    /* AnimalManager::wild_dog_night_update sets it at 20:00 (25%, in weather no worse than cloudy),
     * SCRIPT_CMD_ANIMAL_DAY_CHANGE clears it; AnimalManager::spawn_wild_dog builds the dog only
     * while it is set */
    bool prowling;
};

/* The forage pickups placed on the field maps 0..6, one table per map:
 * ForageManager::build_objects(map) places a Structure on every record of the map's table
 * (map_forage_record(i, map)); GameState::forage_table_at addresses them by map and
 * map_forage_record_count gives their sizes. The members are named after the maps' English names;
 * StructureData.cpp's area names are the developers' words for them: 0 peak (the Mountaintop), 1
 * mountain, 2 forest, 3 ruin1 (West Town), 4 ruin2 (East Town), 5 seaside (the Beach), 6 wild (the
 * Jungle). In memory the tables lie in the order of the members, not of the maps' numbers. */
struct MapForageTables {
    MapForageRecord west_town[FORAGE_WEST_TOWN_RECORDS];
    MapForageRecord east_town[FORAGE_EAST_TOWN_RECORDS];
    MapForageRecord beach[FORAGE_BEACH_RECORDS];
    MapForageRecord forest[FORAGE_FOREST_RECORDS];
    MapForageRecord mountain[FORAGE_MOUNTAIN_RECORDS];
    MapForageRecord mountaintop[FORAGE_MOUNTAINTOP_RECORDS];
    MapForageRecord jungle[FORAGE_JUNGLE_RECORDS];
};
IOH_CHECK_SIZE(MapForageTables, 0x2A08);

/* GameState::motion_set, the player's animation set: it picks the row of the
 * player_*_anim_by_motion_set tables (Player's idle / walk / run / jump animations).
 * Player::action_ring_command_execute sets it from the action ring's command: an item raised, taken
 * out or put back, or a fish reeled in, is MOTION_SET_HOLDING, mounting (ACTION_HORSE_MOUNT)
 * MOTION_SET_HORSE, the rod's cast (ACTION_FISHING_ROD_USE) MOTION_SET_FISHING. Standing, walking,
 * running, jumping and the fishing strike leave it, eating makes it MOTION_SET_HOLDING while a
 * toolbar slot is selected, and the rest, a tool taken in hand too, is MOTION_SET_ON_FOOT. Some
 * script commands set it as well (SCRIPT_CMD_HELD_SHOW_ITEM). */
enum MotionSet {
    MOTION_SET_ON_FOOT = 0,
    MOTION_SET_HOLDING = 1,
    MOTION_SET_HORSE = 2,
    MOTION_SET_FISHING = 3,
    MOTION_SET_COUNT
};

/* GameState::play_flags' two bits. */
enum GameStatePlayFlag {
    /* the bottom screen's menu tab and toolbar sit for a right-handed player (the default; the
     * menu's row 3 flips it). Clear, PlayerEquipmentIcon::circles_place moves the toolbar 180
     * pixels right. */
    PLAY_RIGHT_HANDED = 0x01,
    /* today's shipping income is paid (Player::shipping_income_payout sets it, the day change
     * clears it) */
    PLAY_INCOME_PAID = 0x02,
};

/* GameState::toolbar_flags' two bits. */
enum GameStateToolbarFlag {
    /* the Pedometer is carried, in the rucksack or the equipment slots
     * (Player::pedometer_carried_update) */
    TOOLBAR_PEDOMETER_CARRIED = 0x01,
    /* the target-cell preview is shown (SELECT toggles it: docs/systems/field.md) */
    TOOLBAR_TARGET_PREVIEW = 0x02,
};

/* The lengths of GameState's record tables. */
#define ANIMAL_RECORD_COUNT 26  /* animals: the farm animals, pets and horse */
#define EGG_RECORD_COUNT 12     /* eggs */
#define MORNING_EVENT_COUNT 50  /* morning_events */
#define WEATHER_FORECAST_DAYS 7 /* weather: today and the six days after */
#define HELD_ITEM_STACKS 2      /* held_items */
#define SEASON_HISTORY_COUNT 4  /* season_history */
#define STAT_BITS_PER_WORD 32   /* stat_bits */
/* The milestone ranks of a fish's catches (fish_rank_get) and of an item's shipments
 * (shipping_rank_get): 0 .. the count, the count once every threshold is passed. */
#define FISH_BOOK_RANKS 6
#define SHIPPING_RANKS 6
/* The Fullness drain (Player::fullness_drain_update): the first drains are due every
 * FULLNESS_DRAIN_HOURS (the gauge's clock starts that far ahead). */
#define FULLNESS_DRAIN_HOURS 2
#define PENDING_EVENT_COUNT 15   /* pending_events */
#define FISH_BOOK_COUNT 58       /* fish_book: the catches, fish and the rest */
#define RECIPE_JOURNAL_COUNT 195 /* recipe_journal */
/* minerals_dug: the ores ITEM_JUNK_ORE.., then the lithograph */
#define MINERALS_DUG_COUNT 22
#define MINERALS_DUG_LITHOGRAPH_SLOT                                                               \
    (ITEM_THE_SPRING_SUN - ITEM_JUNK_ORE) /* the slot after the ores */

/* The stamina and fullness gauges: a new game's maximum (and level), and the most base + bonus may
 * reach. */
#define PLAYER_GAUGE_START 100
#define PLAYER_GAUGE_LIMIT 250

#define NEW_GAME_MONEY 500

/* GameState::ready_marker once init_finish has run (is_ready checks it with init_state). */
#define GAME_STATE_READY_MARKER 0x15
#define SHIPPING_RECORD_COUNT 315 /* shipping_records */

/* The recipe journal's last rows (GameState::recipe_index): after the 192 dishes
 * (ITEM_SALAD..ITEM_FAILED_DISH - 1), the three products of the makers. */
#define RECIPE_JOURNAL_MAYONNAISE 192
#define RECIPE_JOURNAL_YOGURT 193
#define RECIPE_JOURNAL_BUTTER 194

/* The game state: one global object, built by the static initializer of the global objects. */
struct GameState : Singleton<GameState> {
    GameState();
    virtual ~GameState();

    /* The new game, the forecast, the player's gauges, names and flags (game_state.cpp). */
    void init_once();  /* init_once_done makes it run once */
    void date_reset(); /* year 0, Spring 2 (stored day 1) */
    void clock_reset();
    void weather_forecast_init();
    int weather_day_get(int day); /* -1 = yesterday */
    void weather_day_set(int day, int value);
    void apply_defaults();
    void stamina_max_base_set(int value); /* stamina_base, at most 250 */
    void stamina_set(s16 value);
    void fullness_max_base_set(int value); /* fullness_base, at most 250 */
    void fullness_set(s16 value);
    void stamina_max_bonus_set(int value);  /* stamina_bonus */
    void fullness_max_bonus_set(int value); /* fullness_bonus */
    void player_name_set(const char *name);
    void pedometer_steps_set(int steps);
    void nickname_set(const char *name);
    void rancher_title_refresh();
    void pedometer_carried_set(bool carried);
    void target_preview_visible_set(bool visible);
    void right_handed_set(bool right_handed);
    void income_paid_set(bool paid);
    FestivalDecoration festival_decoration_get(int event); /* Map3d's record variant */
    void child_name_reset();                               /* "child1" */
    void child_name_set(const char *name);
    int child_nights_get();
    void child_growth_tick();
    int child_growth_stage_get();

    /* The inhabitants and the animals (game_state.cpp). */
    void inhabitant_records_reset();
    void inhabitant_friendship_add(int npc, int amount); /* scaled, 0..0xFFFF or 0..0xFF */
    void inhabitant_friendship_set(NpcId npc, int value);
    u32 inhabitant_friendship_get(int npc); /* NPC_CHILD: the child's own record */
    void inhabitant_state_set(int npc, int state);
    int inhabitant_state_get(int npc);
    u8 inhabitants_come_count(); /* state 1 or 2 */
    void inhabitant_days_since_contact_set(int npc, int value);
    void inhabitant_days_since_contact_inc(int npc); /* at most 30 */
    int inhabitant_days_since_contact_get(int npc);
    void inhabitant_talked_today_set(int npc, bool value);
    bool inhabitant_talked_today(int npc);
    void inhabitant_talked_here_set(int npc, bool value);
    bool inhabitant_talked_here(NpcId npc);
    void inhabitant_neglect_set(int npc, int value);
    int inhabitant_neglect_get(int npc);
    void inhabitant_away_days_left_set(int npc, int value);
    int inhabitant_away_days_left_get(int npc);
    void inhabitant_days_on_island_set(int npc, int value);
    void inhabitant_days_on_island_inc(int npc); /* at most 16 */
    int inhabitant_days_on_island_get(int npc);
    bool inhabitant_new_icon_off(int npc);
    void inhabitant_new_icon_clear(int npc);
    void inhabitant_gift_today_set(int npc, bool value);
    bool inhabitant_gift_today(int npc);
    void inhabitant_met_set(int npc, int value);
    bool inhabitant_met(int npc);
    void inhabitant_schedule_set(int npc, int schedule);
    int inhabitant_schedule_get(int npc);
    CoupleState engagement_state(int inhabitant);
    CoupleState marriage_state(int inhabitant);
    bool expecting_child(ExpectingFamily family);
    bool residents_and_family_come(); /* the other protagonist, the child, the residents */
    bool residents_all_come();
    bool visitors_all_come();
    void init_animals(); /* empty (init_once's step) */
    /* The record's index, or -1 */
    int animal_add(int name, int type, int friendship);
    void animals_night_update();
    bool has_animal(AnimalType type);
    u32 animal_count(AnimalType type);
    int animal_category_count(AnimalType category);
    int animal_serial_by_type(AnimalType type); /* the serial, or -1 */

    /* The wild dog's record (wild_dog) (game_state.cpp). */
    void init_wild_dog(); /* empty (init_once's step) */
    void wild_dog_pos_set(int x, int z);
    void wild_dog_patience_set(int value);
    void wild_dog_prowling_set(bool value);
    void wild_dog_pos_get(int *x, int *z);
    u8 wild_dog_patience_get();
    bool wild_dog_is_prowling();
    void init_eggs();                  /* empty (init_once's step) */
    int egg_add(AnimalRecord *animal); /* the first free egg slot's index, or -1 */

    /* The ranch and island names (game_state.cpp). */
    void ranch_name_reset(); /* "Farm2" */
    void ranch_name_set(const char *name);
    void island_name_reset(); /* the first of the five defaults */
    void island_name_set(const char *name);

    /* The game stats (GameStatId, 0..0x313 in four banks, game_stat_bank_get) and the two queues
     * (game_state.cpp). */
    void stats_defaults_apply();
    void stat_set(int id, int value);
    u32 stat_get(int id);
    void stat_add_clamped(int id, unsigned int amount); /* capped at the stat's maximum */
    void stat_sub_clamped(int id, unsigned int amount); /* floored at 0 */
    int stat_max_get(GameStatId id);
    void pending_queues_init();
    void morning_event_add(int id); /* unless queued already */
    int morning_event_pop();
    int morning_event_peek(); /* -1 when empty */
    bool morning_events_empty();
    void pending_event_add(int id, int param_a, int param_b); /* unless queued already */
    EventId pending_event_pop(int *out_a, int *out_b);
    bool pending_events_empty();

    /* The fish book (game_state.cpp). */
    void fish_book_clear();
    void fish_catches_add(int fish, int count); /* within the book's bounds */
    int fish_catches_get(int fish);
    void fish_best_size_set(int fish, u8 size);
    u8 fish_best_size_get(int fish);
    void fish_rank_set(int fish, s8 rank);
    int fish_rank_get(unsigned int fish);
    int fish_catches_total();  /* capped */
    int fish_species_caught(); /* the fish caught at least once */

    /* The recipe journal (a dish's record, by its ItemId: learned, written in the recipe book, its
     * recorded ingredients and its best dish) and the collected-item counters (game_state.cpp). */
    void recipe_journal_clear();                /* every ingredient -1 */
    void recipe_known_set(int dish, int known); /* SCRIPT_CMD_RECIPE_LEARN */
    bool recipe_known_get(int dish);
    void recipe_best_set(int dish, const u8 *grades);
    DishGrades *recipe_best_get(int dish);
    int recipes_known_count();
    int recipe_index(int dish); /* the cookstuff.bin record */
    bool recipe_recorded_get(int dish);
    void recipe_recorded_set(int dish, bool recorded);
    int recipe_ingredient_get(int dish, int index); /* -1 = none */
    void recipe_ingredient_set(int dish, int item, int index);
    void recipe_ingredients_clear(int dish);
    void minerals_dug_clear();
    void minerals_dug_add(int item, int count); /* within the counters' bounds */
    int minerals_dug_get(int item);
    int minerals_dug_total(); /* capped */
    int minerals_dug_kinds(); /* the counters above 0 */

    /* The shipping records (one per shippable item, ITEM_TURNIP on) (game_state.cpp). */
    void shipping_records_clear();
    int shipping_kinds();                      /* the items shipped at least once */
    void shipping_rank_set(int item, s8 rank); /* shipping_milestone_check's tier */
    s8 shipping_rank_get(int item);
    void shipping_add(int item, int count); /* with the shipping stats */
    s32 shipping_count_get(int item);
    int shipping_total(); /* capped */
    int shipping_total_rice();
    int shipping_total_ores();
    int shipping_total_crops(Season season);
    int shipping_total_fruit(Season season);
    void shipping_best_set(int item, u8 *grades);
    u8 *shipping_best_get(int item);

    /* The ledger and the state's end of initialization (game_state.cpp). */
    void ledger_clear();
    void ledger_day_add(int income, int expense); /* today's (before 06:00, yesterday's) */
    LedgerEntry *ledger_day(int day);
    LedgerEntry *ledger_season(int season);
    void ledger_days_clear();
    void ledger_season_clear(); /* this season's */
    void ledger_season_add();   /* today's into this season's */
    void ledger_history_shift();
    void init_finish();
    bool is_ready();

    /* The save: the slot it came from and the saved block (game_state.cpp). */
    void save_slot_clear();
    void save_slot_set(int slot);
    s8 save_slot_get(); /* -1 = none */
    bool is_new_game(); /* continued is clear */
    void continued_raise();
    void continued_set(bool value);
    int save_size();
    u8 *save_data();          /* SaveSlotRecord::build's */
    u8 *save_data_for_load(); /* SaveSlotRecordArea::apply's */
    u8 development_score();   /* the island development score (records page, diary) */

    /* The records of the ground's cells and the mushroom logs (game_state_record_banks.cpp). */
    void field_cells_reset();
    void ranch_cells_reset();
    void greenhouse_cells_reset();
    void rice_field_cells_reset();
    void mushroom_log_cells_reset();
    void mine_floor_cells_clear(GroundCell *records);
    void mine_floor_large_cells_clear(GroundCell *records);
    GroundCell *ranch_cells_get();
    GroundCell *greenhouse_cells_get();
    GroundCell *rice_field_cells_get();
    GroundCell *mushroom_log_cells_get();
    GroundCell *mine_floor_cells_get();
    GroundCell *mine_floor_large_cells_get();

    /* The item storage: the rucksack, the toolbar, the five storage pieces and the selected tool
     * slot (game_state_item_storage.cpp). item_containers.cpp's tables reach the (page, slot)
     * accessors by ItemContainer. */
    ItemStack *rucksack_stack(u8 page, u8 slot);
    ItemStack *tool_box_stack(u8 page, u8 slot);
    ItemStack *refrigerator_stack(u8 page, u8 slot);
    ItemStack *cabinet_stack(u8 page, u8 slot);
    ItemStack *beauty_box_stack(u8 page, u8 slot);
    ItemStack *quality_improver_stack(u8 page, u8 slot);
    ItemStack *toolbar_stack(u8 unused, u8 slot); /* the page is ignored */
    ItemStack *toolbar_slot(u8 slot);
    void rucksack_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void tool_box_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void refrigerator_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void cabinet_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void beauty_box_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void quality_improver_stack_store(const ItemStack *stack, u8 page, u8 slot);
    void toolbar_slot_store(const ItemStack *stack, int slot);
    void toolbar_stack_store(const ItemStack *stack, u8 unused, u8 slot); /* the page is ignored */
    u8 toolbar_slot_selected(); /* TOOLBAR_SLOT_NONE: none */
    /* The selected tool's toolbar stack (inline in Player::pending_use_update). */
    ItemStack *selected_tool()
    {
        return toolbar_slot(toolbar_slot_selected());
    }
    void toolbar_slot_selected_set(int slot);
    ItemStack *rucksack_base();
    ItemStack *tool_box_base();
    ItemStack *refrigerator_base();
    ItemStack *cabinet_base();
    ItemStack *beauty_box_base();
    ItemStack *quality_improver_base();
    ItemStack *toolbar_base();
    void rucksack_stack_reset(u8 page, u8 slot);
    void tool_box_stack_reset(u8 page, u8 slot);
    void refrigerator_stack_reset(u8 page, u8 slot);
    void cabinet_stack_reset(u8 page, u8 slot);
    void beauty_box_stack_reset(u8 page, u8 slot);
    void quality_improver_stack_reset(u8 page, u8 slot);
    void toolbar_slot_clear(int slot);            /* puts the tool away when selected */
    void toolbar_stack_reset(u8 unused, u8 slot); /* the page is ignored */
    StorageUpgrade tool_box_upgrade_level();
    StorageUpgrade refrigerator_upgrade_level();
    StorageUpgrade cabinet_upgrade_level();
    StorageUpgrade beauty_box_upgrade_level();
    void rucksack_clear();
    void tool_box_clear();
    void refrigerator_clear();
    void cabinet_clear();
    void beauty_box_clear();
    void quality_improver_clear();
    void toolbar_clear();
    /* map_forage_tables.cpp: the seven map-forage tables (forage_tables) */
    void forage_tables_reset();                /* the new game's (init_once) */
    MapForageRecord *forage_table_at(int map); /* field map 0..6, else none */
    void map_forage_place_new_game();
    void forage_tables_age_day();
    void forage_tables_new_day(); /* SCRIPT_CMD_NIGHT_NEW_DAY */
    void forage_tables_clear();

    /* The storage of a new game (game_state_item_storage.cpp). */
    void storage_clear();         /* every store and the toolbar emptied */
    void new_game_storage_init(); /* the same, then the store sizes reset */
    /* A points value as its title text (RankingDisp.cpp shows it after "Title:"). Returns the
     * prefix word it used (group * 7 + word; 0 when the title has none), which the Wi-Fi ranking
     * uploads. */
    int rancher_title_format(int points, char *out, int prefix);

    u8 init_state; /* 1 once init_finish has run */
    /* 1 once init_once has run (the constructor clears it); the FieldScene constructor keeps the
     * world when it is 1. */
    s8 init_once_done;
    /* USE_SYSTEM_LANGUAGE until MessageManager::text_load stores the console's; nothing reads it
     * back (the message bank is always the English one). LanguageWindow::answer_check would store
     * the player's pick, but no title code requests the language page. */
    u8 language;
    GameDate date;    /* game_date_get / game_date_set */
    u32 clock_frames; /* frames since the last minute */
    Clock clock;      /* one minute on every 12 * time_scale frames (game_clock_get) */
    s32 weather[WEATHER_FORECAST_DAYS]; /* [0] today; shifted by weather_forecast_shift_day */
    s32 weather_yesterday;              /* weather_day_get(-1) */
    VecFx32 player_pos;   /* Player::set_pos / set_xyz store it, Player::pos returns it */
    MapId current_map;    /* MAP_NONE at reset; game_state_map_is_indoor tests >= MAP_ROOM_FIRST */
    char player_name[13]; /* SaveSlotRecord::build */
    /* The gauges. A gauge's maximum is its base (100 in a new game, 250 at most) plus the pendants'
     * bonus. */
    s16 stamina_base;
    s16 stamina; /* 0 .. stamina_base + stamina_bonus */
    s16 fullness_base;
    s16 fullness; /* 0 .. fullness_base + fullness_bonus */
    s16 stamina_bonus;
    s16 fullness_bonus;
    s32 money;           /* clamp 1e9 (Player::shipping_income_payout) */
    s32 pedometer_steps; /* at most 1000000000 (GameState::pedometer_steps_set) */
    char nickname[13];   /* the player's nickname (nickname_set; message code 0x406D shows it) */
    /* rancher_title_refresh writes it; the assets page draws it (SubShisanMain) */
    char rancher_title[31];
    s32 pending_income; /* unbanked shipping money, zeroed at payout */
    s8 play_flags;      /* GameStatePlayFlag bits */
    /* multiplies every friendship change of an inhabitant, losses too; default 1.0 */
    float friendship_scale;
    float time_scale;        /* default 1.0; minute = 12.0 * time_scale frames */
    s8 toolbar_flags;        /* GameStateToolbarFlag bits */
    u32 player_facing_angle; /* Player::face_angle writes it */
    s8 motion_set;           /* enum MotionSet: the player's animation set */
    union {
        struct {
            ItemStack held_item;
            ItemStack held_item_staged;
        };
        ItemStack held_items[HELD_ITEM_STACKS];
    };
    float stamina_bar;         /* Player::stamina_gauge_reset: 0.5/0.2/0.1/0.0 */
    Clock stamina_drain_clock; /* next drain checkpoint hour 0/2/4/6 */
    float fullness_bar;        /* Player::fullness_gauge_reset: 0.5/0.2/0.0 */
    /* the next Fullness drain: set 2 h ahead by fullness_drain_reset */
    Clock fullness_drain_clock;
    /* drains since the last reset: after each of the first four the next is due in two hours, after
     * any later one in one hour (Player::fullness_drain_update) */
    s8 fullness_drain_steps;
    /* written by Player::night_sleep_apply; read by calendar_day_advanced */
    GameDate last_day_change_date;
    ItemStack rucksack[RUCKSACK_PAGE_MAX][ITEM_SLOTS_PER_PAGE];
    ItemStack toolbar[TOOLBAR_SLOT_COUNT];
    /* The storage pieces. Each is usable once its STAT_*_OWNED is set: item_grades_daily_update
     * tests it before each. */
    ItemStack tool_box[STORAGE_PAGE_MAX][ITEM_SLOTS_PER_PAGE];
    ItemStack refrigerator[STORAGE_PAGE_MAX][ITEM_SLOTS_PER_PAGE];
    ItemStack cabinet[STORAGE_PAGE_MAX][ITEM_SLOTS_PER_PAGE];
    ItemStack beauty_box[STORAGE_PAGE_MAX][ITEM_SLOTS_PER_PAGE];
    ItemStack quality_improver[QUALITY_IMPROVER_PAGES][ITEM_SLOTS_PER_PAGE];
    u8 toolbar_slot_ui_mirror; /* TOOLBAR_SLOT_NONE: put away; mirrors Player.equipped_slot */
    /* The saved cells of the tilled areas and the mushroom logs (Ground::ground_init), each read
     * through its _get accessor and cleared by its _reset member. */
    GroundCell ranch_cells[RANCH_CELL_COUNT];
    GroundCell greenhouse_cells[GREENHOUSE_CELL_COUNT];
    GroundCell rice_field_cells[RICE_FIELD_CELL_COUNT];
    GroundCell mushroom_log_cells[MUSHROOM_LOG_COUNT];
    /* The mine floor's cells (mine_floor_build): the 13x9 floor of the other mine maps, or the
     * 20x14 floor of MAP_MINED_ROOM. */
    GroundCell mine_floor_cells[MINE_FLOOR_CELL_COUNT];
    GroundCell mine_floor_large_cells[MINE_FLOOR_LARGE_CELL_COUNT];
    MapForageTables forage_tables;
    /* "child1" until SCRIPT_CMD_CHILD_SET_NAME sets it; npc_name_format returns it for NPC_CHILD_A
     * and NPC_CHILD_B, SubShisanMain draws it beside the child's hearts */
    char child_name[13];
    InhabitantRecord inhabitant_records[NPC_RECORD_COUNT];
    AnimalRecord animals[ANIMAL_RECORD_COUNT];
    AnimalEventGroupSlots animal_event_groups[ANIMAL_EVENT_GROUP_COUNT];
    WildDogRecord wild_dog;
    EggRecord eggs[EGG_RECORD_COUNT]; /* animals_night_update frees them all each night */
    char ranch_name[13];              /* SaveSlotRecord::build */
    char island_name[13];             /* SubShisanMain's title is it plus " Island Development" */
    /* The game stats by bank (stat_get / stat_set; common/game_stat_ids.hpp): one bit, a byte, a
     * halfword and a word for each. */
    u32 stat_bits[STAT_BANK_BITS_COUNT / STAT_BITS_PER_WORD];
    u8 stat_bytes[STAT_BANK_BYTES_COUNT];
    u16 stat_halves[STAT_BANK_HALVES_COUNT];
    s32 stat_words[STAT_BANK_WORDS_COUNT];
    /* Script.bin event ids, -1 = free: the inhabitants' morning arrival, departure and return
     * scenes, queued by InhabitantManager and SCRIPT_CMD_MORNING_EVENT_ADD */
    s16 morning_events[MORNING_EVENT_COUNT];
    PendingEvent pending_events[PENDING_EVENT_COUNT];
    FishBookRecord fish_book[FISH_BOOK_COUNT];
    RecipeJournalEntry recipe_journal[RECIPE_JOURNAL_COUNT];
    s32 minerals_dug[MINERALS_DUG_COUNT]; /* how many of each mineral were dug up */
    ShippingRecordEntry shipping_records[SHIPPING_RECORD_COUNT];
    /* 1 while the field menu is open: actors, touch and the clock wait
     * (PlayerUser::menu_close_and_unlock and FieldMenuTab::deactivate clear it) */
    s8 menu_lock;
    /* The player runs an action-ring command: set by Player::action_ring_command_execute, cleared
     * when the ring is empty with no tool action pending; at 1 InhabitantManager::touch_select
     * ignores the touch. */
    s8 action_running;
    u8 unk_C7BA[0x22]; /* no code touches these bytes (the save keeps them) */
    /* A third income / expense record: ledger_clear clears it with the day's and the season's;
     * nothing adds to it or reads it (nor the 06:00 cutoff beside the ledger's two,
     * ledger_unused_cutoff_clock). */
    LedgerEntry ledger_unused;
    /* The ledger (SubBalance's pages): this season's days, the four seasons, and the season totals
     * of the last four seasons (season_history[0] the current one). */
    LedgerEntry ledger_days[SEASON_DAY_COUNT];
    LedgerEntry ledger_seasons[SEASON_COUNT];
    /* ledger_season_add mirrors [0], ledger_history_shift */
    LedgerEntry season_history[SEASON_HISTORY_COUNT];
    u8 unk_C914; /* cleared with wireless_active by init_once */
    /* A Wi-Fi session runs (set by the Wi-Fi system or the WM menu): the main loop runs the voice
     * chat and a closed lid only turns the screens off. */
    bool wireless_active;
    s8 save_slot; /* the diary slot loaded (save_slot_set), -1 = none: a new game */
    /* This session continued a saved game: the title stores 1 for Continue, 0 for New Game and
     * Wi-Fi, and a diary slot load raises it; init_finish clears it. */
    s8 continued;
    u8 ready_marker; /* 0x15 = initialized (init_finish) */
    /* The end of the saved block (save_size: save_end - &init_state); the rest is the struct's
     * tail. */
    u8 save_end[7];
    /* The bottom screen is laid out for a right-handed player. */
    int is_right_handed() const
    {
        return play_flags & PLAY_RIGHT_HANDED;
    }
    /* The target preview is shown. */
    bool is_target_preview_visible() const
    {
        return toolbar_flags & TOOLBAR_TARGET_PREVIEW;
    }
    AnimalRecord *animals_begin()
    {
        return animals;
    }
    AnimalRecord *animals_end()
    {
        return animals + ANIMAL_RECORD_COUNT;
    }
};

IOH_CHECK_OFFSET(GameState, init_state, 0x04);
IOH_CHECK_OFFSET(GameState, init_once_done, 0x05);
IOH_CHECK_OFFSET(GameState, language, 0x06);
IOH_CHECK_OFFSET(GameState, date, 0x08);
IOH_CHECK_OFFSET(GameState, clock_frames, 0x10);
IOH_CHECK_OFFSET(GameState, money, 0x64);
IOH_CHECK_OFFSET(GameState, pending_income, 0x98);
IOH_CHECK_OFFSET(GameState, friendship_scale, 0xA0);
IOH_CHECK_OFFSET(GameState, stamina_drain_clock, 0xD0);
IOH_CHECK_OFFSET(GameState, fullness_drain_clock, 0xD8);
IOH_CHECK_OFFSET(GameState, clock, 0x14);
IOH_CHECK_OFFSET(GameState, stat_bits, 0xA804);
IOH_CHECK_OFFSET(GameState, stat_bytes, 0xA844);
IOH_CHECK_OFFSET(GameState, stat_halves, 0xA940);
IOH_CHECK_OFFSET(GameState, stat_words, 0xA964);
IOH_CHECK_OFFSET(GameState, morning_events, 0xA984);
IOH_CHECK_OFFSET(GameState, pending_events, 0xA9E8);
IOH_CHECK_OFFSET(GameState, fish_book, 0xAA9C);
IOH_CHECK_OFFSET(GameState, recipe_journal, 0xAC6C);
IOH_CHECK_OFFSET(GameState, weather, 0x18);
IOH_CHECK_OFFSET(GameState, weather_yesterday, 0x34);
IOH_CHECK_OFFSET(GameState, player_pos, 0x38);
IOH_CHECK_OFFSET(GameState, current_map, 0x44);
IOH_CHECK_OFFSET(GameState, player_name, 0x48);
IOH_CHECK_OFFSET(GameState, ranch_name, 0xA7E8);
IOH_CHECK_OFFSET(GameState, stamina_base, 0x56);
IOH_CHECK_OFFSET(GameState, stamina, 0x58);
IOH_CHECK_OFFSET(GameState, fullness_base, 0x5A);
IOH_CHECK_OFFSET(GameState, fullness, 0x5C);
IOH_CHECK_OFFSET(GameState, stamina_bonus, 0x5E);
IOH_CHECK_OFFSET(GameState, fullness_bonus, 0x60);
IOH_CHECK_OFFSET(GameState, play_flags, 0x9C);
IOH_CHECK_OFFSET(GameState, time_scale, 0xA4);
IOH_CHECK_OFFSET(GameState, toolbar_flags, 0xA8);
IOH_CHECK_OFFSET(GameState, motion_set, 0xB0);
IOH_CHECK_OFFSET(GameState, player_facing_angle, 0xAC);
IOH_CHECK_OFFSET(GameState, held_item, 0xB2);
IOH_CHECK_OFFSET(GameState, stamina_bar, 0xCC);
IOH_CHECK_OFFSET(GameState, fullness_bar, 0xD4);
IOH_CHECK_OFFSET(GameState, fullness_drain_steps, 0xDA);
IOH_CHECK_OFFSET(GameState, last_day_change_date, 0xDC);
IOH_CHECK_OFFSET(GameState, rucksack, 0xE4);
IOH_CHECK_OFFSET(GameState, toolbar, 0x294);
IOH_CHECK_OFFSET(GameState, tool_box, 0x2C4);
IOH_CHECK_OFFSET(GameState, refrigerator, 0x984);
IOH_CHECK_OFFSET(GameState, cabinet, 0x1044);
IOH_CHECK_OFFSET(GameState, beauty_box, 0x1704);
IOH_CHECK_OFFSET(GameState, quality_improver, 0x1DC4);
IOH_CHECK_OFFSET(GameState, toolbar_slot_ui_mirror, 0x1F74);
IOH_CHECK_OFFSET(GameState, ranch_cells, 0x1F78);
IOH_CHECK_OFFSET(GameState, greenhouse_cells, 0x49B4);
IOH_CHECK_OFFSET(GameState, rice_field_cells, 0x5674);
IOH_CHECK_OFFSET(GameState, mushroom_log_cells, 0x5E30);
IOH_CHECK_OFFSET(GameState, mine_floor_cells, 0x5E78);
IOH_CHECK_OFFSET(GameState, mine_floor_large_cells, 0x63F4);
IOH_CHECK_OFFSET(GameState, forage_tables, 0x7114);
IOH_CHECK_OFFSET(GameState, child_name, 0x9B1C);
IOH_CHECK_OFFSET(GameState, minerals_dug, 0xB89C);
IOH_CHECK_SIZE(InhabitantRecord, 0x0C);
IOH_CHECK_OFFSET(GameState, inhabitant_records, 0x9B2C);
IOH_CHECK_OFFSET(GameState, animals, 0x9FF4);
IOH_CHECK_SIZE(AnimalEventGroupSlots, 0x10);
IOH_CHECK_OFFSET(GameState, animal_event_groups, 0xA6DC);
IOH_CHECK_SIZE(WildDogRecord, 0xC);
IOH_CHECK_OFFSET(GameState, wild_dog, 0xA71C);
IOH_CHECK_OFFSET(GameState, eggs, 0xA728);
IOH_CHECK_OFFSET(ShippingRecordEntry, rank, 0x01);
IOH_CHECK_OFFSET(ShippingRecordEntry, count, 0x04);
IOH_CHECK_OFFSET(ShippingRecordEntry, best, 0x08);
IOH_CHECK_SIZE(ShippingRecordEntry, 0x0C);
IOH_CHECK_SIZE(PendingEvent, 0x0C);
IOH_CHECK_OFFSET(GameState, shipping_records, 0xB8F4);
IOH_CHECK_OFFSET(GameState, menu_lock, 0xC7B8);
IOH_CHECK_OFFSET(GameState, action_running, 0xC7B9);
IOH_CHECK_OFFSET(GameState, ledger_days, 0xC7E4);
IOH_CHECK_OFFSET(GameState, ledger_seasons, 0xC8D4);
IOH_CHECK_OFFSET(GameState, ledger_unused, 0xC7DC);
IOH_CHECK_OFFSET(GameState, season_history, 0xC8F4);
IOH_CHECK_OFFSET(GameState, wireless_active, 0xC915);
IOH_CHECK_OFFSET(GameState, save_slot, 0xC916);
IOH_CHECK_OFFSET(GameState, continued, 0xC917);
IOH_CHECK_OFFSET(GameState, ready_marker, 0xC918);
IOH_CHECK_SIZE(GameState, 0xC920);

/* The cap of the money, the pedometer, the account book's income and expense and the other
 * tallies. */
#define GAME_COUNTER_MAX 1000000000

extern const s32 fish_book_record_max; /* 1,000,000,000 */
extern const u32 fish_book_total_max;  /* 4,000,000,000 */
extern const s32 minerals_dug_max;     /* 1,000,000,000 */
extern const s32 shipping_total_max;   /* 1,000,000,000 */

/* The title tables GameState::rancher_title_format reads (game_state.cpp): the points each title
 * starts at, the five ranges of inhabitant records a prefix's group comes from, the points per
 * level from title 37 on. */
#define RANCHER_TITLE_COUNT 53          /* the titles, message MSG_LABEL_RANCHER_TITLES + title */
#define RANCHER_TITLE_PREFIXED_FIRST 28 /* titles 28..45 take a prefix word */
#define RANCHER_TITLE_PREFIXED_END 46
#define RANCHER_TITLE_LEVELED_FIRST 37 /* titles from 37 on add a level */
#define RANCHER_TITLE_LEVEL_MAX 99
#define RANCHER_TITLE_GROUP_COUNT 5 /* a prefix word's groups (rancher_title_groups) */
/* the words of a group (MSG_LABEL_TITLE_WORDS + group * RANCHER_TITLE_WORD_COUNT + word) */
#define RANCHER_TITLE_WORD_COUNT 7
#define RANCHER_TITLE_TEXT_MAX 25    /* the title text's characters, at most */
#define RANCHER_TITLE_LEVEL_DIGITS 2 /* the level after the title, two decimal digits */

struct RancherTitleGroup {
    NpcId first; /* inhabitant record indices first..last */
    NpcId last;
};
extern u32 rancher_title_points[RANCHER_TITLE_COUNT];
extern const RancherTitleGroup rancher_title_groups[RANCHER_TITLE_GROUP_COUNT];
extern const u32 rancher_title_level_steps[RANCHER_TITLE_COUNT - RANCHER_TITLE_LEVELED_FIRST];

#endif
