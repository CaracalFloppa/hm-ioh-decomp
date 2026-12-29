/* animal_record.cpp: AnimalRecord, one of the player's animals: its day and night, food, health,
 * mood, products, minigames and death; and the decks that deal the animals on a map their positions
 * and food. */
#include "game/animals/animal_record.hpp"

#include <string.h>

#include "common/animal_types.hpp"
#include "common/effect_ids.hpp"
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/map_ids.hpp"

#include "game/animals/animal_manager.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/ground_object.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/game_state_record_banks.hpp"
#include "game/items/item_stack.hpp"

#include "system/math/random.hpp"
#include "system/sound/sound.hpp"

#include "game/animals/animal_decks.hpp"
#include "common/region_box.hpp"

// --------------------
// TYPES
// --------------------

struct StatIdTable {
    int id[COOP_PLACES];
};

// --------------------
// CONSTANTS
// --------------------

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* sickness_roll: the chance (percent) that an animal falls sick in the night, by its stress. */
enum SickChance {
    SICK_CHANCE_STRESS_50S = 10, /* stress ANIMAL_STRESSED_MIN (50) .. 59 */
    SICK_CHANCE_STRESS_60S = 20,
    SICK_CHANCE_STRESS_70S = 40,
    SICK_CHANCE_STRESS_80S = 60,
    SICK_CHANCE_STRESS_90S = 80,
    SICK_CHANCE_STRESS_MAX = 10, /* ANIMAL_STRESS_MAX */
};
/* sickness_roll's stress bands past the first (ANIMAL_STRESSED_MIN): each one's lowest stress. */
enum StressBand {
    STRESS_60S = 60,
    STRESS_70S = 70,
    STRESS_80S = 80,
    STRESS_90S = 90,
};

/* product_quality: the friendship points' share of the product's quality, points / 4 calm or points
 * / 8 stressed. */
#define PRODUCT_QUALITY_FRIENDSHIP_DIVISOR_CALM 4
#define PRODUCT_QUALITY_FRIENDSHIP_DIVISOR_STRESSED 8

/* minigame_roll: the chance (percent) of each mood minigame on a day (an animal that may do both
 * can only end up with the second). */
#define MINIGAME_PETTING_CHANCE 15
#define MINIGAME_MILKING_CHANCE 15  /* a cow */
#define MINIGAME_SHEARING_CHANCE 60 /* a sheep with its wool */

/* IdDeck::add: a full deck replaces a random entry with this chance (percent). */
#define ID_DECK_REPLACE_CHANCE 25

/* ANIMAL_COUNTER_SICK_DAYS' limit: illness_death_roll has a column for each night sick */
#define ANIMAL_SICK_DAYS_MAX 5

// --------------------
// FUNCTIONS
// --------------------

template <class T> void swap(T &first, T &second)
{
    T old_first = first;
    first = second;
    second = old_first;
}

/* The birthing pens' game-stat ids and the counters' limits. */
static const GameStatId birthing_pen_stat_ids[BIRTHING_PENS] = {
    STAT_BIRTHING_PEN_0, STAT_BIRTHING_PEN_1, STAT_BIRTHING_PEN_2, STAT_BIRTHING_PEN_3};
const int animal_counter_limits[ANIMAL_COUNTER_COUNT] = {
    /* ANIMAL_COUNTER_SICK_DAYS */ ANIMAL_SICK_DAYS_MAX,
    /* ANIMAL_COUNTER_FED_DAYS */ 19,
    /* ANIMAL_COUNTER_UNTENDED_DAYS */ 2,
    /* ANIMAL_COUNTER_WAIT_DAYS */ 21,
    /* ANIMAL_COUNTER_FESTIVAL_WINS */ 0xff,
    /* ANIMAL_COUNTER_FESTIVAL_SECONDS */ 0xff,
    /* ANIMAL_COUNTER_FESTIVAL_THIRDS */ 0xff,
    /* ANIMAL_COUNTER_UNUSED_7 */ 0xff,
};
IOH_CHECK_COUNT(animal_counter_limits, ANIMAL_COUNTER_COUNT);

/* Birthing pen `index`'s game-stat id. */
GameStatId birthing_pen_stat_id(int index)
{
    return birthing_pen_stat_ids[index];
}

/* The birthing pen whose game-stat id is `value`, or -1. */
int birthing_pen_index(int value)
{
    unsigned int i;
    for (i = 0; i < BIRTHING_PENS; i++) {
        if (birthing_pen_stat_ids[i] == value)
            return i;
    }
    return -1;
}

/* The file's globals: the six decks, the counters and the active minigame. */
SpawnPositionDeck spawn_position_deck;
BirthingPenDeck birthing_pen_deck;
RanchGrassDeck ranch_grass_deck;
BarnFeederDeck barn_feeder_deck;
CoopFeederDeck coop_feeder_deck;
PetBinDeck pet_bin_deck;
int animal_next_serial;
int active_minigame;
int minigame_saved_music;
u8 animal_tool_sweep;
/* The minigame being played: its animal, the type for the petting minigame ("nadenade" in the
 * names), its result. */
#pragma explicit_zero_data on
AnimalRecord *g_minigame_animal = 0;
#pragma explicit_zero_data reset
int nadenade_animal_type = -1;
int minigame_exit_progress = -1;
int animal_weather = -1;

/* The spawn positions of the barn, the coop and the Stable (the dog and the horse), the
 * rectangles the Ranch scatters its positions in (by the map before it), and the
 * birthing pens before and after the barn's last enlargement (STAT_BARN_SIZE
 * BARN_SIZE_XL). */
const AnimalPosition barn_spawn_positions[BARN_PLACES] = {
    AnimalPosition(FX32_CONST(-23.9), FX32_CONST(3.5)),
    AnimalPosition(FX32_CONST(-17.6), FX32_CONST(20.5)),
    AnimalPosition(FX32_CONST(-4.8), FX32_CONST(14.6)),
    AnimalPosition(FX32_CONST(10.4), FX32_CONST(19.0)),
    AnimalPosition(FX32_CONST(25.8), FX32_CONST(17.3)),
    AnimalPosition(FX32_CONST(26.4), FX32_CONST(-2.3)),
    AnimalPosition(FX32_CONST(15.1), FX32_CONST(0.6)),
    AnimalPosition(FX32_CONST(22.9), FX32_CONST(-20.7)),
    AnimalPosition(FX32_CONST(-0.3), FX32_CONST(2.8)),
    AnimalPosition(FX32_CONST(-5.1), FX32_CONST(-13.7)),
    AnimalPosition(FX32_CONST(6.0), FX32_CONST(-20.2)),
    AnimalPosition(FX32_CONST(-12.9), FX32_CONST(-1.1))};
const AnimalPosition coop_spawn_positions[COOP_PLACES] = {
    AnimalPosition(FX32_CONST(-27.4), FX32_CONST(12.6)),
    AnimalPosition(FX32_CONST(-22.5), FX32_CONST(5.8)),
    AnimalPosition(FX32_CONST(-23.4), FX32_CONST(-5.4)),
    AnimalPosition(FX32_CONST(-15.4), FX32_CONST(-9.7)),
    AnimalPosition(FX32_CONST(-9.4), FX32_CONST(15.6)),
    AnimalPosition(FX32_CONST(-6.2), FX32_CONST(5.7)),
    AnimalPosition(FX32_CONST(7.7), FX32_CONST(11.6)),
    AnimalPosition(FX32_CONST(3.4), FX32_CONST(-3.7)),
    AnimalPosition(FX32_CONST(12.2), FX32_CONST(-8.8)),
    AnimalPosition(FX32_CONST(17.2), FX32_CONST(10.5)),
    AnimalPosition(FX32_CONST(22.9), FX32_CONST(9.2)),
    AnimalPosition(FX32_CONST(26.0), FX32_CONST(-11.5))};
const AnimalPosition stable_spawn_positions[STABLE_PLACES] = {
    AnimalPosition(FX32_CONST(9.8), FX32_CONST(-1.2)),
    AnimalPosition(FX32_CONST(-9.7), FX32_CONST(9.7))};
const RegionBox ranch_spawn_box_from_barn =
    RegionBox(FX32_CONST(80.0), FX32_CONST(-55.0), FX32_CONST(100.0), FX32_CONST(-45.0));
const RegionBox ranch_spawn_box_from_stable =
    RegionBox(FX32_CONST(-9.4), FX32_CONST(122.1), FX32_CONST(2.1), FX32_CONST(133.3));
const RegionBox ranch_spawn_box =
    RegionBox(FX32_CONST(-10.0), FX32_CONST(130.0), FX32_CONST(10.0), FX32_CONST(150.0));
const AnimalPosition birthing_pen_positions[BIRTHING_PENS] = {
    AnimalPosition(FX32_CONST(-12.5), FX32_CONST(-19.5)),
    AnimalPosition(FX32_CONST(12.5), FX32_CONST(-19.5)),
    AnimalPosition(FX32_CONST(37.5), FX32_CONST(-19.5)),
    AnimalPosition(FX32_CONST(62.5), FX32_CONST(-19.5))};
const AnimalPosition birthing_pen_positions_xl[BIRTHING_PENS] = {
    AnimalPosition(FX32_CONST(-12.5), FX32_CONST(-38.5)),
    AnimalPosition(FX32_CONST(12.5), FX32_CONST(-38.5)),
    AnimalPosition(FX32_CONST(37.5), FX32_CONST(-38.5)),
    AnimalPosition(FX32_CONST(62.5), FX32_CONST(-38.5))};

