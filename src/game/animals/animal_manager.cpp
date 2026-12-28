/* animal_manager.cpp: the animals, eggs, critters and wild dog on the current map. The class is
 * AnimalManager (game/animals/animal_manager.hpp). */
#include "game/animals/animal_manager.hpp"

#include <nitro/fx/fx_vec.h>
#include <string.h>

#include "common/animal_types.hpp"
#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/map_ids.hpp"
#include "common/object_manager.hpp"
#include "common/region_box.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_behavior.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/critter.hpp"
#include "game/animals/dog_actor.hpp"
#include "game/animals/Egg.hpp"
#include "game/animals/script_actor.hpp"
#include "game/animals/script_idle_actor.hpp"
#include "game/animals/wild_dog_actor.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"
#include "game/field/field_object.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/game_state/game_state.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/sound/sound.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

/* Constructor (the static initializer). */
AnimalManager::AnimalManager()
    : scene(0), dog(0), wild_dog(0), touched_egg(0), actor_block_size(largest_actor_block_size()),
      sound_guard_frames(0), wild_dog_night_rolled(0)
{
    animal_cells_clear();
}

AnimalManager::~AnimalManager()
{
    close();
}

void AnimalManager::scene_set(FieldScene *scene)
{
    this->scene = scene;
    animal_walk_state_reset();
}

/* Map `map_id`'s animals, the field critters, the wild dog and the eggs. */
void AnimalManager::setup(int map_id)
{
    GameState *const game_state = GameState::instance();
    unsigned int i;
    AnimalRecord *record;

    record = game_state->animals;
    for (i = 0; i < ANIMAL_RECORD_COUNT; i++, record++) {
        if (record->is_on_map(-1))
            record->map_changed(map_id);
    }
    animals_place(map_id);
    animals_food_assign();
    animal_weather_store();
    {
        unsigned int j;
        AnimalRecord *spawn_record;

        spawn_record = game_state->animals;
        for (j = 0; j < ANIMAL_RECORD_COUNT; j++, spawn_record++) {
            if (spawn_record->is_on_map(map_id))
                spawn_actor(spawn_record);
        }
    }
    spawn_critters(map_id);
    if (GameState::instance()->wild_dog_is_prowling())
        spawn_wild_dog();
    spawn_eggs(map_id);
}

void AnimalManager::close()
{
    ObjectPool *pool;

    wild_dog_targets.clear();
    dog = 0;
    wild_dog = 0;
    script_actors.release_all();
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    if (pool != 0)
        pool->release_all();
    if (Egg::pool() != 0)
        Egg::pool()->release_all();
}

void AnimalManager::tick()
{
    animal_cells_rebuild();
    dogs_update();
    sound_guard_tick();
}

/* On a touch press, the first animal near the player that is touched runs its action
 * (`unused`, the caller's box, is not read). */
bool AnimalManager::animal_touch_poll(RegionBox *unused)
{
    VecFx32 *player_pos;
    ObjectPool *pool;
    AnimalActorBase *node;

    if (g_touch_flags & TOUCH_PRESSED) {
        player_pos = scene->player->pos();
        pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
        node = (AnimalActorBase *)pool->live_head->next;
        while (node != (AnimalActorBase *)pool->live_head) {
            if (VEC_Distance(node->pos(), player_pos) < FX32_CONST(9) &&
                !node->selector.is_current(BEHAVIOR_HIT) && node->touched()) {
                return node->action_handler();
            }
            node = (AnimalActorBase *)node->next;
        }
    }
    return false;
}

/* The Brush on the animals in the box. Without `sweep` the first animal that accepts ends it; with
 * it all are brushed, and EVENT_BRUSH_CHARGED starts if any was (they are the script's animal
 * actors then) and no field mode is on. */
bool AnimalManager::animals_brush_in_box(RegionBox *box, bool sweep)
{
    int x;
    int z;
    ObjectPool *pool;
    AnimalActorBase *node;

    animal_tool_sweep = 0;
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom &&
            !node->selector.is_current(BEHAVIOR_HIT) && node->brush(sweep) == true && !sweep)
            return true;
    }
    if (sweep && scene->field_mode == FIELD_MODE_NONE) {
        const ScriptActorSlots &slots = script_actors.slots;
        const Predicate<ActorSlot> &present = SlotPresent();
        if (count_if(slots.begin(), slots.end(), present) != 0)
            scene->start_event(EVENT_BRUSH_CHARGED, 0, 0, 0, 0, 0, 0, 0);
    }
    return false;
}

/* The Milker on the animals in the box (Player::milker_use): each one's milk(sweep), then
 * EVENT_MILK_CHARGED. `sweep` is Player::swing_charged, the charge flag (0 on a quick, uncharged
 * use; the charge-pose commands set it), and is kept in animal_tool_sweep
 * (SCRIPT_CMD_ANIMAL_TOOL_SWEEP); with 0 the first animal that accepts ends the scan. */
