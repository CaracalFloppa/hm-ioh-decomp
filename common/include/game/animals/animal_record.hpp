/* animal_record.hpp: AnimalRecord, one of the player's animals (GameState::animals), the searches
 * over them, and the functions over all animals. */
#ifndef IOH_ANIMAL_RECORD_HPP
#define IOH_ANIMAL_RECORD_HPP

#include "common/animal_types.hpp"
#include "common/event_ids.hpp"
#include "common/fx.hpp"
#include "common/game_stat_ids.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"

/* An animal's condition, AnimalRecord::condition: the mood icon
 * ShisanAnimalLabel::build_mental_icon shows; set_stress picks healthy or stressed by the stress,
 * is_sick reads ANIMAL_SICK. */
enum AnimalCondition {
    ANIMAL_HEALTHY,
    ANIMAL_STRESSED, /* stress >= 50 */
    ANIMAL_SICK
};

/* An animal record's marks (AnimalRecord::marks, one byte each): what happened to it today and the
 * states that last. clear_daily_marks clears the day's six each night. */
enum AnimalMark {
    ANIMAL_MARK_FED = 0,      /* fed today (its feeder or grass patch; a chick or chicken also by 4
                                 hours outdoors); a new record starts fed */
    ANIMAL_MARK_TALKED = 1,   /* talked to today */
    ANIMAL_MARK_TENDED = 2,   /* picked up, milked, sheared or ridden today */
    ANIMAL_MARK_MINIGAME = 3, /* played the mood minigame today */
    ANIMAL_MARK_BRUSHED = 4,  /* brushed today */
    /* pregnant: the type turns to the pregnant cow / sheep (become_pregnant) */
    ANIMAL_MARK_PREGNANT = 5,
    /* away at a festival (script ops): off every map, no night steps */
    ANIMAL_MARK_AT_FESTIVAL = 6,
    /* left outdoors in a storm: -10 friendship points and +30 stress at night */
    ANIMAL_MARK_LEFT_IN_STORM = 7,
    /* its product (milk or wool) is ready (update_product_ready) */
    ANIMAL_MARK_PRODUCT_READY = 8,
    ANIMAL_MARK_HELD = 9, /* held by the player: it changes map with the player */
    /* wants a new spawn position: set with the map (set_map_id) and by the reset, cleared once
     * spawn_position_take places it */
    ANIMAL_MARK_NEEDS_POSITION = 10,
    ANIMAL_MARK_COUNT
};

/* An animal's bounds (set_award_level, set_friendship_x10, set_stress) and its product's bars. */
#define ANIMAL_AWARD_LEVEL_MAX 5        /* the class titles of a kind (class_title_get) */
#define ANIMAL_FRIENDSHIP_X10_MAX 10000 /* 1000 friendship points, x10 */
#define ANIMAL_STRESS_MAX 100           /* a sick animal's */
#define ANIMAL_STRESSED_MIN 50          /* ANIMAL_STRESSED from here on */
/* the Qu / Sz / Fr bars (product_quality, product_size, product_freshness) */
#define ANIMAL_PRODUCT_BAR_MAX 200
/* The heart bands of bell_range and approach_frames, in friendship points (friendship_x10 / 10; a
 * heart is 100). */
#define ANIMAL_FRIENDSHIP_2_HEARTS 200
#define ANIMAL_FRIENDSHIP_4_HEARTS 400
#define ANIMAL_FRIENDSHIP_6_HEARTS 600
#define ANIMAL_FRIENDSHIP_8_HEARTS 800
#define ANIMAL_OUTDOOR_FEED_HOURS 4 /* this long outdoors feeds it (outdoor_feed) */
#define ANIMAL_SUNNY_HOUR_FRIENDSHIP_X10                                                           \
    2 /* what an hour outdoors in fine weather adds, and takes off the stress */
#define ANIMAL_WOOL_REGROW_NIGHTS 3 /* a sheared sheep's nights to its wool (regrow_wool) */

/* The mood minigame an animal offers today (AnimalRecord::minigame, minigame_roll; while it is the
 * active animal, active_minigame): MinigameScene::create_minigame builds it, minigame_event_get
 * gives its event. */