/* The next serial from the file's counter, a free record. */
AnimalRecord::AnimalRecord()
{
    serial = animal_next_serial++;
    type = 0;
    map_id = MAP_RANCH_AREA;
    pos_x = 0;
    pos_z = 0;
    award_level = 0;
    friendship_x10 = 0;
    stress = 0;
    condition = 0;
    minigame = 0;
    food_id = 0xffff;
    outdoor_time.hour = 0;
    release();
}

AnimalRecord::~AnimalRecord()
{
}

/* Set up a free record for a new animal (GameState::animal_add): its name, type and home map, today
 * as its birth date, `friendship` friendship points, health and no stress, no food slot, every
 * counter cleared but the growth one (animal_growth_days), fed today (ANIMAL_MARK_FED) and still to
 * be placed (ANIMAL_MARK_NEEDS_POSITION). */
void AnimalRecord::init(int name, int type, int friendship)
{
    unsigned int i;
    GameDate date;

    Clock pair = {0, 0};

    set_name(name);
    set_type(type);
    set_map_id(animal_home_map(type));
    set_pos_x(0);
    set_pos_z(0);
    set_award_level(0);

    game_date_get(&date);
    set_birth_date(date);
    set_friendship(friendship);
    set_condition(ANIMAL_HEALTHY);
    set_stress(0);
    set_dog_mine_floor(0);
    set_minigame(0);
    clear_food_id();

    set_outdoor_time(pair);
    set_pen_index(-1);

    for (i = 0; i < ANIMAL_COUNTER_COUNT; i++)
        set_counter(i, 0);
    set_counter(ANIMAL_COUNTER_FED_DAYS, animal_growth_days(type));

    for (i = 0; i < ANIMAL_MARK_COUNT; i++)
        clear_mark(i);

    update_product_ready();
    set_mark(ANIMAL_MARK_FED);
    set_mark(ANIMAL_MARK_NEEDS_POSITION);
}

/* The night update of one animal (GameState::animals_night_update runs it for every record,
 * SCRIPT_CMD_ANIMAL_DAY_CHANGE): unless away at a festival (marks[ANIMAL_MARK_AT_FESTIVAL]), the
 * night's steps in order. */
void AnimalRecord::night_update()
{
    if (marks[ANIMAL_MARK_AT_FESTIVAL] != 0)
        return;
    outdoor_feed();
    try_eat();
    return_to_ranch();
    day_counters_advance();
    grow_up();
    become_pregnant();
    regrow_wool();
    night_friendship_update();
    night_stress_update();
    sickness_roll();
    illness_death_roll();
    old_age_roll();
    birth_due_check();
    egg_lay();
    update_product_ready();
    minigame_roll();
    clear_daily_marks();
    storm_check();
}

/* The player enters map `map` (AnimalManager, for every record on a map): a held animal
 * (marks[ANIMAL_MARK_HELD]) comes along, and the dog carried into a mine takes the floor
 * (set_dog_mine_floor). */
void AnimalRecord::map_changed(MapId map)
{
    if (marks[ANIMAL_MARK_HELD] != 0) {
        set_map_id(map);
        clear_mark(ANIMAL_MARK_NEEDS_POSITION);
        if (is_mine_map(map))
            set_dog_mine_floor(GameState::instance()->stat_get(STAT_MINE_FLOOR));
    }
    follow_building_upgrade();
    outdoor_feed();
}

/* Frees a record: an empty name marks a free slot (is_free). */
void AnimalRecord::release()
{
    name[0] = 0;
}

/* Whether the record is free (its name is empty). */
bool AnimalRecord::is_free()
{
    return name[0] == 0;
}

/* Whether the animal is on map `map` (MAP_NONE: on any map), in use and not away at a festival
 * (marks[ANIMAL_MARK_AT_FESTIVAL]); the dog in a mine also has to be on the current floor. */
bool AnimalRecord::is_on_map(MapId map)
{
    bool any_map = (map == MAP_NONE);
    int matches = (map == map_id);
    bool result = false;

    if (!any_map && matches) {
        if (type == ANIMAL_DOG) {
            if (is_mine_map(map)) {
                int floor;

                floor = GameState::instance()->stat_get(STAT_MINE_FLOOR);
                if ((type != ANIMAL_DOG ? 0 : stress) != floor)
                    matches = 0;
            }
        }
    }
    if (!is_free() && marks[ANIMAL_MARK_AT_FESTIVAL] == 0) {
        if (any_map || matches)
            result = true;
    }
    return result;
}

/* Whether the animal is on an outdoor map, one of the island's areas. */
bool AnimalRecord::is_outdoors()
{
    int value = map_id;
    return value < MAP_ROOM_FIRST;
}

/* Whether the animal is pregnant: a pregnant cow or sheep (its type, moved to the birthing pen),
 * or, without `type_only`, an animal whose pregnant flag (marks[ANIMAL_MARK_PREGNANT]) is set and
 * has not yet become that type (AnimalRecord::become_pregnant makes it so).  Pregnant animals are
 * not milked or sheared (AnimalActor), count pregnancy days (ANIMAL_COUNTER_WAIT_DAYS) and skip the
 * outdoor-hours charge. */
bool AnimalRecord::is_pregnant(bool type_only)
{
    switch (type) {
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_SHEEP_PREGNANT:
        return true;
    }
    if (!type_only) {
        if (marks[ANIMAL_MARK_PREGNANT] != 0)
            return true;
    }
    return false;
}

/* Raise the award level by one (set_award_level clamps it to 5): SCRIPT_CMD_ANIMAL_RAISE_AWARD. */
void AnimalRecord::raise_award_level()
{
    set_award_level(award_level + 1);
}

/* The title of the animal's class at its award level, or -1 without an award. */
int AnimalRecord::class_title_get()
{
    int kind = 0;
    int title = -1;
    int award;

    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        kind = ANIMAL_CLASS_CHICKEN;
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        kind = ANIMAL_CLASS_COW;
        break;
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        kind = ANIMAL_CLASS_SHEEP;
        break;
    case ANIMAL_DOG:
        kind = ANIMAL_CLASS_DOG;
        break;
    case ANIMAL_HORSE:
        kind = ANIMAL_CLASS_HORSE;
        break;
    }
    award = award_level;
    if (award != 0)
        title = (kind + 1) * ANIMAL_AWARD_LEVEL_MAX - award;
    return title;
}

/* A tool hit on an animal: -10 friendship points, +10 stress (AnimalActor / DogActor::hit with
 * `by_tool`, from the player's tool swing). */
void AnimalRecord::tool_hit_penalty()
{
    add_friendship(-10);
    add_stress(10);
}

/* A wild-dog bite: -2 friendship points, +10 stress (hit(0, 0) from
 * DogActorBase::attack_target). */
void AnimalRecord::bite_penalty()
{
    add_friendship(-2);
    add_stress(10);
}

/* Add `delta` friendship points. */
void AnimalRecord::add_friendship(int delta)
{
    set_friendship_x10(delta * 10 + friendship_x10);
}

/* The Qu bar of the animal's product: a random 30..50 + friendship points / 4, or 10..30 + points /
 * 8 when the animal is stressed or sick, plus the mood minigame's result (minigame_bonus);
 * 0..200. */
int AnimalRecord::product_quality()
{
    int divisor;
    int value;
    int total;
    int result;

    if (condition == ANIMAL_HEALTHY) {
        divisor = PRODUCT_QUALITY_FRIENDSHIP_DIVISOR_CALM;
        value = rand_range(30, 50);
    } else {
        divisor = PRODUCT_QUALITY_FRIENDSHIP_DIVISOR_STRESSED;
        value = rand_range(10, 30);
    }
    total = value + friendship_x10 / 10 / divisor;
    result = total + minigame_bonus();
    if (result <= 0)
        result = 0;
    if (result > ANIMAL_PRODUCT_BAR_MAX)
        result = ANIMAL_PRODUCT_BAR_MAX;
    return result;
}

/* The Sz bar of the animal's product: 100 - stress, or 200 / 180 / 150 - stress (x
 * 1.0 / 1.2 / 1.2) once the animal has won / placed 2nd / placed 3rd at its festival
 * (ANIMAL_COUNTER_FESTIVAL_WINS, _SECONDS, _THIRDS), plus the mood minigame's result; 0..200. */
int AnimalRecord::product_size()
{
    int stress_fx;
    int unstressed_size;
    int scale;
    int scaled;
    int result;

    stress_fx = FX32_CONST(stress_get());

    if ((int)counters[ANIMAL_COUNTER_FESTIVAL_WINS] > 0) {
        unstressed_size = ANIMAL_PRODUCT_BAR_MAX;
        scale = FX32_ONE;
    } else if ((int)counters[ANIMAL_COUNTER_FESTIVAL_SECONDS] > 0) {
        unstressed_size = 180;
        scale = FX32_CONST(1.2);
    } else if ((int)counters[ANIMAL_COUNTER_FESTIVAL_THIRDS] > 0) {
        unstressed_size = 150;
        scale = FX32_CONST(1.2);
    } else {
        unstressed_size = 100;
        scale = FX32_ONE;
    }
    scaled = FX_MUL(stress_fx, scale);
    scaled = unstressed_size - (scaled >> 12);
    result = scaled + minigame_bonus();
    if (result <= 0)
        result = 0;
    if (result > ANIMAL_PRODUCT_BAR_MAX)
        result = ANIMAL_PRODUCT_BAR_MAX;
    return result;
}

/* The Fr bar of a product when it is made: 200. */
int AnimalRecord::product_freshness()
{
    return ANIMAL_PRODUCT_BAR_MAX;
}

/* How far the animal hears the bell: AnimalActorBase::target_in_range's range, 3..7 steps of
 * ANIMAL_RANGE_STEP on each side, by friendship points: up to 200, 400, 600, 800, more. */