bool AnimalManager::animals_milk_in_box(RegionBox *box, bool sweep)
{
    int x;
    int z;
    ObjectPool *pool;
    AnimalActorBase *node;

    animal_tool_sweep = sweep;
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom &&
            !node->selector.is_current(BEHAVIOR_HIT) && node->milk(sweep) == true && !sweep)
            return true;
    }
    if (sweep)
        tool_sweep_finish(ANIMAL_MINIGAME_MILKING, EVENT_MILK_CHARGED);
    return false;
}

/* The Clipper on the animals in the box (Player::clipper_use): each one's shear(sweep),
 * then EVENT_SHEAR_CHARGED; `sweep` as in animals_milk_in_box. */
bool AnimalManager::animals_shear_in_box(RegionBox *box, bool sweep)
{
    int x;
    int z;
    ObjectPool *pool;
    AnimalActorBase *node;

    animal_tool_sweep = sweep;
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom &&
            !node->selector.is_current(BEHAVIOR_HIT) && node->shear(sweep) == true && !sweep)
            return true;
    }
    if (sweep)
        tool_sweep_finish(ANIMAL_MINIGAME_SHEARING, EVENT_SHEAR_CHARGED);
    return false;
}

/* EVENT_MIRACLE_POTION unless an animal in the box answers miracle_potion. */
bool AnimalManager::animals_miracle_potion_in_box(RegionBox *box)
{
    int z, x;
    ObjectPool *pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    AnimalActorBase *node;

    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom) {
            if (!node->selector.is_current(BEHAVIOR_HIT) && node->miracle_potion() == true)
                return true;
        }
    }
    instance()->scene->start_event(EVENT_MIRACLE_POTION, 0, 0, 0, 0, 0, 0, 0);
    return true;
}

/* EVENT_ANIMAL_MEDICINE unless an animal in the box answers medicine. */
bool AnimalManager::animals_medicine_in_box(RegionBox *box)
{
    int z, x;
    ObjectPool *pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    AnimalActorBase *node;

    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom) {
            if (!node->selector.is_current(BEHAVIOR_HIT) && node->medicine() == true)
                return true;
        }
    }
    instance()->scene->start_event(EVENT_ANIMAL_MEDICINE, 0, 0, 0, 0, 0, 0, 0);
    return true;
}

/* The bell (Player::bell_scan). Every animal that hears it walks to the player (`unused`,
 * the player's region, is not read). */
bool AnimalManager::animals_call_by_bell(RegionBox *unused)
{
    ObjectPool *pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    AnimalActorBase *node = (AnimalActorBase *)((ObjectNode *)pool->live_head)->next;

    while (node != (AnimalActorBase *)pool->live_head) {
        if (node->hears_bell())
            node->bell_answer();
        node = (AnimalActorBase *)node->next;
    }
    return false;
}

/* The first animal in the box takes the hit (by tool). */
bool AnimalManager::animals_tool_hit_in_box(RegionBox *box, bool charged)
{
    int x;
    int z;
    ObjectPool *pool;
    AnimalActorBase *node;

    animal_tool_sweep = 0;
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        z = node->pos()->z;
        x = node->pos()->x;
        if (box->left < x && x < box->right && box->top < z && z < box->bottom &&
            !node->selector.is_current(BEHAVIOR_HIT))
            return node->hit(charged, true);
    }
    return false;
}

/* The player walks into the animals in the box: each one in reach that is not reacting to a hit
 * takes the step (AnimalActorBase::walk_step; the largest result is returned), every other one not
 * held is let go. */
int AnimalManager::animals_push_in_box(const RegionBox &box, VecFx32 *step)
{
    int result;
    VecFx32 *player_pos;
    int z;
    ObjectPool *pool;
    AnimalActorBase *node;
    int x;

    result = 0;
    player_pos = scene->player->pos();
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    for (node = (AnimalActorBase *)pool->live_head->next;
         node != (AnimalActorBase *)pool->live_head; node = (AnimalActorBase *)node->next) {
        if (node->can_be_pushed()) {
            z = node->pos()->z;
            x = node->pos()->x;
            if (box.left < x && x < box.right && box.top < z && z < box.bottom &&
                !node->selector.is_current(BEHAVIOR_HIT) && node->in_reach(player_pos)) {
                result = walk_step_result_max(result, node->walk_step(step, ANIMAL_POSE_WALK));
                continue;
            }
        }
        if (node->is_not_held())
            node->let_go(0);
    }
    return result;
}

int AnimalManager::animals_push_stop()
{
    RegionBox region;
    VecFx32 delta;

    memset(&delta, 0, sizeof(delta));
    return animals_push_in_box(region, &delta);
}

bool AnimalManager::has_animal_on_cell(int index) const
{
    bool found = false;

    if (index >= 0) {
        for (u32 i = 0; i < animal_cells.size(); i++) {
            if (index == animal_cells[i]) {
                found = true;
                break;
            }
        }
    }
    return found;
}

u32 AnimalCellList::size() const
{
    return ANIMAL_CELL_COUNT;
}