enum AnimalMinigame {
    ANIMAL_MINIGAME_NONE,
    ANIMAL_MINIGAME_PETTING, /* NadenadeMinigame, EVENT_PETTING */
    ANIMAL_MINIGAME_MILKING, /* CowMinigame, EVENT_MILK */
    ANIMAL_MINIGAME_SHEARING /* SheepMinigame, EVENT_SHEAR */
};

/* The kinds of AnimalRecord::class_title_get's class titles: MSG_BANK_ANIMAL_CLASSES holds
 * ANIMAL_AWARD_LEVEL_MAX titles of each kind, in this order. */
enum AnimalClassKind {
    ANIMAL_CLASS_CHICKEN,
    ANIMAL_CLASS_COW,
    ANIMAL_CLASS_SHEEP,
    ANIMAL_CLASS_DOG,
    ANIMAL_CLASS_HORSE
};

/* AnimalRecord::counters: the day counts the night keeps (day_counters_advance) and the festival
 * places; each is clamped to its animal_counter_limits row. */
enum AnimalCounter {
    ANIMAL_COUNTER_SICK_DAYS, /* nights sick (ANIMAL_SICK) */
    /* nights fed: a young animal grows up at its adult type's growth threshold */
    ANIMAL_COUNTER_FED_DAYS,
    /* nights in a row not talked to, picked up, played with or brushed */
    ANIMAL_COUNTER_UNTENDED_DAYS,
    /* nights pregnant (birth_due_check), or a sheared sheep's wool nights */
    ANIMAL_COUNTER_WAIT_DAYS,
    /* the festival places it took (product_size; SubAnimal shows the three) */
    ANIMAL_COUNTER_FESTIVAL_WINS,
    ANIMAL_COUNTER_FESTIVAL_SECONDS,
    ANIMAL_COUNTER_FESTIVAL_THIRDS,
    ANIMAL_COUNTER_UNUSED_7, /* never counted */
    ANIMAL_COUNTER_COUNT,
};

struct AnimalRecord {
    AnimalRecord();  /* animal_record.cpp: the next serial, a free record */
    ~AnimalRecord(); /* empty */

    void init(int name, int type, int friendship); /* a new animal (GameState::animal_add) */
    void set_name(int text);
    void set_type(int value);
    void set_map_id(int value); /* also sets ANIMAL_MARK_NEEDS_POSITION */
    void set_pos_x(int x);
    void set_pos_z(int z);
    void set_award_level(int value);
    void set_birth_date(GameDate date);
    void set_friendship(int friendship);
    void set_friendship_x10(int value);
    void set_stress(int value);            /* 0..100, the condition follows */
    void set_dog_mine_floor(int floor);    /* the dog keeps it in `stress` */
    void set_condition(int new_condition); /* the condition byte */
    void set_minigame(char value);
    void set_food_id(int value);            /* negative: none */
    void set_outdoor_time(Clock time);      /* and the hourly outdoor friendship / stress */
    void set_pen_index(int pen);            /* a pregnant animal's birthing pen */
    void set_counter(int index, int value); /* clamped to the counter's limit */
    void set_mark(int index);               /* marks[index] = 1 (an AnimalMark) */
    void clear_mark(int index);
    void set_feeder(int value);      /* a feeder's stat id or -1 */
    void set_grass_patch(int value); /* past the Ranch's cells: none */
    void clear_food_id();
    bool counter_is_full(AnimalCounter index);

    /* The night update (GameState::animals_night_update, SCRIPT_CMD_ANIMAL_DAY_CHANGE):
     * night_update runs the rest in order. */
    void night_update(); /* skipped while away at a festival */
    void outdoor_feed(); /* 4+ hours outdoors feed a chicken, the rest eat */
    void try_eat();
    void return_to_ranch();      /* back to the Ranch */
    void day_counters_advance(); /* sick, fed, untended and wait days */
    void grow_up();              /* chick, calf, lamb -> adult */
    void become_pregnant();      /* cow / sheep with ANIMAL_MARK_PREGNANT -> the pregnant type */
    void regrow_wool();          /* sheared sheep -> sheep after 3 days */
    void night_friendship_update();
    void night_stress_update();
    void sickness_roll();
    void illness_death_roll();
    void old_age_roll();
    void birth_due_check();
    void egg_lay();
    void update_product_ready();
    void minigame_roll();
    void clear_daily_marks();
    void storm_check(); /* outdoors, with a typhoon or blizzard coming */