int AnimalRecord::bell_range()
{
    int friendship = friendship_x10 / 10;
    if (friendship <= ANIMAL_FRIENDSHIP_2_HEARTS)
        return 3;
    if (friendship > ANIMAL_FRIENDSHIP_2_HEARTS && friendship <= ANIMAL_FRIENDSHIP_4_HEARTS)
        return 4;
    if (friendship > ANIMAL_FRIENDSHIP_4_HEARTS && friendship <= ANIMAL_FRIENDSHIP_6_HEARTS)
        return 5;
    if (friendship > ANIMAL_FRIENDSHIP_6_HEARTS && friendship <= ANIMAL_FRIENDSHIP_8_HEARTS)
        return 6;
    return 7;
}

/* How long an animal answering the bell walks to the player (AnimalApproachBehavior::start): random
 * 5-10 / 11-15 / 16-20 / 21-25 / 26-30 seconds by friendship points: up to 200, 400, 600, 800,
 * more. */
int AnimalRecord::approach_frames()
{
    int friendship = friendship_x10 / 10;
    int seconds_min, seconds_max;

    if (friendship <= ANIMAL_FRIENDSHIP_2_HEARTS) {
        seconds_min = 5;
        seconds_max = 10;
    } else if (friendship > ANIMAL_FRIENDSHIP_2_HEARTS &&
               friendship <= ANIMAL_FRIENDSHIP_4_HEARTS) {
        seconds_min = 11;
        seconds_max = 15;
    } else if (friendship > ANIMAL_FRIENDSHIP_4_HEARTS &&
               friendship <= ANIMAL_FRIENDSHIP_6_HEARTS) {
        seconds_min = 16;
        seconds_max = 20;
    } else if (friendship > ANIMAL_FRIENDSHIP_6_HEARTS &&
               friendship <= ANIMAL_FRIENDSHIP_8_HEARTS) {
        seconds_min = 21;
        seconds_max = 25;
    } else {
        seconds_min = 26;
        seconds_max = 30;
    }
    return rand_range(seconds_min, seconds_max) * FRAMES_PER_SECOND;
}

/* Does the animal answer the bell: every kind but the chickens and the pregnant ones, always when
 * healthy, half the time when stressed, never when sick. */
bool AnimalRecord::bell_answer_roll()
{
    int percent = 0;

    /* ANIMAL_COW_PREGNANT and ANIMAL_SHEEP_PREGNANT are not listed: a pregnant cow or sheep
     * never answers the bell. */
    switch (type) {
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        switch (condition) {
        case ANIMAL_HEALTHY:
            percent = 100;
            break;
        case ANIMAL_STRESSED:
            percent = 50;
            break;
        case ANIMAL_SICK:
            break;
        }
        break;
    }
    return rand_percent(percent);
}

/* Add `delta` to the stress (set_stress clamps it). */
void AnimalRecord::add_stress(int delta)
{
    set_stress(stress + delta);
}

/* Healthy, with no stress. */
void AnimalRecord::reset_status()
{
    set_condition(ANIMAL_HEALTHY);
    set_stress(0);
}

/* Whether the animal is sick. */
bool AnimalRecord::is_sick()
{
    return condition == ANIMAL_SICK;
}

/* Makes the minigame on offer the active one, for this animal, and withdraws the offer. */
void AnimalRecord::minigame_prepare()
{
    int offer = offered_minigame();

    g_minigame_animal = this;
    active_minigame = offer;
    if (offer == ANIMAL_MINIGAME_PETTING)
        nadenade_animal_type = type;
    minigame_saved_music = (int)sound_current_sequence_get();
    set_minigame(0);
}

/* The icon of the minigame on offer, or -1. */
int AnimalRecord::minigame_icon()
{
    int offer;
    int icon = -1;

    offer = offered_minigame();
    switch (offer) {
    case ANIMAL_MINIGAME_PETTING:
        icon = EFFECT_MENTALICON_24;
        break;
    case ANIMAL_MINIGAME_MILKING:
        icon = EFFECT_MENTALICON_25;
        break;
    case ANIMAL_MINIGAME_SHEARING:
        icon = EFFECT_MENTALICON_26;
        break;
    }
    return icon;
}

/* Whether the animal has a minigame on offer; a sick or pregnant one has none. */
bool AnimalRecord::has_minigame()
{
    int offer = offered_minigame();

    return offer != 0;
}

/* The mood minigame's bonus (minigame_exit_progress) when it was this animal's, else 0: added
 * to its product's quality and size (product_quality, product_size). */
int AnimalRecord::minigame_bonus()
{
    int value = 0;

    if (has_minigame_result())
        value = minigame_exit_progress;
    return value;
}

/* Feeding outdoors (on a map load, map_changed, and at the night update): after 4 or more hours
 * outdoors today a chick or chicken counts as fed, and any other farm animal eats its grass patch
 * (eat). */
void AnimalRecord::outdoor_feed()
{
    Clock time;
    bool active = false;

    if (is_outdoors()) {
        time = outdoor_time;
        if (time.hour >= ANIMAL_OUTDOOR_FEED_HOURS)
            active = true;
    }
    if (!active)
        return;

    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        set_mark(ANIMAL_MARK_FED);
        return;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        if (!can_eat())
            return;
        eat();
        return;
    }
}

/* Where the animal's food is, or false when it has none: its grass patch on the Ranch, else its
 * feeder. In a birthing pen, and on a Ranch cell without an object, the answer is true but
 * `position` is not written. */
bool AnimalRecord::food_position_get(VecFx32 *position)
{
    bool result = false;

    if (has_food()) {
        if (map_id == MAP_RANCH_AREA) {
            GroundCell *records = GameState::instance()->ranch_cells_get();
            int index = food_id;

            if (index == 0xffff)
                index = -1;
            {
                GroundObject *object = records[index].object;
                if (object != 0) {
                    VecFx32 *pos = object->pos();

                    position->x = pos->x;
                    position->y = 0;
                    position->z = pos->z;
                }
            }
        } else {
            int index = food_id;

            if (index == 0xffff)
                index = -1;
            if (!is_birthing_pen_stat(index)) {
                switch (index) {
                case STAT_COOP_FEEDER_0:
                    position->x = -31;
                    position->z = -55;
                    break;
                case STAT_COOP_FEEDER_1:
                    position->x = 94;
                    position->z = -55;
                    break;
                case STAT_COOP_FEEDER_2:
                    position->x = -156;
                    position->z = -55;
                    break;
                case STAT_COOP_FEEDER_3:
                    position->x = 219;
                    position->z = -55;
                    break;
                case STAT_COOP_FEEDER_4:
                    position->x = -156;
                    position->z = -180;
                    break;
                case STAT_COOP_FEEDER_5:
                    position->x = -31;
                    position->z = -180;
                    break;
                case STAT_COOP_FEEDER_6:
                    position->x = 94;
                    position->z = -180;
                    break;
                case STAT_COOP_FEEDER_7:
                    position->x = 219;
                    position->z = -180;
                    break;
                case STAT_COOP_FEEDER_8:
                    position->x = -156;
                    position->z = -305;
                    break;
                case STAT_COOP_FEEDER_9:
                    position->x = -31;
                    position->z = -305;
                    break;
                case STAT_COOP_FEEDER_10:
                    position->x = 94;
                    position->z = -305;
                    break;
                case STAT_COOP_FEEDER_11:
                    position->x = 219;
                    position->z = -305;
                    break;
                case STAT_BARN_FEEDER_0:
                    position->x = -124;
                    position->z = 70;
                    break;
                case STAT_BARN_FEEDER_1:
                    position->x = 125;
                    position->z = 70;
                    break;
                case STAT_BARN_FEEDER_2:
                    position->x = -124;
                    position->z = -120;
                    break;
                case STAT_BARN_FEEDER_3:
                    position->x = 125;
                    position->z = -120;
                    break;
                case STAT_BARN_FEEDER_4:
                    position->x = 375;
                    position->z = 70;
                    break;
                case STAT_BARN_FEEDER_5:
                    position->x = 375;
                    position->z = -120;
                    break;
                case STAT_BARN_FEEDER_6:
                    position->x = 625;
                    position->z = 70;
                    break;
                case STAT_BARN_FEEDER_7:
                    position->x = 625;
                    position->z = -120;
                    break;
                case STAT_BARN_FEEDER_8:
                    position->x = -124;
                    position->z = -310;
                    break;
                case STAT_BARN_FEEDER_9:
                    position->x = 125;
                    position->z = -310;
                    break;
                case STAT_BARN_FEEDER_10:
                    position->x = 375;
                    position->z = -310;
                    break;
                case STAT_BARN_FEEDER_11:
                    position->x = 625;
                    position->z = -310;
                    break;
                case STAT_PET_FEEDER_0:
                    position->x = -63;
                    position->z = -120;
                    break;
                case STAT_PET_FEEDER_1:
                    position->x = 95;
                    position->z = -120;
                    break;
                default: /* z is left as it was */
                    position->x = 0;
                    position->y = 0;
                    break;
                }

                position->x = FX32_CONST(position->x) / 10;
                position->y = 0;
                position->z = FX32_CONST(position->z) / 10;
            }
        }
        result = true;
    }
    return result;
}

/* Eat the assigned food (food_id, given by food_assign): on the Ranch (not the dog or the horse)
 * the grass patch, a ground cell index, is cut back to the grass crop's first stage; anywhere else
 * the feeder's stat (a feeder slot) is emptied. Either way the animal is fed
 * (marks[ANIMAL_MARK_FED]) and its food slot cleared. */