const s32 &AnimalCellList::operator[](u32 i) const
{
    return entries[i];
}

/* The player's dog may chase the wild dog: it is out and not reacting to a hit, and the dog is not
 * answering the bell. */
bool AnimalManager::dog_chase_ready()
{
    bool ready;
    bool wild_dog_about;
    bool wild_dog_free;
    bool dog_free;

    ready = false;
    wild_dog_about = false;
    if (GameState::instance()->wild_dog_is_prowling()) {
        wild_dog_free = false;
        if (wild_dog != 0 && !wild_dog->selector.is_current(BEHAVIOR_HIT))
            wild_dog_free = true;
        if (wild_dog_free)
            wild_dog_about = true;
    }
    if (wild_dog_about) {
        dog_free = false;
        if (dog != 0 && dog->answering_bell == 0)
            dog_free = true;
        if (dog_free)
            ready = true;
    }
    return ready;
}

void AnimalManager::touched_egg_find()
{
    ObjectPool *pool;
    ObjectNode *node;

    pool = Egg::pool();
    node = ((ObjectNode *)pool->live_head)->next;
    while (node != (ObjectNode *)pool->live_head) {
        if (((FieldObject *)node)->touched()) {
            touched_egg = (Egg *)node;
            return;
        }
        node = node->next;
    }
    touched_egg = 0;
}

bool AnimalManager::touched_egg_pick_up(ItemStack *stack)
{
    bool released = false;

    if (touched_egg != 0) {
        touched_egg->pick_up(stack);
        touched_egg = 0;
        released = true;
    }
    return released;
}

#define WILD_DOG_ENTRANCES 2 /* the second once the rice paddy is found */
#define WILD_DOG_RANCH_POSITIONS 2

/* Where the wild dog comes onto the Ranch. */
static const VecFx32 s_wild_dog_entrances[WILD_DOG_ENTRANCES] = {
    {FX32_CONST(0), FX32_CONST(0), FX32_CONST(200)},
    {FX32_CONST(-124), FX32_CONST(0), FX32_CONST(-150)},
};

/* Where it already is when the player comes home during its visit. */
static const VecFx32 s_wild_dog_ranch_positions[WILD_DOG_RANCH_POSITIONS] = {
    {FX32_CONST(44), FX32_CONST(0), FX32_CONST(90)},
    {FX32_CONST(55), FX32_CONST(0), FX32_CONST(-50)},
};

const VecFx32 *AnimalManager::wild_dog_entrance_random()
{
    unsigned int index;

    if (GameState::instance()->stat_get(STAT_RICE_PADDY_FOUND) != 0)
        index = rand_range(0, 1);
    else
        index = 0;
    return &s_wild_dog_entrances[index];
}

const VecFx32 *AnimalManager::wild_dog_ranch_position_random()
{
    return &s_wild_dog_ranch_positions[rand_range(0, 1)];
}

/* The ground cells the animals stand on (the farm animals and the wild dog). */
void AnimalManager::animal_cells_rebuild()
{
    Ground *ground;
    ObjectPool *pool;
    AnimalActorBase *node;
    VecFx32 *pos;
    int index;

    animal_cells_clear();
    ground = scene->ground;
    if (ground == 0)
        return;
    pool = g_object_manager.pool[POOL_ANIMAL_ACTOR];
    node = (AnimalActorBase *)pool->live_head->next;
    if (node == (AnimalActorBase *)pool->live_head)
        return;
    do {
        if (node->record != 0 || node->type == ANIMAL_WILD_DOG) {
            pos = node->pos();
            if (ground->point_in_area(pos)) {
                index = ground->index_at_point(pos);
                animal_cell_add(index);
            }
        }
        node = (AnimalActorBase *)node->next;
    } while (node != (AnimalActorBase *)pool->live_head);
}

/* Into the first free slot. */
void AnimalManager::animal_cell_add(int index)
{
    int i;

    if (index < 0)
        return;
    i = 0;
    while (animal_cells[i] >= 0)
        i++;
    animal_cells[i] = index;
}

s32 &AnimalCellList::operator[](u32 i)
{
    return entries[i];
}

void AnimalManager::animal_cells_clear()
{
    for (u32 i = 0; i < animal_cells.size(); i++)
        animal_cells[i] = -1;
}

void AnimalManager::dogs_update()
{
    wild_dog_night_update();
    wild_dog_target_pick();
    wild_dog_state_save();
    dog_chase_update();
}

/* The wild dog's night, checked every frame. At 20:00 the visit is rolled once: WILD_DOG_PERCENT,
 * and only in Sunny, Clear or Cloudy weather. With the player on the Ranch the dog comes at once if
 * there is an animal it may go for. With the player elsewhere it comes if a healthy barn or coop
 * animal is on the Ranch, and the player meets it there at a random place on coming home. After
 * midnight a hunting dog leaves, and the visit is over. */