    bool is_outdoors(); /* on one of the island's areas */
    void add_friendship(int delta);
    void add_stress(int delta);
    bool is_sick(); /* ANIMAL_SICK */
    /* The minigame on offer, for an animal neither sick nor pregnant; 0 otherwise (the actor's icon
     * and event, the Milker and the Clipper). */
    int offered_minigame()
    {
        if (!is_sick() && !is_pregnant(0))
            return minigame;
        return 0;
    }
    /* The stress byte; 0 for the dog, which keeps its mine floor there (set_dog_mine_floor). */
    int stress_get() const
    {
        return type == ANIMAL_DOG ? 0 : stress;
    }
    void eat(); /* its grass patch or feeder (food_id) */
    bool has_food();
    bool can_eat(); /* an assigned patch / feeder and not fed yet */
    void increment_counter(int index);

    /* The field: map changes, the bell, the active animal, its product and its food slot. */
    void map_changed(MapId map); /* the player enters `map` */
    void release();              /* empty the name, a free slot */
    bool is_free();              /* an empty name */
    bool is_pregnant(
        bool type_only); /* the pregnant types; without `type_only` ANIMAL_MARK_PREGNANT too */
    bool is_on_map(MapId map); /* MAP_NONE: any map; in use, not away */
    void raise_award_level();  /* award_level + 1 */
    int class_title_get();     /* the class's title at award_level */
    void tool_hit_penalty();   /* -10 friendship points, +10 stress */
    void bite_penalty();       /* -2 friendship points, +10 stress */
    int product_quality();     /* the Qu bar, 0..200 */
    int product_size();        /* the Sz bar, 0..200 */
    int product_freshness();   /* the Fr bar of a new product, 200 */
    int bell_range();          /* 3..7 by heart band */
    int approach_frames();
    bool bell_answer_roll();
    void reset_status();                       /* condition and stress 0 */
    void minigame_prepare();                   /* its minigame becomes the active one */
    int minigame_icon();                       /* the minigame's EFFECT_MENTALICON_*, or -1 */
    bool has_minigame();                       /* one on offer, not sick, not pregnant */
    int minigame_bonus();                      /* the mood minigame's result while active */
    bool food_position_get(VecFx32 *position); /* where its food slot is */
    bool has_minigame_result();
    void follow_building_upgrade();
    void spawn_position_take();
    void food_assign(); /* the next food slot of its deck */
    bool is_birthing_pen_stat(int value);
    /* A pregnant animal's birthing pen (set_pen_index keeps it in the outdoor hour byte), else
     * -1. */
    int pen_index()
    {
        int pen;

        if (is_pregnant(1) && (u8)outdoor_time.hour != 0xff)
            pen = (u8)outdoor_time.hour;
        else
            pen = -1;
        return pen;
    }