void AnimalRecord::eat()
{
    if (!can_eat())
        return;

    if (map_id == MAP_RANCH_AREA && type != ANIMAL_DOG && type != ANIMAL_HORSE) {
        GroundCell *records = GameState::instance()->ranch_cells_get();
        int index = food_id;
        FieldScene *scene = AnimalManager::instance()->scene;
        Ground *ground = scene->ground;
        int stage;
        ItemStack stack;

        if (index == 0xffff)
            index = -1;
        if (ground != 0) {
            /* BUG: food_id is a cell of the Ranch, but item_take works on the map the player is
             * on. When the player enters the greenhouse and an animal that has been out for four
             * hours eats, the ripe crop on the greenhouse cell of the same number is picked, too,
             * and is lost. */
            ground->take_requested = true;
            ground->item_take(index, &stack);
        }
        stage = crop_type_regrow_stage(CROP_GRASS);
        /* BUG: nothing asks whether grass is still there. If the player has cut and hoed the patch
         * since the animal was given it, and has put a stone, a branch or a piece of lumber there,
         * these bits belong to that object's rock.origin, which becomes 16. Each hit on it then
         * goes to the cell 16 before it (Ground::break_hit), whatever lies there. */
        records[index].stage = stage;
    } else {
        int index = food_id;

        if (index == 0xffff)
            index = -1;
        GameState::instance()->stat_set(index, 0);
    }
    clear_food_id();
    set_mark(ANIMAL_MARK_FED);
}

/* Whether the animal has a food slot. */
bool AnimalRecord::has_food()
{
    int id = food_id;

    if (id == 0xffff)
        id = -1;
    return id >= 0;
}

/* Whether the animal has a food slot and has not been fed today (marks[ANIMAL_MARK_FED]). */
bool AnimalRecord::can_eat()
{
    if (has_food()) {
        if (marks[ANIMAL_MARK_FED] == 0)
            return true;
    }
    return false;
}

/* One more day on counter `index` (set_counter clamps it). */
void AnimalRecord::increment_counter(int index)
{
    set_counter(index, counters[index] + 1);
}

/* The record's name: `text` is the script's string, passed as the word the script has it in. */
void AnimalRecord::set_name(int text)
{
    name[0] = 0;
    strcpy(name, (const char *)text);
}

void AnimalRecord::set_type(int value)
{
    type = value;
}

/* The map the animal is on; marks[ANIMAL_MARK_NEEDS_POSITION] is set with it. */
void AnimalRecord::set_map_id(int value)
{
    map_id = value;
    set_mark(ANIMAL_MARK_NEEDS_POSITION);
}

void AnimalRecord::set_pos_x(int x)
{
    pos_x = x;
}

void AnimalRecord::set_pos_z(int z)
{
    pos_z = z;
}

/* award_level, clamped to 0..5. */
void AnimalRecord::set_award_level(int value)
{
    award_level = MIN(MAX(value, 0), ANIMAL_AWARD_LEVEL_MAX);
}

/* The date the animal came to the ranch (its birthday on SubAnimal). */
void AnimalRecord::set_birth_date(GameDate date)
{
    birth_date.year = date.year;
    birth_date.season = date.season;
    birth_date.day = date.day;
    birth_date.weekday = date.weekday;
}

/* Set the friendship points. */
void AnimalRecord::set_friendship(int friendship)
{
    set_friendship_x10(friendship * 10);
}

/* Set the friendship in tenths of a point, clamped to 0..10000. */
void AnimalRecord::set_friendship_x10(int value)
{
    friendship_x10 = MIN(MAX(value, 0), ANIMAL_FRIENDSHIP_X10_MAX);
}

void AnimalRecord::set_stress(int value)
{
    /* Dogs use the stress byte to store their mine floor. */
    if (type == ANIMAL_DOG)
        return;

    switch (type) {
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        value = 0;
        break;
    }

    /* A sick animal's stress is frozen: no night, storm or tool change applies until reset_status
     * (the medicine) cures it. */
    if (is_sick())
        return;

    stress = MIN(MAX(value, 0), ANIMAL_STRESS_MAX);
    AnimalCondition new_condition = stress < ANIMAL_STRESSED_MIN ? ANIMAL_HEALTHY : ANIMAL_STRESSED;
    set_condition(new_condition);
}

/* The dog keeps the mine floor it is on where the other animals keep their stress. */
void AnimalRecord::set_dog_mine_floor(int floor)
{
    if (type == ANIMAL_DOG)
        stress = floor;
}

/* Sets the AnimalCondition (the dog and the horse are always healthy); a sick animal's stress goes
 * to its limit. */
void AnimalRecord::set_condition(int new_condition)
{
    switch (type) {
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        new_condition = ANIMAL_HEALTHY;
        break;
    }
    /* condition is not ANIMAL_SICK yet, so set_stress stores 100 and calls back here with
     * ANIMAL_STRESSED (clearing the sick days) before the store below makes it ANIMAL_SICK. */
    if (new_condition == ANIMAL_SICK)
        set_stress(ANIMAL_STRESS_MAX);
    else
        set_counter(ANIMAL_COUNTER_SICK_DAYS, 0);
    condition = new_condition;
}

void AnimalRecord::set_minigame(char value)
{
    minigame = value;
}

/* The food slot the animal goes to; a negative one is none. */
void AnimalRecord::set_food_id(int value)
{
    food_id = value >= 0 ? (unsigned short)value : 0xffff;
}

/* In rain or snow, an animal outdoors this many hours starts to lose friendship (set_outdoor_time):
 * RAIN_FRIENDSHIP_X10_LOSS_FIRST in that hour, then RAIN_FRIENDSHIP_X10_LOSS_HOURLY each hour
 * after. */
#define RAIN_FRIENDSHIP_LOSS_HOURS 4
#define RAIN_FRIENDSHIP_X10_LOSS_FIRST 20
#define RAIN_FRIENDSHIP_X10_LOSS_HOURLY 10

/* Store the animal's hh:mm outdoors today and charge the whole hours just added at today's
 * weather (animal_weather_store): sunny +2 friendship_x10 / -2 stress an hour, cloudy +1/-1, rain
 * or snow +1 stress an hour and from the fourth hour -20 then -10 friendship_x10 an hour. Pregnant
 * animals in their pen are skipped. */
void AnimalRecord::set_outdoor_time(Clock time)
{
    int weather;
    int hours;
    int friendship_x10_change;
    int stress_change;
    int first_loss;
    int hourly_loss;

    if (is_pregnant(1))
        return;
    hours = time.hour - outdoor_time.hour;
    outdoor_time.hm = time.hm;
    if (hours <= 0)
        return;
    friendship_x10_change = 0;
    stress_change = 0;
    /* Typhoon and blizzard hours change nothing here: a storm's cost is storm_check's night
     * mark. */
    weather = animal_weather;
    switch (weather) {
    case WEATHER_SUNNY:
    case WEATHER_CLEAR:
        friendship_x10_change = hours * ANIMAL_SUNNY_HOUR_FRIENDSHIP_X10;
        stress_change = -friendship_x10_change;
        break;
    case WEATHER_CLOUDY:
        friendship_x10_change = hours;
        stress_change = -hours;
        break;
    case WEATHER_RAIN:
    case WEATHER_DRIZZLE:
    case WEATHER_SNOW:
        if (time.hour == RAIN_FRIENDSHIP_LOSS_HOURS)
            friendship_x10_change = -RAIN_FRIENDSHIP_X10_LOSS_FIRST;
        else if (time.hour > RAIN_FRIENDSHIP_LOSS_HOURS) {
            if (time.hour - hours >= RAIN_FRIENDSHIP_LOSS_HOURS) {
                friendship_x10_change =
                    hours * (friendship_x10_change - RAIN_FRIENDSHIP_X10_LOSS_HOURLY) +
                    friendship_x10_change;
            } else {
                first_loss = friendship_x10_change - RAIN_FRIENDSHIP_X10_LOSS_FIRST;
                hourly_loss = friendship_x10_change - RAIN_FRIENDSHIP_X10_LOSS_HOURLY;
                friendship_x10_change = first_loss;
                friendship_x10_change += (time.hour - RAIN_FRIENDSHIP_LOSS_HOURS) * hourly_loss;
            }
        }
        stress_change = hours;
        break;
    }
    set_friendship_x10(friendship_x10_change + friendship_x10);
    add_stress(stress_change);
}

/* A pregnant animal's birthing-pen slot, kept in the hour of its outdoor time (0xFF = none). */
void AnimalRecord::set_pen_index(int pen)
{
    if (!is_pregnant(1))
        return;
    outdoor_time.hour = pen >= 0 ? (unsigned char)pen : 0xff;
}

/* Counter `index`, clamped to 0..animal_counter_limits[index]. */
void AnimalRecord::set_counter(int index, int value)
{
    counters[index] = MIN(MAX(value, 0), animal_counter_limits[index]);
}

void AnimalRecord::set_mark(int index)
{
    marks[index] = 1;
}

void AnimalRecord::clear_mark(int index)
{
    marks[index] = 0;
}

/* Places the animals on `map`, and every pregnant one in its pen, when the map loads. */
void animals_place(MapId map)
{
    unsigned int i;
    AnimalRecord *record;

    spawn_position_deck.select_map(map);
    birthing_pen_deck.select_map(map);
    spawn_position_deck.rebuild();
    birthing_pen_deck.rebuild();
    spawn_position_deck.rewind();
    birthing_pen_deck.rewind_pens();

    record = GameState::instance()->animals;
    for (i = 0; i < ANIMAL_RECORD_COUNT; i++, record++) {
        if (record->is_on_map(map) || record->is_pregnant(1))
            record->spawn_position_take();
    }
}