void AnimalManager::wild_dog_night_update()
{
    Clock now;
    bool fair;
    bool roll;
    Map3d *map;
    int targets;
    u32 i;
    GameState *game_state;
    AnimalRecord *record;
    const VecFx32 *place;

    game_state = GameState::s_instance;
    now = *game_clock_get();

    if (now.hour >= WILD_DOG_HOUR_GONE && now.hour < WILD_DOG_HOUR_COME) {
        wild_dog_night_rolled = false;
        return;
    }
    if (now.hour == WILD_DOG_HOUR_COME && !wild_dog_night_rolled) {
        wild_dog_night_rolled = true;
        map = scene->map3d;
        fair = false;
        roll = rand_percent(WILD_DOG_PERCENT);
        switch (weather_get(0)) {
        case WEATHER_SUNNY:
        case WEATHER_CLEAR:
        case WEATHER_CLOUDY:
            fair = true;
            break;
        }
        if (map == 0 || !fair || !roll)
            return;
        if (map->type == MAP_RANCH_AREA) {
            if (wild_dog_targets.count() == 0)
                return;
            spawn_wild_dog_at_entrance();
            game_state->wild_dog_prowling_set(1);
            return;
        }

        targets = 0;
        record = game_state->animals;
        for (i = 0; i < ANIMAL_RECORD_COUNT; i++, record++) {
            if (!record->is_free() && record->map_id == MAP_RANCH_AREA) {
                switch (animal_type_kinds[record->type]) {
                case ANIMAL_KIND_BARN:
                case ANIMAL_KIND_COOP:
                    if (record->condition == ANIMAL_HEALTHY)
                        targets++;
                    break;
                }
            }
        }
        if (targets == 0)
            return;
        place = wild_dog_ranch_position_random();
        game_state->wild_dog_pos_set(place->x, place->z);
        game_state->wild_dog_patience_set(WILD_DOG_PATIENCE_FULL);
        game_state->wild_dog_prowling_set(1);
        return;
    }
    if (now.hour < 0 || now.hour >= WILD_DOG_HOUR_GONE)
        return;
    if (wild_dog != 0 && wild_dog->hunting)
        wild_dog->leave();
    game_state->wild_dog_prowling_set(0);
}

/* The wild dog keeps its target while it is still one it may go for (wild_dog_targets); otherwise
 * it takes a random one, and without one it leaves. */
void AnimalManager::wild_dog_target_pick()
{
    WildDogActor *hunter = wild_dog;
    AnimalActorBase *actor;

    if (hunter == 0 || !hunter->hunting)
        return;
    actor = hunter->chase_target;
    if (actor != 0 && !wild_dog_targets.dropped(actor))
        return;
    actor = wild_dog_targets.random_actor();
    wild_dog->chase_target_set(actor);
    if (actor != 0)
        return;
    wild_dog->leave();
}

/* The wild dog's position and patience into the game state; with no patience left its visit
 * ends. */
void AnimalManager::wild_dog_state_save()
{
    GameState *game_state;
    VecFx32 *pos;
    int value;

    if (wild_dog == 0)
        return;
    game_state = GameState::s_instance;
    pos = wild_dog->pos();
    value = wild_dog->patience;
    game_state->wild_dog_pos_set(pos->x, pos->z);
    game_state->wild_dog_patience_set(value);
    if (value > 0)
        return;
    game_state->wild_dog_prowling_set(0);
}

void AnimalManager::dog_chase_update()
{
    DogActor *self = dog;

    if (self == 0)
        return;
    if (!self->pose.step_pending() && !self->pose.is_done())
        return;
    if (dog_chase_ready()) {
        if (dog->chase_target == 0 && dog->hunting)
            dog->chase_target_set(wild_dog);
        dog->selector_mode_set(DOG_SELECTOR_CHASE);
        return;
    }
    if (dog->answering_bell == 0)
        dog->chase_target_set(0);
    dog->selector_mode_set(DOG_SELECTOR_IDLE);
}

void AnimalManager::spawn_actor(AnimalRecord *record)
{
    if (record->type == ANIMAL_DOG)
        dog = new DogActor(record);
    else
        new AnimalActor(record);
}

struct CritterPosition {
    int x;
    int z;
};

#define CRITTER_POSITIONS 10     /* a map's spawn points */
#define CRITTER_SHUFFLE_SWAPS 32 /* CritterMap::spawn's shuffle of the spawn points */
#define CRITTER_CHANCE 50        /* the percent chance of each critter */
#define CRITTER_CHANCE_RED_DRAGONFLY 80
/* The red dragonflies come out from 15:30 in place of the others. */
#define RED_DRAGONFLY_HOUR 15
#define RED_DRAGONFLY_MINUTE 30
#define CRITTER_NIGHT_HOUR 18 /* the critters' night: CRITTER_NIGHT_HOUR to DAY_START_HOUR */

/* CritterRule::weather_group, by the day's weather. */
enum CritterWeather {
    CRITTER_WEATHER_DRY,  /* sunny, clear or cloudy */
    CRITTER_WEATHER_RAIN, /* rain or drizzle */
    CRITTER_WEATHER_NONE, /* any other weather: matches no rule */
};