    u8 serial;
    char name[13]; /* name[0] == 0: a free slot (is_free) */
    u8 type;       /* AnimalType 0..10 */
    /* The map the animal is on: an outdoor area or a ranch building;
     * animal_home_map gives the default, set_map_id stores it. */
    u8 map_id;
    s32 pos_x; /* set_pos_x; spawn_position_take sets it */
    s32 pos_z; /* set_pos_z */
    /* The animal's award level, 0..5: SCRIPT_CMD_ANIMAL_RAISE_AWARD raises it
     * (SCRIPT_CMD_ANIMAL_AWARDS_RECORD then counts an animal award in the records),
     * SCRIPT_CMD_ANIMAL_GET_AWARD reads it; class_title_get turns it into the class title SubAnimal
     * shows. */
    u8 award_level;
    /* the date the animal came to the ranch: SubAnimal::show_animal shows it as its birthday
     * ("DOB:"), the old-age roll counts the days since */
    GameDate birth_date;
    u16 friendship_x10; /* 0..10000: ten times the friendship points; a heart is 100 points */
    /* 0..100 (set_stress; ShisanAnimalLabel::build_stress). The dog has no stress: it keeps the
     * mine floor it is on here (set_dog_mine_floor), so the readers take it as 0 (stress_get). */
    u8 stress;
    u8 condition;                      /* AnimalCondition */
    u8 minigame;                       /* AnimalMinigame: set_minigame, the selection roll's pick */
    u16 food_id;                       /* the food slot (food_assign): a grass patch
 * (ground cell index) on the Ranch, else a feeder stat; 0xFFFF none */
    Clock outdoor_time;                /* hh:mm spent outdoors today (set_outdoor_time); a
                                     * pregnant animal keeps its birthing-pen slot in the hour byte
                                     * (set_pen_index) */
    u8 counters[ANIMAL_COUNTER_COUNT]; /* AnimalCounter */
    u8 marks[14]; /* AnimalMark: set_mark / clear_mark; script ops read and write them by index;
                                        * the last three are never used */
};
IOH_CHECK_OFFSET(AnimalRecord, name, 0x01);
IOH_CHECK_OFFSET(AnimalRecord, type, 0x0E);
IOH_CHECK_OFFSET(AnimalRecord, map_id, 0x0F);
IOH_CHECK_OFFSET(AnimalRecord, pos_x, 0x10);
IOH_CHECK_OFFSET(AnimalRecord, pos_z, 0x14);
IOH_CHECK_OFFSET(AnimalRecord, award_level, 0x18);
IOH_CHECK_OFFSET(AnimalRecord, birth_date, 0x1C);
IOH_CHECK_OFFSET(AnimalRecord, friendship_x10, 0x24);
IOH_CHECK_OFFSET(AnimalRecord, stress, 0x26);
IOH_CHECK_OFFSET(AnimalRecord, condition, 0x27);
IOH_CHECK_OFFSET(AnimalRecord, outdoor_time, 0x2C);
IOH_CHECK_OFFSET(AnimalRecord, counters, 0x2E);
IOH_CHECK_OFFSET(AnimalRecord, marks, 0x36);
IOH_CHECK_SIZE(AnimalRecord, 0x44);
IOH_CHECK_OFFSET(AnimalRecord, food_id, 0x2A);

/* A record that is in use and has the given type. */
struct AnimalTypeIs {
    AnimalType type;
    AnimalTypeIs(AnimalType wanted) : type(wanted)
    {
    }
    bool operator()(AnimalRecord &record) const
    {
        return !record.is_free() && type == record.type;
    }
};

template <class It, class Pred> inline It find_if(It first, It last, Pred pred)
{
    while (first != last && !pred(*first))
        ++first;
    return first;
}

template <class It, class Pred> inline int count_if(It first, It last, Pred pred)
{
    int count = 0;
    for (; first != last; ++first) {
        if (pred(*first))
            ++count;
    }
    return count;
}

/* animal_record.cpp's functions over all animals. */
int birthing_pen_index(int value);
GameStatId birthing_pen_stat_id(int index);
bool is_birthing_pen_taken(int id);
bool is_birthing_pen_stat_taken(int stat_id);
void animals_place(MapId map);
EventId minigame_event_get(void);
void active_minigame_clear(void);
int animal_growth_days(int type);
MapId animal_home_map(int type);
bool is_mine_map(MapId map_id);
bool is_minigame_active(void);
void animals_food_assign(void);
void animals_leave_building_site(int building_stat);
void animal_weather_store(void);

/* The animal whose minigame is on (AnimalRecord::minigame_prepare), its type while it is to be
 * petted (NadenadeMinigame's animal), the minigame's progress when MinigameScene ends (the mood
 * minigame's result, AnimalRecord::minigame_bonus) and today's weather (animal_weather_store). */
extern AnimalRecord *g_minigame_animal;
extern int nadenade_animal_type;
extern int minigame_exit_progress;
extern int animal_weather;
extern int animal_next_serial; /* the next record's serial */
/* active_minigame: the active animal's minigame (AnimalMinigame), stored by
 * AnimalRecord::minigame_prepare (none for a sick or pregnant animal) and played by
 * MinigameScene::create_minigame; minigame_saved_music, the music FieldScene's constructor
 * starts while one is set. */
extern int active_minigame;
extern int minigame_saved_music;
/* the last Milker / Clipper scan's sweep flag (SCRIPT_CMD_ANIMAL_TOOL_SWEEP) */
extern u8 animal_tool_sweep;
/* Each AnimalCounter's limit: the counters are clamped to it. */
extern const int animal_counter_limits[ANIMAL_COUNTER_COUNT];

#endif