/* Deals the food decks out to the animals, in a random order. */
void animals_food_assign(void)
{
    ranch_grass_deck.rebuild();
    barn_feeder_deck.rebuild();
    coop_feeder_deck.rebuild();
    pet_bin_deck.rebuild();
    ranch_grass_deck.rewind();
    barn_feeder_deck.rewind();
    coop_feeder_deck.rewind();
    pet_bin_deck.rewind();

    GameState *game_state = GameState::instance();
    u32 order[ANIMAL_RECORD_COUNT];
    for (u32 i = 0; i < ANIMAL_RECORD_COUNT; i++)
        order[i] = i;
    for (u32 i = 0; i < SHUFFLE_SWAPS; i++)
        swap(order[rand_range(0, ANIMAL_RECORD_COUNT - 1)],
             order[rand_range(0, ANIMAL_RECORD_COUNT - 1)]);
    for (u32 i = 0; i < ANIMAL_RECORD_COUNT; i++) {
        AnimalRecord *animal = &game_state->animals[order[i]];
        if (animal->is_on_map(MAP_NONE))
            animal->food_assign();
    }
}

/* Whether the last minigame was this animal's and left a result (also called without a record). */
bool AnimalRecord::has_minigame_result()
{
    if (this != 0 && g_minigame_animal == this && minigame_exit_progress != -1)
        return true;
    return false;
}

/* Whether an animal's minigame is on (active_minigame); the field's input handlers do nothing while
 * it is. */
bool is_minigame_active(void)
{
    return active_minigame != 0;
}

/* The active minigame's event, EVENT_NONE without one. */
EventId minigame_event_get(void)
{
    int minigame = active_minigame;
    EventId event = EVENT_NONE;

    switch (minigame) {
    case ANIMAL_MINIGAME_PETTING:
        event = EVENT_PETTING;
        break;
    case ANIMAL_MINIGAME_MILKING:
        event = EVENT_MILK;
        break;
    case ANIMAL_MINIGAME_SHEARING:
        event = EVENT_SHEAR;
        break;
    }
    return event;
}

/* No minigame is active any more. */
void active_minigame_clear(void)
{
    g_minigame_animal = 0;
    active_minigame = 0;
    nadenade_animal_type = -1;
    minigame_exit_progress = -1;
    animal_tool_sweep = 0;
}

/* Remember today's weather for the hourly outdoor charge (AnimalRecord::set_outdoor_time). */
void animal_weather_store(void)
{
    animal_weather = weather_get(0);
}

/* The ground a building takes on the Ranch, by the game stat of the building work. */
struct BuildingSite {
    int stat;
    const RegionBox &box;
};

/* Moves the animals standing where the building work just done has put a building to the site's
 * bottom edge. */
void animals_leave_building_site(int building_stat)
{
    BuildingSite sites[] = {
        {STAT_COOP_SIZE,
         RegionBox(FX32_CONST(-8), FX32_CONST(-90), FX32_CONST(50), FX32_CONST(-54))},
        {STAT_BARN_SIZE,
         RegionBox(FX32_CONST(60), FX32_CONST(-90), FX32_CONST(125), FX32_CONST(-54))},
        {STAT_GREENHOUSE_ENLARGED,
         RegionBox(FX32_CONST(134), FX32_CONST(-52), FX32_CONST(166), FX32_CONST(-4))},
        {STAT_MAKER_SHED_ENLARGED,
         RegionBox(FX32_CONST(134), FX32_CONST(28), FX32_CONST(165), FX32_CONST(66))},
        {STAT_HOUSE_SIZE,
         RegionBox(FX32_CONST(79), FX32_CONST(85), FX32_CONST(127), FX32_CONST(120))},
        {STAT_STABLE_DISPENSER_STAGE,
         RegionBox(FX32_CONST(-27), FX32_CONST(93), FX32_CONST(-14), FX32_CONST(113))},
        {STAT_SUPPLY_SHED_ENLARGED,
         RegionBox(FX32_CONST(-88), FX32_CONST(84), FX32_CONST(-62), FX32_CONST(115))},
    };
    GameState *game = GameState::s_instance;
    BuildingSite *end = sites + ARRAY_COUNT(sites);

    for (BuildingSite *site = sites; site != end; site++) {
        if (site->stat == building_stat) {
            unsigned int j = 0;
            AnimalRecord *animal = game->animals;
            for (; j < ANIMAL_RECORD_COUNT; j++, animal++) {
                if (animal->is_on_map(MAP_RANCH_AREA)) {
                    s32 z = animal->pos_z;
                    s32 x = animal->pos_x;
                    const RegionBox &box = site->box;
                    if (box.left < x && x < box.right && box.top < z && z < box.bottom)
                        animal->set_pos_z(box.bottom);
                }
            }
            return;
        }
    }
}

bool is_birthing_pen_taken(int id)
{
    return birthing_pen_deck.pen_taken(id);
}

/* Whether the birthing pen of a game stat (STAT_BIRTHING_PEN_0 ..) is taken. */
bool is_birthing_pen_stat_taken(int stat_id)
{
    return is_birthing_pen_taken(birthing_pen_index(stat_id));
}

/* Move an animal in a ranch building to the map of the building's present size. */
void AnimalRecord::follow_building_upgrade()
{
    int barns[] = {MAP_BARN_SMALL_ROOM, MAP_BARN_MEDIUM_ROOM, MAP_BARN_XL_ROOM};
    int coops[] = {MAP_COOP_SMALL_ROOM, MAP_COOP_MEDIUM_ROOM, MAP_COOP_XL_ROOM};
    int houses[] = {MAP_MY01_ROOM, MAP_MY02_ROOM, MAP_MY03_ROOM, MAP_MY04_ROOM};
    int maker_sheds[] = {MAP_MAKER_SHED_SMALL_ROOM, MAP_MAKER_SHED_XL_ROOM};
    int greenhouses[] = {MAP_GREENHOUSE_SMALL_ROOM, MAP_GREENHOUSE_XL_ROOM};
    int *table = 0;
    int size_stat = -1;
    int room;

    switch (map_id) {
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
        table = barns;
        size_stat = STAT_BARN_SIZE;
        break;
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
        table = coops;
        size_stat = STAT_COOP_SIZE;
        break;
    case MAP_MY01_ROOM:
    case MAP_MY02_ROOM:
    case MAP_MY03_ROOM:
    case MAP_MY04_ROOM:
        table = houses;
        size_stat = STAT_HOUSE_SIZE;
        break;
    case MAP_MAKER_SHED_SMALL_ROOM:
    case MAP_MAKER_SHED_XL_ROOM:
        table = maker_sheds;
        size_stat = STAT_MAKER_SHED_ENLARGED;
        break;
    case MAP_GREENHOUSE_SMALL_ROOM:
    case MAP_GREENHOUSE_XL_ROOM:
        table = greenhouses;
        size_stat = STAT_GREENHOUSE_ENLARGED;
        break;
    }
    if (table == 0 || size_stat == -1)
        return;
    room = table[GameState::instance()->stat_get(size_stat)];
    if (room != map_id)
        set_map_id(room);
}

/* Puts the animal at its next spawn position, or in its birthing pen. */
void AnimalRecord::spawn_position_take()
{
    const AnimalPosition *position;

    if (marks[ANIMAL_MARK_NEEDS_POSITION] == 0)
        return;
    if (!is_pregnant(1)) {
        position = spawn_position_deck.current();
        spawn_position_deck.next();
    } else {
        int pen;

        pen = pen_index();
        if (pen < 0) {
            birthing_pen_deck.find_free();
            birthing_pen_deck.take_pen();
            position = birthing_pen_deck.current();
            set_pen_index(birthing_pen_deck.pen_index());
        } else {
            position = &birthing_pen_deck.at(pen);
        }
    }
    if (position != 0) {
        set_pos_x(position->x);
        set_pos_z(position->z);
    }
    clear_mark(ANIMAL_MARK_NEEDS_POSITION);
}

/* Gives the animal its food, the next id of the deck its type and map take. */
void AnimalRecord::food_assign()
{
    int kind;

    clear_food_id();
    if (marks[ANIMAL_MARK_FED] != 0)
        return;

    switch (type) {
    /* Before the map switch: the dog and the horse eat from the Stable's pet bins wherever they
     * are, on the Ranch or in the mine too. */
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        set_feeder(*pet_bin_deck.current());
        pet_bin_deck.next();
        return;
    }

    kind = type;
    switch (map_id) {
    case MAP_RANCH_AREA:
        switch (kind) {
        case ANIMAL_CALF:
        case ANIMAL_COW:
        case ANIMAL_COW_PREGNANT:
        case ANIMAL_LAMB:
        case ANIMAL_SHEEP:
        case ANIMAL_SHEEP_NAKED:
        case ANIMAL_SHEEP_PREGNANT:
            set_grass_patch(*ranch_grass_deck.current());
            ranch_grass_deck.next();
            return;
        }
        break;
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
        if (!is_pregnant(1)) {
            set_feeder(*barn_feeder_deck.current());
            barn_feeder_deck.next();
            return;
        } else {
            int index;
            int id = -1;

            index = pen_index();
            if (index >= 0) {
                id = birthing_pen_stat_id(index);
                if (GameState::instance()->stat_get(id) == 0)
                    id = -1;
            }
            set_feeder(id);
        }
        return;
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
        set_feeder(*coop_feeder_deck.current());
        coop_feeder_deck.next();
        return;
    }
}

/* Store a feeder's game-stat id (a barn / coop feeder or pet bin from its deck, a pen slot's stat)
 * or -1, none. */
void AnimalRecord::set_feeder(int value)
{
    set_food_id(value == -1 ? -1 : value); /* the test changes nothing: -1 stays -1 */
}