struct CritterMap {
    int id;
    unsigned int spawn_count;
    CritterPosition positions[CRITTER_POSITIONS];

    void spawn(int actor_type) const;
};

struct CritterRule {
    int season;
    int night;
    int weather_group; /* CritterWeather */
    int actor_type;
    const CritterMap *maps;
    unsigned int map_count;
};

IOH_CHECK_OFFSET(CritterPosition, x, 0x00);
IOH_CHECK_OFFSET(CritterPosition, z, 0x04);
IOH_CHECK_SIZE(CritterPosition, 0x08);
IOH_CHECK_OFFSET(CritterMap, id, 0x00);
IOH_CHECK_OFFSET(CritterMap, spawn_count, 0x04);
IOH_CHECK_OFFSET(CritterMap, positions, 0x08);
IOH_CHECK_SIZE(CritterMap, 0x58);
IOH_CHECK_OFFSET(CritterRule, season, 0x00);
IOH_CHECK_OFFSET(CritterRule, night, 0x04);
IOH_CHECK_OFFSET(CritterRule, weather_group, 0x08);
IOH_CHECK_OFFSET(CritterRule, actor_type, 0x0C);
IOH_CHECK_OFFSET(CritterRule, maps, 0x10);
IOH_CHECK_OFFSET(CritterRule, map_count, 0x14);
IOH_CHECK_SIZE(CritterRule, 0x18);

/* The maps of each critter (critter_rules). */
#define CRITTER_MAPS_BUTTERFLY 6
#define CRITTER_MAPS_CICADA 5
#define CRITTER_MAPS_FIREFLY 6
#define CRITTER_MAPS_DRAGONFLY 5
#define CRITTER_MAPS_FROG 5

/* Per map id: how many critters to try and ten spawn points in tenths of a unit; a cicada map has
 * only as many points as it tries, the rest are 0. */
static const CritterMap critter_maps_butterfly[CRITTER_MAPS_BUTTERFLY] = {
    {MAP_RANCH_AREA,
     3,
     {{146, 964},
      {-586, -693},
      {613, -779},
      {555, -311},
      {-1002, 1245},
      {-1178, -1447},
      {609, -1350},
      {-1408, 6},
      {1057, 588},
      {1011, 1276}}},
    {MAP_MOUNTAIN_AREA,
     2,
     {{-1482, -77},
      {-1303, 978},
      {-553, -126},
      {574, -1029},
      {-1123, 961},
      {754, -851},
      {959, 461},
      {54, -1086},
      {231, 178},
      {-192, 177}}},
    {MAP_FOREST_AREA,
     3,
     {{206, -461},
      {-849, -250},
      {-1043, -1495},
      {1002, -1205},
      {-939, -1442},
      {-1112, -785},
      {-1142, -965},
      {174, -1422},
      {-118, 4},
      {-928, -1407}}},
    {MAP_WEST_TOWN_AREA,
     2,
     {{1027, 799},
      {-363, -680},
      {12, 158},
      {-232, -342},
      {-1026, -529},
      {1000, 336},
      {-345, 86},
      {615, 673},
      {-266, -947},
      {-1254, 1131}}},
    {MAP_EAST_TOWN_AREA,
     2,
     {{-1326, -860},
      {-701, -453},
      {281, -252},
      {-1168, -685},
      {-1448, -267},
      {399, 1035},
      {-1242, -1483},
      {-93, -748},
      {-370, 574},
      {90, 140}}},
    {MAP_JUNGLE_AREA,
     3,
     {{1063, -1117},
      {-801, -696},
      {774, -1476},
      {1482, -633},
      {-1053, -635},
      {-1416, -845},
      {1116, 1038},
      {-329, 465},
      {75, -1497},
      {632, 512}}},
};

static const CritterMap critter_maps_cicada[CRITTER_MAPS_CICADA] = {
    {MAP_RANCH_AREA,
     3,
     {{1871, 1287},
      {498, -865},
      {-500, -963},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}},
    {MAP_RICE_FIELD_AREA,
     3,
     {{-1252, -665},
      {-880, -591},
      {-519, -595},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}},
    {MAP_MEADOW_AREA,
     3,
     {{-436, -1616},
      {187, -1634},
      {-2, 560},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}},
    {MAP_FOREST_AREA,
     6,
     {{-414, -292},
      {454, 594},
      {1502, -319},
      {1092, 1200},
      {-1059, 470},
      {-625, -1689},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}},
    {MAP_JUNGLE_AREA,
     4,
     {{108, -1000},
      {1030, -1040},
      {341, -200},
      {-1190, 135},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}},
};