/* The grass patch it goes to: a Ranch ground cell, anything outside is none. */
void AnimalRecord::set_grass_patch(int value)
{
    if ((unsigned int)value >= RANCH_CELL_COUNT)
        value = -1;
    set_food_id(value);
}

/* No food to go to. */
void AnimalRecord::clear_food_id()
{
    set_food_id(-1);
}

/* True for the four birthing pens' game-stat ids (STAT_BIRTHING_PEN_0 .. + 3). */
bool AnimalRecord::is_birthing_pen_stat(int value)
{
    bool result = false;
    switch (value) {
    case STAT_BIRTHING_PEN_0:
    case STAT_BIRTHING_PEN_1:
    case STAT_BIRTHING_PEN_2:
    case STAT_BIRTHING_PEN_3:
        result = true;
        break;
    }
    return result;
}

/* Whether counter `index` reached its limit (animal_counter_limits). */
bool AnimalRecord::counter_is_full(AnimalCounter index)
{
    return counters[index] >= animal_counter_limits[index];
}

/* An animal that is not on the Ranch or in a ranch building goes back to the
 * Ranch; the dog and the horse on the Ranch are put there again. */
void AnimalRecord::return_to_ranch()
{
    int map = map_id;
    bool move = true;

    switch (map) {
    case MAP_RANCH_AREA:
        if (type == ANIMAL_DOG || type == ANIMAL_HORSE) {
            move = true;
            break;
        }
        /* fallthrough */
    case MAP_MY01_ROOM:
    case MAP_MY02_ROOM:
    case MAP_MY03_ROOM:
    case MAP_MY04_ROOM:
    case MAP_STABLE_ROOM:
    case MAP_BARN_SMALL_ROOM:
    case MAP_BARN_MEDIUM_ROOM:
    case MAP_BARN_XL_ROOM:
    case MAP_COOP_SMALL_ROOM:
    case MAP_COOP_MEDIUM_ROOM:
    case MAP_COOP_XL_ROOM:
    case MAP_MAKER_SHED_SMALL_ROOM:
    case MAP_MAKER_SHED_XL_ROOM:
    case MAP_GREENHOUSE_SMALL_ROOM:
    case MAP_GREENHOUSE_XL_ROOM:
        move = false;
        break;
    }
    if (!move)
        return;
    set_map_id(MAP_RANCH_AREA);
}

/* The night's day counters: one more fed day (growth) when fed, one more untended day
 * when not talked to, picked up, played with or brushed (else it restarts), one more sick
 * day, and one more pregnancy day for a pregnant animal that is not sick, or wool day for a sheared
 * sheep.
 *
 * marks[ANIMAL_MARK_TENDED] is tested twice; the second test changes nothing. */
void AnimalRecord::day_counters_advance()
{
    if (marks[ANIMAL_MARK_FED] != 0)
        increment_counter(ANIMAL_COUNTER_FED_DAYS);
    if (marks[ANIMAL_MARK_TALKED] == 0 && marks[ANIMAL_MARK_TENDED] == 0 &&
        marks[ANIMAL_MARK_MINIGAME] == 0 && marks[ANIMAL_MARK_BRUSHED] == 0 &&
        marks[ANIMAL_MARK_TENDED] == 0)
        increment_counter(ANIMAL_COUNTER_UNTENDED_DAYS);
    else
        set_counter(ANIMAL_COUNTER_UNTENDED_DAYS, 0);
    if (is_sick())
        increment_counter(ANIMAL_COUNTER_SICK_DAYS);
    if (is_pregnant(0)) {
        if (!is_sick())
            increment_counter(ANIMAL_COUNTER_WAIT_DAYS);
    }
    if (type == ANIMAL_SHEEP_NAKED)
        increment_counter(ANIMAL_COUNTER_WAIT_DAYS);
}

/* A young animal grows up once its fed days (ANIMAL_COUNTER_FED_DAYS) reach the adult type's
 * threshold: a chick into a chicken, a calf into a cow, a lamb into a sheep. */
void AnimalRecord::grow_up()
{
    int adult_type = -1;
    int fed_days;

    switch (type) {
    case ANIMAL_CHICK:
        adult_type = ANIMAL_CHICKEN;
        break;
    case ANIMAL_CALF:
        adult_type = ANIMAL_COW;
        break;
    case ANIMAL_LAMB:
        adult_type = ANIMAL_SHEEP;
        break;
    }
    if (adult_type == -1)
        return;
    fed_days = counters[ANIMAL_COUNTER_FED_DAYS];
    if (fed_days < animal_growth_days(adult_type))
        return;
    set_type(adult_type);
}

/* A cow or sheep whose pregnant flag (marks[ANIMAL_MARK_PREGNANT]) is set becomes the pregnant type
 * and moves to the barn with no birthing pen yet. */
void AnimalRecord::become_pregnant()
{
    int pregnant_type = -1;

    switch (type) {
    case ANIMAL_COW:
        pregnant_type = ANIMAL_COW_PREGNANT;
        break;
    case ANIMAL_SHEEP:
        pregnant_type = ANIMAL_SHEEP_PREGNANT;
        break;
    }
    if (pregnant_type == -1)
        return;
    if (!is_pregnant(0))
        return;
    set_type(pregnant_type);
    set_map_id(MAP_BARN_SMALL_ROOM);
    set_pen_index(-1);
}

/* A sheared sheep (no product, counts wool days) is a sheep again after three
 * days. */
void AnimalRecord::regrow_wool()
{
    if (type != ANIMAL_SHEEP_NAKED)
        return;
    int days = counters[ANIMAL_COUNTER_WAIT_DAYS];
    if (days < ANIMAL_WOOL_REGROW_NIGHTS)
        return;
    set_type(ANIMAL_SHEEP);
    set_counter(ANIMAL_COUNTER_WAIT_DAYS, 0);
}

/* The night's friendship points: fed (marks[ANIMAL_MARK_FED]) +1, unfed -5, left out in a storm
 * (marks[ANIMAL_MARK_LEFT_IN_STORM]) -10, two days untended (ANIMAL_COUNTER_UNTENDED_DAYS full)
 * -2. */
void AnimalRecord::night_friendship_update()
{
    add_friendship(marks[ANIMAL_MARK_FED] ? 1 : -5);
    if (marks[ANIMAL_MARK_LEFT_IN_STORM] != 0)
        add_friendship(-10);
    if (counter_is_full(ANIMAL_COUNTER_UNTENDED_DAYS))
        add_friendship(-2);
}

/* The night's stress: unfed +20, left out in a storm +30, two days untended +5. */
void AnimalRecord::night_stress_update()
{
    if (marks[ANIMAL_MARK_FED] == 0)
        add_stress(20);
    if (marks[ANIMAL_MARK_LEFT_IN_STORM] != 0)
        add_stress(30);
    if (counter_is_full(ANIMAL_COUNTER_UNTENDED_DAYS))
        add_stress(5);
}

/* The night's sickness roll: stress 50-59 10%, 60-69 20%, 70-79 40%, 80-89 60%, 90-99 80%, 100 10%
 * (the dog counts as 0); a hit makes the animal sick. */
void AnimalRecord::sickness_roll()
{
    int chance = (type == ANIMAL_DOG) ? 0 : stress;

    if (chance < ANIMAL_STRESSED_MIN)
        chance = 0;
    else if (chance >= ANIMAL_STRESSED_MIN && chance < STRESS_60S)
        chance = SICK_CHANCE_STRESS_50S;
    else if (chance >= STRESS_60S && chance < STRESS_70S)
        chance = SICK_CHANCE_STRESS_60S;
    else if (chance >= STRESS_70S && chance < STRESS_80S)
        chance = SICK_CHANCE_STRESS_70S;
    else if (chance >= STRESS_80S && chance < STRESS_90S)
        chance = SICK_CHANCE_STRESS_80S;
    else if (chance >= STRESS_90S && chance < ANIMAL_STRESS_MAX)
        chance = SICK_CHANCE_STRESS_90S;
    /* Stress at exactly ANIMAL_STRESS_MAX lands here: 10%, below the 80% of stress 90-99, so an
     * animal at the cap falls ill less often than one just under it. */
    else
        chance = SICK_CHANCE_STRESS_MAX;
    if (!rand_percent(chance))
        return;
    set_condition(ANIMAL_SICK);
}

/* The night rolls' table rows (illness_death_roll, old_age_roll). */
enum AnimalRollRow { ROLL_ROW_CHICKEN, ROLL_ROW_SHEEP, ROLL_ROW_COW, ROLL_ROW_COUNT };

#define OLD_AGE_ROLLS 3 /* old_age_roll's day thresholds per kind, each with its chance */

/* old_age_roll's day thresholds, a row per kind. */
struct OldAgeThresholds {
    int v[ROLL_ROW_COUNT][OLD_AGE_ROLLS];
};

/* The night's death-from-illness roll by days sick: a hit queues the animal's serial
 * in ANIMAL_GROUP_ILLNESS_DEATH (the morning's death event). */
void AnimalRecord::illness_death_roll()
{
    int days_sick = counters[ANIMAL_COUNTER_SICK_DAYS];

    if (days_sick <= 0)
        return;

    int table[ROLL_ROW_COUNT][ANIMAL_SICK_DAYS_MAX] = {
        /* ROLL_ROW_CHICKEN */ {5, 10, 25, 50, 80},
        /* ROLL_ROW_SHEEP */ {0, 5, 20, 40, 65},
        /* ROLL_ROW_COW */ {0, 5, 10, 30, 50},
    };
    int roll_row = -1;
    int chance;

    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        roll_row = ROLL_ROW_CHICKEN;
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        roll_row = ROLL_ROW_COW;
        break;
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        roll_row = ROLL_ROW_SHEEP;
        break;
    }
    if (roll_row == -1)
        return;
    chance = table[roll_row][days_sick - 1];
    if (!rand_percent(chance))
        return;
    GameState::instance()->animal_event_groups[ANIMAL_GROUP_ILLNESS_DEATH].slot_alloc(serial);
}