static const CritterMap critter_maps_firefly[CRITTER_MAPS_FIREFLY] = {
    {MAP_RANCH_AREA,
     4,
     {{-1210, -389},
      {-1533, -549},
      {-1584, 146},
      {-1246, -420},
      {-1574, 1081},
      {-1403, 570},
      {-1356, 978},
      {-1305, 219},
      {-1338, 524},
      {-1478, -267}}},
    {MAP_RICE_FIELD_AREA,
     3,
     {{-342, 172},
      {-637, 241},
      {-1485, -344},
      {-895, -50},
      {-1220, -269},
      {-897, -196},
      {-1387, -112},
      {-702, 164},
      {218, -331},
      {-573, 145}}},
    {MAP_MEADOW_AREA,
     3,
     {{-985, -1094},
      {-1008, -484},
      {-712, 17},
      {-1049, -438},
      {-985, -606},
      {-1050, -142},
      {-856, -1393},
      {-951, 5},
      {-1048, -584},
      {-858, -1010}}},
    {MAP_FOREST_AREA,
     4,
     {{-1632, -404},
      {-1281, -202},
      {-1611, -383},
      {-1095, -537},
      {-1256, -262},
      {-1078, -548},
      {-1634, -257},
      {-1233, -583},
      {-1203, -522},
      {-1216, -442}}},
    {MAP_WEST_TOWN_AREA,
     2,
     {{-1777, 30},
      {-2096, 37},
      {-2017, -310},
      {-2058, -224},
      {-2101, -136},
      {-1927, -158},
      {-2083, -394},
      {-1845, -528},
      {-2192, -332},
      {-2166, -198}}},
    {MAP_EAST_TOWN_AREA,
     2,
     {{1623, -1925},
      {1559, -1149},
      {1696, -1526},
      {1899, -1319},
      {1618, -1367},
      {1655, -1496},
      {1810, -1414},
      {1720, -842},
      {1585, -1656},
      {1561, -1164}}},
};

static const CritterMap critter_maps_dragonfly[CRITTER_MAPS_DRAGONFLY] = {
    {MAP_RANCH_AREA,
     3,
     {{903, 252},
      {-520, 627},
      {1069, 472},
      {782, -398},
      {-249, 482},
      {1007, -308},
      {-625, -203},
      {883, 78},
      {-119, 162},
      {-292, 585}}},
    {MAP_RICE_FIELD_AREA,
     5,
     {{-651, 295},
      {-167, -48},
      {-1212, -300},
      {-21, 226},
      {-231, 229},
      {-784, -120},
      {-1024, 396},
      {-4, -126},
      {-1131, -140},
      {-58, 219}}},
    {MAP_MEADOW_AREA,
     3,
     {{-379, -911},
      {-404, -693},
      {272, -1142},
      {553, -857},
      {-557, -901},
      {389, 58},
      {-383, 140},
      {145, -1030},
      {545, -269},
      {599, -931}}},
    {MAP_WEST_TOWN_AREA,
     2,
     {{-1068, 446},
      {-1271, 648},
      {-1211, 467},
      {-996, 313},
      {-1050, 588},
      {-1353, -843},
      {-1343, -883},
      {-797, -929},
      {-1017, -840},
      {-904, -880}}},
    {MAP_EAST_TOWN_AREA,
     2,
     {{1533, -1187},
      {1595, -1486},
      {1431, -1483},
      {1482, -1720},
      {1542, -1993},
      {681, -2925},
      {819, -3210},
      {366, -3032},
      {816, -3088},
      {-184, -3110}}},
};

static const CritterMap critter_maps_frog[CRITTER_MAPS_FROG] = {
    {MAP_RANCH_AREA,
     2,
     {{-1237, 644},
      {-1308, 1364},
      {-1228, 883},
      {-1151, 558},
      {-1242, 1247},
      {-1272, 1310},
      {-1246, 409},
      {-1299, 495},
      {-1328, 1282},
      {-1274, 666}}},
    {MAP_RICE_FIELD_AREA,
     3,
     {{-1167, -129},
      {63, 178},
      {-679, -8},
      {-401, -165},
      {-914, 149},
      {-322, -78},
      {-181, -183},
      {-601, -7},
      {-1203, -295},
      {-530, 17}}},
    {MAP_FOREST_AREA,
     2,
     {{-1454, -37},
      {-1485, -44},
      {-1104, -28},
      {-1588, -19},
      {-1308, -9},
      {1373, -1445},
      {1266, -1276},
      {1363, -1393},
      {1365, -1169},
      {1284, -1404}}},
    {MAP_WEST_TOWN_AREA,
     2,
     {{-1725, -299},
      {-1750, -255},
      {-1770, -384},
      {-1750, -358},
      {-1789, -414},
      {-1709, -391},
      {-1698, -404},
      {-1778, -375},
      {-1780, -268},
      {-1747, -251}}},
    {MAP_EAST_TOWN_AREA,
     2,
     {{1657, -1237},
      {1659, -1129},
      {1626, -1130},
      {1569, -1971},
      {1636, -1272},
      {1631, -1201},
      {1635, -1000},
      {1582, -1517},
      {1635, -1450},
      {1591, -991}}},
};