/* The night's old-age roll for adults: days since the animal arrived (birth_date) against three
 * thresholds per kind (80/20/5%); a hit queues the serial in ANIMAL_GROUP_OLD_AGE. */
void AnimalRecord::old_age_roll()
{
    OldAgeThresholds thresholds = {{
        /* ROLL_ROW_CHICKEN */ {481, 421, 361},
        /* ROLL_ROW_SHEEP */ {601, 541, 481},
        /* ROLL_ROW_COW */ {721, 661, 601},
    }};
    int chances[OLD_AGE_ROLLS] = {80, 20, 5}; /* percent */
    GameDate arrived;
    GameDate today;
    int roll_row = -1;
    int days;
    unsigned int i;
    int *row;

    switch (type) {
    case ANIMAL_CHICKEN:
        roll_row = ROLL_ROW_CHICKEN;
        break;
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        roll_row = ROLL_ROW_COW;
        break;
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        roll_row = ROLL_ROW_SHEEP;
        break;
    }
    if (roll_row == -1)
        return;

    arrived = birth_date;
    game_date_get(&today);
    days = game_date_day_difference(&arrived, &today);
    row = thresholds.v[roll_row];
    /* A missed roll falls through to the next band, so the chances stack: 5% a night past the
     * youngest threshold, 24% past the middle one, 84.8% past the oldest. */
    for (i = 0; i < OLD_AGE_ROLLS; i++) {
        if (days < row[i])
            continue;
        if (!rand_percent(chances[i]))
            continue;
        GameState::instance()->animal_event_groups[ANIMAL_GROUP_OLD_AGE].slot_alloc(serial);
        return;
    }
}

/* A pregnant cow whose pregnancy count has reached 21 nights, or a pregnant sheep
 * at 16, queues its serial in ANIMAL_GROUP_BIRTH for the morning's birth event. */
void AnimalRecord::birth_due_check()
{
    int type = this->type;
    int threshold = 0x7FFFFFFF;
    switch (type) {
    case ANIMAL_COW_PREGNANT:
        threshold = 21;
        break;
    case ANIMAL_SHEEP_PREGNANT:
        threshold = 16;
        break;
    }
    if (counters[ANIMAL_COUNTER_WAIT_DAYS] < threshold)
        return;
    GameState::instance()->animal_event_groups[ANIMAL_GROUP_BIRTH].slot_alloc(serial);
}

/* A chicken that is not sick lays an egg: GameState::egg_add puts it in a free egg record. */
void AnimalRecord::egg_lay()
{
    if (type != ANIMAL_CHICKEN)
        return;
    /* Neither feeding nor stress is checked: an unfed hen still lays; only sickness stops her. */
    if (is_sick())
        return;
    GameState::instance()->egg_add(this);
}

/* An adult cow or sheep has its product ready again (ANIMAL_MARK_PRODUCT_READY, cleared by milking
 * or shearing); every other type clears it. */
void AnimalRecord::update_product_ready()
{
    if (type == ANIMAL_COW || type == ANIMAL_SHEEP)
        set_mark(ANIMAL_MARK_PRODUCT_READY);
    else
        clear_mark(ANIMAL_MARK_PRODUCT_READY);
}

/* Rolls the minigame on offer, none for a sick or pregnant animal. A chick, a chicken, a calf, a
 * cow, a lamb, a sheep (sheared or not), the dog and the horse want to be petted 15% of the time;
 * then a cow offers the milking minigame at 15% and a sheep with its wool the shearing one at
 * 60%. */
void AnimalRecord::minigame_roll()
{
    char rolled = 0;

    if (!is_sick() && !is_pregnant(0)) {
        switch (type) {
        case ANIMAL_CHICK:
        case ANIMAL_CHICKEN:
        case ANIMAL_CALF:
        case ANIMAL_COW:
        case ANIMAL_LAMB:
        case ANIMAL_SHEEP:
        case ANIMAL_SHEEP_NAKED:
        case ANIMAL_DOG:
        case ANIMAL_HORSE:
            if (rand_percent(MINIGAME_PETTING_CHANCE))
                rolled = ANIMAL_MINIGAME_PETTING;
            break;
        }
        switch (type) {
        case ANIMAL_COW:
            if (rand_percent(MINIGAME_MILKING_CHANCE))
                rolled = ANIMAL_MINIGAME_MILKING;
            break;
        case ANIMAL_SHEEP:
            if (rand_percent(MINIGAME_SHEARING_CHANCE))
                rolled = ANIMAL_MINIGAME_SHEARING;
            break;
        }
    }
    set_minigame(rolled);
}

/* The new day clears the day's flags (fed, talked to, picked up / milked / sheared, mood minigame,
 * brushed, left out in a storm; marks[ANIMAL_MARK_TENDED] three times) and the outdoor hours. */
void AnimalRecord::clear_daily_marks()
{
    clear_mark(ANIMAL_MARK_FED);
    clear_mark(ANIMAL_MARK_TALKED);
    clear_mark(ANIMAL_MARK_TENDED);
    clear_mark(ANIMAL_MARK_MINIGAME);
    clear_mark(ANIMAL_MARK_BRUSHED);
    clear_mark(ANIMAL_MARK_LEFT_IN_STORM);
    clear_mark(ANIMAL_MARK_TENDED);
    clear_mark(ANIMAL_MARK_TENDED);
    {
        Clock pair = {0, 0};

        set_outdoor_time(pair);
    }
}

/* The night's meal: an animal with a patch or feeder that has not eaten yet eats it. */
void AnimalRecord::try_eat()
{
    if (!can_eat())
        return;
    eat();
}

/* Mark an animal left on an outdoor map the night before a typhoon or blizzard day
 * (marks[ANIMAL_MARK_LEFT_IN_STORM]: -10 friendship points, +30 stress at the next night
 * update). */
void AnimalRecord::storm_check()
{
    bool storm = false;
    bool outdoors = 0;
    /* The date has already changed, so this is the coming day's weather: an animal outdoors
     * tonight is marked for the storm day ahead, and the mark is charged at the next night
     * update. */
    int weather = weather_get(0);

    switch (weather) {
    case WEATHER_TYPHOON:
    case WEATHER_BLIZZARD:
        storm = true;
        break;
    }
    if (is_outdoors())
        outdoors = 1;
    if (storm && outdoors)
        set_mark(ANIMAL_MARK_LEFT_IN_STORM);
}

/* The growth counter's start value for an animal of type `type`: a grown animal's is the fed days
 * growing up takes. */
int animal_growth_days(int type)
{
    int threshold = 0;

    switch (type) {
    case ANIMAL_CHICK:
        break;
    case ANIMAL_CHICKEN:
        threshold = 8;
        break;
    case ANIMAL_CALF:
        break;
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        threshold = 18;
        break;
    case ANIMAL_LAMB:
        break;
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        threshold = 16;
        break;
    }
    return threshold;
}

/* An animal's home map by type: chickens the coop, cows and sheep the barn, the dog and the horse
 * the Stable, else the Ranch. */
MapId animal_home_map(int type)
{
    switch (type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        return MAP_COOP_SMALL_ROOM;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        return MAP_BARN_SMALL_ROOM;
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        return MAP_STABLE_ROOM;
    }
    return MAP_RANCH_AREA;
}

/* The mines' floor maps. */
bool is_mine_map(MapId map_id)
{
    bool mine = false;

    switch (map_id) {
    case MAP_MINEA_ROOM:
    case MAP_MINEB_ROOM:
    case MAP_MINEC_ROOM:
    case MAP_MINED_ROOM:
    case MAP_MINEE_ROOM:
        mine = true;
        break;
    }
    return mine;
}

/* The decks' template members (animal_decks.hpp). */
template <class T, int N> Deck<T, N>::Deck()
{
    cursor = entries.begin();
    count = 0;
    clear();
}

template <class T, int N> Deck<T, N>::~Deck()
{
}

template <class T, int N> void Deck<T, N>::push(const T &value)
{
    entries[count++] = value;
}

template <class T, int N> void Deck<T, N>::clear()
{
    count = 0;
}

template <class T, int N> void Deck<T, N>::rebuild()
{
    clear_entries();
    fill_entries();
    shuffle_entries();
}

template <class T, int N> void Deck<T, N>::rewind()
{
    cursor = entries.begin();
}

template <class T, int N> void Deck<T, N>::next()
{
    cursor++;
}

template <class T, int N> T *Deck<T, N>::current()
{
    return cursor;
}

/* Fills the free entries with value. */
template <class T, int N> void Deck<T, N>::pad(const T &value)
{
    for (u32 i = count; i < size(); i++)
        set(i, value);
}

template <class T, int N> void Deck<T, N>::shuffle()
{
    for (u32 i = 0; i < SHUFFLE_SWAPS; i++)
        swap(entries[rand_index()], entries[rand_index()]);
}

template <class T, int N> const T &Deck<T, N>::at(u32 i) const
{
    return entries[i];
}

template <class T, int N> void Deck<T, N>::set(u32 i, const T &value)
{
    entries[i] = value;
}

template <class T, int N> bool Deck<T, N>::has_room() const
{
    return count < entries.size();
}

template <class T, int N> u32 Deck<T, N>::rand_index() const
{
    return rand_range(0, count - 1);
}

template <class T, int N> u32 Deck<T, N>::size() const
{
    return N;
}