/* Season, night, weather group -> the critter type and its maps. */
#define CRITTER_RULES 8
extern const CritterRule critter_rules[CRITTER_RULES] = {
    {SEASON_SPRING, 0, CRITTER_WEATHER_DRY, ANIMAL_BUTTERFLY, critter_maps_butterfly,
     CRITTER_MAPS_BUTTERFLY},
    {SEASON_SUMMER, 0, CRITTER_WEATHER_DRY, ANIMAL_CICADA, critter_maps_cicada,
     CRITTER_MAPS_CICADA},
    {SEASON_SUMMER, 1, CRITTER_WEATHER_DRY, ANIMAL_FIREFLY, critter_maps_firefly,
     CRITTER_MAPS_FIREFLY},
    {SEASON_FALL, 0, CRITTER_WEATHER_DRY, ANIMAL_DRAGONFLY, critter_maps_dragonfly,
     CRITTER_MAPS_DRAGONFLY},
    /* Never reached: the row above matches first; spawn_critters turns the dragonflies red from
     * 15:30. */
    {SEASON_FALL, 0, CRITTER_WEATHER_DRY, ANIMAL_DRAGONFLY_RED, critter_maps_dragonfly,
     CRITTER_MAPS_DRAGONFLY},
    {SEASON_SPRING, 0, CRITTER_WEATHER_RAIN, ANIMAL_FROG, critter_maps_frog, CRITTER_MAPS_FROG},
    {SEASON_SUMMER, 0, CRITTER_WEATHER_RAIN, ANIMAL_FROG, critter_maps_frog, CRITTER_MAPS_FROG},
    {SEASON_FALL, 0, CRITTER_WEATHER_RAIN, ANIMAL_FROG, critter_maps_frog, CRITTER_MAPS_FROG},
};

/* Where the dog that can become the player's waits in the forest, until the player has a dog. */
#define FOREST_DOG_POSITIONS 3
extern const CritterPosition forest_dog_positions[FOREST_DOG_POSITIONS] = {
    {FX32_CONST(-50), FX32_CONST(-140)},
    {FX32_CONST(15), FX32_CONST(-15)},
    {FX32_CONST(-95), FX32_CONST(140)},
};

static inline bool matches_rule(const CritterRule &rule, int season, int night, int weather_group)
{
    return rule.season == season && rule.night == night && rule.weather_group == weather_group;
}

static inline const CritterMap *find_critter_map(const CritterRule &rule, int id)
{
    for (unsigned int i = 0; i < rule.map_count; ++i) {
        if (id == rule.maps[i].id)
            return &rule.maps[i];
    }
    return 0;
}

inline void CritterMap::spawn(int actor_type) const
{
    if (actor_type == ANIMAL_DRAGONFLY) {
        int hour = game_clock_get()->hour;
        int minute = game_clock_get()->minute;
        if ((hour == RED_DRAGONFLY_HOUR && minute >= RED_DRAGONFLY_MINUTE) ||
            hour > RED_DRAGONFLY_HOUR)
            actor_type = ANIMAL_DRAGONFLY_RED;
    }
    int chance = actor_type == ANIMAL_DRAGONFLY_RED ? CRITTER_CHANCE_RED_DRAGONFLY : CRITTER_CHANCE;
    u32 order[CRITTER_POSITIONS];
    for (unsigned int i = 0; i < CRITTER_POSITIONS; ++i)
        order[i] = i;

    for (unsigned int i = 0; i < CRITTER_SHUFFLE_SWAPS; ++i) {
        u32 count = actor_type == ANIMAL_CICADA ? spawn_count : CRITTER_POSITIONS;
        u32 first = rand_range(0, count - 1);
        u32 second = rand_range(0, count - 1);
        swap(order[first], order[second]);
    }

    int x, z;
    for (unsigned int i = 0; i < spawn_count; ++i) {
        if (!rand_percent(chance))
            continue;

        int index = order[i];
        x = FX_F32_TO_FX32((float)positions[index].x / 10.0f);
        z = FX_F32_TO_FX32((float)positions[index].z / 10.0f);
        switch (actor_type) {
        case ANIMAL_BUTTERFLY:
            new Butterfly(x, z);
            break;
        case ANIMAL_CICADA:
            new Cicada(x, z);
            break;
        case ANIMAL_FIREFLY:
            new Firefly(x, z);
            break;
        case ANIMAL_DRAGONFLY:
            new Dragonfly(0, x, z);
            break;
        case ANIMAL_DRAGONFLY_RED:
            new Dragonfly(1, x, z);
            break;
        case ANIMAL_FROG:
            new Frog(x, z);
            break;
        }
    }
}

/* Spawn the field critters (butterflies, cicadas, fireflies, dragonflies, frogs) for the
 * current map, season, time of day and weather (critter_rules). */
void AnimalManager::spawn_critters(int map_id)
{
    bool night;
    int season = game_date_season_get();
    int hour = game_clock_get()->hour;
    if (hour >= DAY_START_HOUR && hour < CRITTER_NIGHT_HOUR)
        night = false;
    else
        night = true;

    unsigned int rule;
    int weather = weather_get(0);
    int weather_group = CRITTER_WEATHER_NONE;
    switch (weather) {
    case WEATHER_SUNNY:
    case WEATHER_CLEAR:
    case WEATHER_CLOUDY:
        weather_group = CRITTER_WEATHER_DRY;
        break;
    case WEATHER_RAIN:
    case WEATHER_DRIZZLE:
        weather_group = CRITTER_WEATHER_RAIN;
        break;
    }

    for (rule = 0; rule < CRITTER_RULES; ++rule) {
        if (!matches_rule(critter_rules[rule], season, night, weather_group))
            continue;

        const CritterMap *map = find_critter_map(critter_rules[rule], map_id);
        if (map == 0)
            continue;

        map->spawn(critter_rules[rule].actor_type);
        break;
    }

    if (map_id != MAP_FOREST_AREA)
        return;
    if (GameState::instance()->animal_serial_by_type(ANIMAL_DOG) != -1)
        return;

    /* BUG: rand_range includes its upper bound, so one time in four the index runs past the
     * table: the forest's dog (while the player has none) then stands near the map's origin. */
    const CritterPosition &position = forest_dog_positions[rand_range(0, FOREST_DOG_POSITIONS)];
    new ScriptIdleActor(ANIMAL_DOG, position.x, position.z);
}

void AnimalManager::spawn_wild_dog_at_entrance()
{
    const VecFx32 *pos = wild_dog_entrance_random();

    wild_dog = new WildDogActor(pos->x, pos->z, WILD_DOG_PATIENCE_FULL);
}

void AnimalManager::spawn_wild_dog()
{
    Map3d *map;
    GameState *game_state;
    int x, z, patience;

    map = scene->map3d;
    if (map == 0)
        return;
    game_state = GameState::instance();
    if (map->type != MAP_RANCH_AREA)
        return;
    if (!game_state->wild_dog_is_prowling())
        return;
    game_state->wild_dog_pos_get(&x, &z);
    patience = game_state->wild_dog_patience_get();
    wild_dog = new WildDogActor(x, z, patience);
}

void AnimalManager::spawn_eggs(int map_id)
{
    EggRecord *record;
    unsigned int i;

    for (i = 0; i < EGG_RECORD_COUNT; i++) {
        record = &GameState::instance()->eggs[i];
        if (record->is_free())
            continue;
        record->map_resolve();
        if (map_id != record->map_id)
            continue;
        new Egg(record);
    }
}

/* After a Milker (ANIMAL_MINIGAME_MILKING) or Clipper (ANIMAL_MINIGAME_SHEARING) sweep that took a
 * product, with no script running: a single animal that offers `minigame` starts it, otherwise the
 * caller's event runs; then no swept animal offers `minigame` any more. */
bool AnimalManager::tool_sweep_finish(int minigame, EventId event)
{
    const ScriptActorSlots &slots = script_actors.slots;
    const Predicate<ActorSlot> &present = SlotPresent();
    u32 count = count_if(slots.begin(), slots.end(), present);
    bool result = false;

    if (scene->field_mode == FIELD_MODE_NONE && count != 0) {
        AnimalActorBase *actor = script_actors.slots[0].object;
        AnimalRecord *record = actor->record;
        if (count == 1 && record != 0 && minigame == record->offered_minigame()) {
            script_actors.release(0);
            actor->minigame_event();
        } else {
            scene->start_event(event, 0, 0, 0, 0, 0, 0, 0);
        }
        u32 i = 0;
        if (i < count) {
            for (; i < count; i++) {
                record = script_actors.slots[i].object->record;
                if (record != 0 && minigame == record->offered_minigame())
                    record->set_minigame(ANIMAL_MINIGAME_NONE);
            }
        }
        result = true;
    }
    return result;
}

int AnimalManager::critter_sound_play(int stream, int guard_frames)
{
    int result;

    if (sound_guard_frames > 0)
        return sound_guard_frames;
    result = sound_stream_start(stream, PLAYER_STRM03);
    sound_guard_frames = guard_frames;
    return result;
}

void AnimalManager::sound_guard_tick()
{
    if (sound_guard_frames > 0)
        sound_guard_frames--;
}

/* The largest animal actor block. */
u32 AnimalManager::largest_actor_block_size()
{
    const u32 sizes[] = {sizeof(AnimalActor),    sizeof(DogActor),  sizeof(WildDogActor),
                         sizeof(ScriptActor),    sizeof(Butterfly), sizeof(Cicada),
                         sizeof(Firefly),        sizeof(Dragonfly), sizeof(Frog),
                         sizeof(ScriptIdleActor)};
    u32 best = 0;
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sizes); i++) {
        u32 value = sizes[i];
        if (best < value)
            best = value;
    }
    return best;
}

/* Two words, 1 and 1; no code reads them. */
static const s32 s_unk_020cc434[] = {1, 1};