template <class T, int N> PositionDeck<T, N>::PositionDeck()
{
    current_map = -1;
    previous_map = -1;
}

template <class T, int N> PositionDeck<T, N>::~PositionDeck()
{
}

template <class T, int N> void PositionDeck<T, N>::fill_entries()
{
}

template <class T, int N> void PositionDeck<T, N>::select_map(int map)
{
    previous_map = current_map;
    current_map = map;
}

template <class T, int N> void PositionDeck<T, N>::clear_entries()
{
    this->clear();
}

template <class T, int N> void PositionDeck<T, N>::shuffle_entries()
{
}

template <class T, int N> void PositionDeck<T, N>::fill_from(const T *table, u32 count)
{
    for (u32 i = 0; i < count; i++)
        this->push(table[i]);
}

/* One random point in whole units inside box per entry. */
template <class T, int N> void PositionDeck<T, N>::fill_random(const RegionBox &box)
{
    s32 left = box.left;
    s32 top = box.top;
    s32 width = (box.right >> 12) - (left >> 12);
    s32 depth = (box.bottom >> 12) - (top >> 12);

    for (u32 i = 0; i < this->size(); i++) {
        s32 x = (rand_range(0, width) + (left >> 12)) << 12;
        s32 z = (rand_range(0, depth) + (top >> 12)) << 12;
        T point(x, z);
        T entry = point;
        this->push(entry);
    }
}

template <class T, int N> int PositionDeck<T, N>::current_map_get() const
{
    return current_map;
}

template <class T, int N> int PositionDeck<T, N>::previous_map_get() const
{
    return previous_map;
}

template <class T, int N> IdDeck<T, N>::IdDeck()
{
}

template <class T, int N> IdDeck<T, N>::~IdDeck()
{
}

template <class T, int N> void IdDeck<T, N>::fill_entries()
{
}

template <class T, int N> void IdDeck<T, N>::clear_entries()
{
    this->clear();
}

template <class T, int N> void IdDeck<T, N>::shuffle_entries()
{
    this->shuffle();
}

template <class T, int N> void IdDeck<T, N>::add(const T &id)
{
    if (this->has_room())
        this->push(id);
    else if (rand_percent(ID_DECK_REPLACE_CHANCE))
        this->set(this->rand_index(), id);
}

SpawnPositionDeck::SpawnPositionDeck()
{
}

SpawnPositionDeck::~SpawnPositionDeck()
{
}

/* The Ranch (current_map_get MAP_RANCH_AREA) scatters the entries in the rectangle of the map
 * before it; the Stable, the barn and the coop take a fixed table; the rest of the deck is (0,
 * 0). */
void SpawnPositionDeck::fill_entries()
{
    if (current_map_get() == MAP_RANCH_AREA) {
        const RegionBox *box = 0;

        switch (previous_map_get()) {
        case MAP_BARN_SMALL_ROOM:
        case MAP_BARN_MEDIUM_ROOM:
        case MAP_BARN_XL_ROOM:
            box = &ranch_spawn_box_from_barn;
            break;
        case MAP_STABLE_ROOM:
            box = &ranch_spawn_box_from_stable;
            break;
        default:
            box = &ranch_spawn_box;
            break;
        }
        if (box != 0)
            fill_random(*box);
    } else {
        const AnimalPosition *table = 0;
        u32 count = 0;

        switch (current_map_get()) {
        case MAP_BARN_SMALL_ROOM:
        case MAP_BARN_MEDIUM_ROOM:
        case MAP_BARN_XL_ROOM:
            table = barn_spawn_positions;
            count = BARN_PLACES;
            break;
        case MAP_COOP_SMALL_ROOM:
        case MAP_COOP_MEDIUM_ROOM:
        case MAP_COOP_XL_ROOM:
            table = coop_spawn_positions;
            count = COOP_PLACES;
            break;
        case MAP_STABLE_ROOM:
            table = stable_spawn_positions;
            count = STABLE_PLACES;
            break;
        }
        if (table != 0)
            fill_from(table, count);
    }
    pad(AnimalPosition());
}

void SpawnPositionDeck::shuffle_entries()
{
    shuffle();
}

BirthingPenDeck::BirthingPenDeck()
{
    pen = 0;
    clear_pens();
}

BirthingPenDeck::~BirthingPenDeck()
{
}

void BirthingPenDeck::rewind_pens()
{
    rewind();
    pen = 0;
}

/* Skips the taken pens. It doesn't stop when every pen is taken. */
void BirthingPenDeck::find_free()
{
    while (pens_taken[pen]) {
        next();
        pen++;
    }
}

int BirthingPenDeck::pen_index() const
{
    return pen;
}

bool &BirthingPenDeck::take_pen()
{
    bool &taken = pens_taken[pen];
    taken = true;
    return taken;
}

bool BirthingPenDeck::pen_taken(int pen) const
{
    return pens_taken[pen];
}

/* The pens' positions for the barn's size (STAT_BARN_SIZE), then the pens that are taken. */
void BirthingPenDeck::fill_entries()
{
    const AnimalPosition *positions;
    u32 count;

    if (GameState::instance()->stat_get(STAT_BARN_SIZE) < BARN_SIZE_XL) {
        positions = birthing_pen_positions;
        count = BIRTHING_PENS;
    } else {
        positions = birthing_pen_positions_xl;
        count = BIRTHING_PENS;
    }
    if (positions != 0)
        fill_from(positions, count);
    taken_pens_mark();
}

/* Marks the pens the pregnant animals already hold, on any map. */
void BirthingPenDeck::taken_pens_mark()
{
    GameState *game_state = GameState::instance();

    clear_pens();
    for (u32 i = 0; i < pens_taken.size(); i++) {
        u32 j = 0;
        AnimalRecord *animal = game_state->animals;
        for (; !pens_taken[i] && j < ANIMAL_RECORD_COUNT; animal++, j++) {
            if (animal->is_on_map(MAP_NONE) && animal->is_pregnant(1)) {
                int index;

                index = animal->pen_index();
                if (i == index)
                    pens_taken[i] = true;
            }
        }
    }
}

void BirthingPenDeck::clear_pens()
{
    for (u32 i = 0; i < pens_taken.size(); i++)
        pens_taken[i] = false;
}

RanchGrassDeck::RanchGrassDeck()
{
}

RanchGrassDeck::~RanchGrassDeck()
{
}

/* The Ranch's grass patches: the ground cells of the grass crop grown to its last stage, by
 * index; -1 for the rest. */
void RanchGrassDeck::fill_entries()
{
    static u32 none = (u32)-1;
    GroundCell *records = GameState::instance()->ranch_cells_get();
    u32 i;

    if (records != 0) {
        for (i = 0; i < RANCH_CELL_COUNT; i++) {
            if (records[i].type == CROP_GRASS) {
                if (crop_max_stage(CROP_GRASS) == records[i].stage)
                    add(i);
            }
        }
    }
    pad(none);
}

BarnFeederDeck::BarnFeederDeck()
{
}

BarnFeederDeck::~BarnFeederDeck()
{
}

/* The barn's filled feeders (STAT_BARN_FEEDER_0 to 11); -1 for the rest. */
void BarnFeederDeck::fill_entries()
{
    static int none = -1;
    int ids[BARN_PLACES] = {STAT_BARN_FEEDER_0, STAT_BARN_FEEDER_1,  STAT_BARN_FEEDER_2,
                            STAT_BARN_FEEDER_3, STAT_BARN_FEEDER_4,  STAT_BARN_FEEDER_5,
                            STAT_BARN_FEEDER_6, STAT_BARN_FEEDER_7,  STAT_BARN_FEEDER_8,
                            STAT_BARN_FEEDER_9, STAT_BARN_FEEDER_10, STAT_BARN_FEEDER_11};
    u32 i;

    for (i = 0; i < BARN_PLACES; i++) {
        if (GameState::instance()->stat_get(ids[i]) != 0)
            add(ids[i]);
    }
    pad(none);
}

CoopFeederDeck::CoopFeederDeck()
{
}

CoopFeederDeck::~CoopFeederDeck()
{
}

/* The coop's filled feeders (STAT_COOP_FEEDER_0..); -1 for the rest. */
void CoopFeederDeck::fill_entries()
{
    static int none = -1;
    StatIdTable ids = {{STAT_COOP_FEEDER_0, STAT_COOP_FEEDER_1, STAT_COOP_FEEDER_2,
                        STAT_COOP_FEEDER_3, STAT_COOP_FEEDER_4, STAT_COOP_FEEDER_5,
                        STAT_COOP_FEEDER_6, STAT_COOP_FEEDER_7, STAT_COOP_FEEDER_8,
                        STAT_COOP_FEEDER_9, STAT_COOP_FEEDER_10, STAT_COOP_FEEDER_11}};
    u32 i;

    for (i = 0; i < COOP_PLACES; i++) {
        if (GameState::instance()->stat_get(ids.id[i]) != 0)
            add(ids.id[i]);
    }
    pad(none);
}

PetBinDeck::PetBinDeck()
{
}

PetBinDeck::~PetBinDeck()
{
}

/* The filled pet bins (STAT_PET_FEEDER_0 / _1); -1 for the rest. */
void PetBinDeck::fill_entries()
{
    static int none = -1;
    int ids[STABLE_PLACES] = {STAT_PET_FEEDER_0, STAT_PET_FEEDER_1};
    u32 i;

    for (i = 0; i < STABLE_PLACES; i++) {
        if (GameState::instance()->stat_get(ids[i]) != 0)
            add(ids[i]);
    }
    pad(none);
}

/* One word, 0x17; no code reads it. */
static const s32 s_unk_020cd118[] = {0x17};

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216bd08;
