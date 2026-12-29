/* The animal actors: their base class AnimalActorBase and its behaviors (the pose request, the
 * scripted move, the behavior selector and the selector's behaviors),
 * game/animals/animal_behavior.hpp. */
#include "game/animals/animal_behavior.hpp"

#include <nitro/fx/fx_vec.h>
#include <stdlib.h>
#include <string.h>
#include <nitro/fx/fx_trig.h>

#include "common/animal_types.hpp"
#include "common/effect_ids.hpp"
#include "common/event_ids.hpp"
#include "common/facing.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/map_ids.hpp"
#include "common/msl_algorithm.hpp"
#include "common/object_manager.hpp"
#include "common/region_box.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/actor_registry.hpp"
#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/animals/animal_record.hpp"
#include "game/animals/field_actor.hpp"
#include "game/animals/field_actor_step.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/field/crop_data.hpp"
#include "game/field/field_object.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/game_state/game_state.hpp"
#include "game/player/player.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/input/input.hpp"
#include "system/math/random.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/field/PlayerEquipmentIcon.hpp"

// --------------------
// CONSTANTS
// --------------------

/* How many animals walk in an AnimalIdleBehavior and in an AnimalFollowBehavior at most (the
 * registries below). */
#define ANIMAL_IDLE_WALKERS_MAX 8
#define ANIMAL_FOLLOWERS_MAX 4

/* a cell set's file name: the prefix, the type's name, the suffix */
#define ANIMAL_CELL_NAME_SIZE 64

// --------------------
// DATA
// --------------------

/* By an animal's serial: it was asleep when it was last on the field
 * (AnimalPose::rest_pose_take). */
u8 animal_asleep[ANIMAL_RECORD_COUNT];

/* The animals that walk about by themselves (AnimalIdleBehavior, up to 8) and those that the player
 * makes walk (AnimalFollowBehavior, up to 4). */
ActorRegistry<AnimalActorBase, ANIMAL_IDLE_WALKERS_MAX> animal_idle_walkers;
ActorRegistry<AnimalActorBase, ANIMAL_FOLLOWERS_MAX> animal_followers;

// --------------------
// FUNCTIONS
// --------------------

void animal_walkers_clear(void)
{
    animal_idle_walkers.actors.clear();
    animal_followers.actors.clear();
}

AnimalActorBase::AnimalActorBase(AnimalRecord *animal)
    : FieldActor(animal->pos_x, 0, animal->pos_z), record(animal), type((AnimalType)animal->type),
      pose(this), move(this, animal->pos_x, animal->pos_z), selector(this)
{
    ignore_doors = 0;
    touch_result = false;
    minigame_icon_visible = 0;
    sleep_icon_visible = 0;
    pose_init();
}

AnimalActorBase::AnimalActorBase(AnimalType type, int x, int z)
    : FieldActor(x, 0, z), record(0), type(type), pose(this), move(this, x, z), selector(this)
{
    ignore_doors = 0;
    touch_result = false;
    minigame_icon_visible = 0;
    sleep_icon_visible = 0;
    pose_init();
}

AnimalActorBase::~AnimalActorBase()
{
    AnimalRecord *animal;
    PlayerUser *player;

    animal = record;
    if (animal != 0 && animal->marks[ANIMAL_MARK_HELD] != 0) {
        player = AnimalManager::instance()->scene->player;
        if (player != 0)
            player->animal_set(0);
    }
}

bool AnimalActorBase::update()
{
    blocked_spot_leave();
    if (can_act())
        pose.update();
    if (move.is_active()) {
        move.update();
    } else if (can_act()) {
        selector.update();
    }
    if (type == ANIMAL_FIREFLY)
        motion.cell->draw_flags_clear(CELL_LIT);
    icon_update();
    minigame_result_event();
    shadow_place();
    cell_submit();
    effect_update();
    held_draw_update();
    touch_result = touched();
    return true;
}

void AnimalActorBase::render()
{
}

void AnimalActorBase::vblank()
{
}

/* The touch box around an animal's screen point (touched, touch_release_test), in pixels. */
#define ANIMAL_TOUCH_HALF_WIDTH 15
#define ANIMAL_TOUCH_ABOVE 25
#define ANIMAL_TOUCH_BELOW 2

bool AnimalActorBase::touched()
{
    bool hit = false;
    int x, y;

    if (g_touch_flags & TOUCH_PRESSED) {
        world_to_screen(pos(), &x, &y);
        RegionBox box(x - ANIMAL_TOUCH_HALF_WIDTH, y - ANIMAL_TOUCH_ABOVE,
                      x + ANIMAL_TOUCH_HALF_WIDTH, y + ANIMAL_TOUCH_BELOW);
        hit = box.contains(g_touch_x, g_touch_y);
    }
    return hit;
}

bool AnimalActorBase::touch_release_test()
{
    bool hit = false;
    int x, y;

    if (g_touch_flags & TOUCH_RELEASED) {
        world_to_screen(pos(), &x, &y);
        RegionBox box(x - ANIMAL_TOUCH_HALF_WIDTH, y - ANIMAL_TOUCH_ABOVE,
                      x + ANIMAL_TOUCH_HALF_WIDTH, y + ANIMAL_TOUCH_BELOW);
        hit = box.contains(g_touch_x, g_touch_y);
    }
    return hit;
}

void AnimalActorBase::set_pos(VecFx32 *pos)
{
    set_xyz(pos->x, pos->y, pos->z);
}

void AnimalActorBase::set_xyz(int x, int y, int z)
{
    AnimalRecord *animal;

    position.x = x;
    position.y = y;
    position.z = z;
    animal = record;
    if (animal == 0)
        return;
    animal->set_pos_x(pos()->x);
    animal = record;
    animal->set_pos_z(pos()->z);
}

void *AnimalActorBase::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_ANIMAL_ACTOR]);
}

/* Does the animal hear the bell: in range (the range grows with its hearts,
 * AnimalRecord::bell_range), not already answering in BEHAVIOR_HIT, and
 * AnimalRecord::bell_answer_roll passes. */
bool AnimalActorBase::hears_bell()
{
    PlayerUser *player = AnimalManager::instance()->scene->player;
    bool found = false;

    if (record != 0 && player != 0) {
        if (!selector.is_current(BEHAVIOR_HIT))
            found =
                target_in_range(this, player, record->bell_range()) && record->bell_answer_roll();
    }
    return found;
}

/* Give the animal another type (a script does, SCRIPT_CMD_ACTOR_SET_TYPE): its record, its sprite
 * and its resting pose follow. */
void AnimalActorBase::type_set(AnimalType new_type)
{
    type = new_type;
    if (record != 0)
        record->set_type(new_type);
    sprite_load();
    pose.request(pose.rest_pose_take(), facing, 60, 1);
}

/* Plays the type's happy call. */
void AnimalActorBase::call_play()
{
    int stream = animal_type_sound_streams[type];

    if (stream == 0)
        return;
    sound_stream_start(stream, PLAYER_STRM02);
}

/* Plays the type's cry: a sick animal set down, a startled one. */
void AnimalActorBase::cry_play()
{
    int stream = animal_type_cry_streams[type];

    if (stream == 0)
        return;
    sound_stream_start(stream, PLAYER_STRM02);
}

/* When the field is built: no animal asleep, none walking. */
void animal_walk_state_reset(void)
{
    animal_asleep_clear();
    animal_walkers_clear();
}

void animal_asleep_clear(void)
{
    unsigned int i;

    for (i = 0; i < ANIMAL_RECORD_COUNT; i++)
        animal_asleep[i] = 0;
}

/* The larger of two values. */
unsigned int walk_step_result_max(unsigned int current, unsigned int value)
{
    unsigned int first;
    unsigned int second;

    second = value;
    first = current;
    return std::max(first, second);
}

struct DoorStat {
    EventId door;
    GameStatId stat;
};

#define DOOR_STATS 15

struct DoorStatTable {
    DoorStat entries[DOOR_STATS];
};
/* The doors a building's stat opens: door (event id), stat. */
const DoorStatTable s_door_stats = {{
    {EVENT_DOOR_BARN, STAT_BARN_BUILT},
    {EVENT_DOOR_COOP, STAT_COOP_BUILT},
    {EVENT_DOOR_MAKER_SHED, STAT_MAKER_SHED_BUILT},
    {EVENT_DOOR_GREENHOUSE, STAT_GREENHOUSE_BUILT},
    {EVENT_DOOR_MIRABELLE_SHOP, STAT_MIRABELLE_SHOP_STAGE},
    {EVENT_DOOR_GANNON_SHOP, STAT_GANNON_SHOP_STAGE},
    {EVENT_DOOR_INN, STAT_INN_STAGE},
    {EVENT_DOOR_MANSION, STAT_MANSION_STAGE},
    {EVENT_DOOR_PIERRE_HOUSE, STAT_PIERRE_HOUSE_BUILT},
    {EVENT_DOOR_LANNA_HOUSE, STAT_LANNA_HOUSE_BUILT},
    {EVENT_DOOR_CAFE, STAT_CAFE_STAGE},
    {EVENT_DOOR_DINER, STAT_DINER_STAGE},
    {EVENT_DOOR_HOTEL, STAT_HOTEL_STAGE},
    {EVENT_DOOR_CHURCH, STAT_CHURCH_STAGE},
    {EVENT_DOOR_DENNY_HOUSE, STAT_DENNY_HOUSE_BUILT},
}};

/* Whether a map door is open: the doors of the buildings put up during the game wait for the
 * building's stat (built, or a development stage of 1 or more). */
bool is_animal_door_open(int door)
{
    unsigned int i;
    GameState *state;

    if (door >= 0 && door <= EVENT_DOOR_LAST) {
        DoorStatTable table = s_door_stats;
        state = GameState::instance();
        for (i = 0; i < DOOR_STATS; i++) {
            if (table.entries[i].door == door)
                return state->stat_get(table.entries[i].stat) >= 1u;
        }
        return true;
    }
    return false;
}

/* The player picks the animal up, or mounts the horse: the actor becomes the player's action object
 * (Player::animal_set), follows the player and is marked held (ANIMAL_MARK_HELD). A chick, a
 * chicken or the dog that is not held yet needs an empty toolbar slot. */
void AnimalActorBase::pick_up()
{
    Player *player = AnimalManager::instance()->scene->player;
    AnimalRecord *animal;

    if (player == 0)
        return;
    if (type == ANIMAL_CHICK || type == ANIMAL_CHICKEN || type == ANIMAL_DOG) {
        animal = record;
        if (animal->marks[ANIMAL_MARK_HELD] == 0) {
            if (player->toolbar_ctx.first_empty_slot() < 0)
                return;
        }
    }
    set_facing_from_player();
    pose.request(ANIMAL_POSE_STAND, facing, POSE_FRAMES_ENDLESS, 1);
    selector.select(BEHAVIOR_FOLLOW, 0);
    player_face_toward();
    player->animal_set(this);
    animal = record;
    if (animal == 0)
        return;
    animal->set_mark(ANIMAL_MARK_HELD);
}

/* An animal's name without a record, in the five languages. */
const char *const animal_unnamed_texts[] = {"No name", "Aucun nom", "Kein Name", "Nessun nome",
                                            "Sin nombre"};

/* Starts the script event `event` about this animal: the actor joins the script's actors, the event
 * is started on the field scene's script player, and the animal's name goes into the message text's
 * slot 0 (without a record, "No name", in English in every language). The icon above the animal
 * goes. */
void AnimalActorBase::action_event(EventId event)
{
    AnimalManager::s_instance->script_actors.adopt(this);
    AnimalManager::s_instance->scene->start_event(event, 0, 0, 0, 0, 0, 0, 0);
    MessageManager::instance()->slot_set(0, record != 0 ? record->name : animal_unnamed_texts[0]);
    icon_clear();
}

/* The minigame the animal has on offer: it becomes the active one (AnimalRecord::minigame_prepare)
 * and EVENT_ANIMAL_MINIGAME starts. Nothing without a record or an offer. */
void AnimalActorBase::minigame_event()
{
    if (record == 0)
        return;
    if (!record->has_minigame())
        return;
    record->minigame_prepare();
    action_event(EVENT_ANIMAL_MINIGAME);
}

struct FourFacings {
    int v[4];
};

const FourFacings animal_random_facings = {{FACING_DOWN, FACING_RIGHT, FACING_UP, FACING_LEFT}};

#define FACING_SHUFFLE_SWAPS 16 /* facing_random's swaps of the four directions */

/* A random facing the animal can step to; its own when it is shut in. */
int AnimalActorBase::facing_random()
{
    FourFacings table = animal_random_facings;
    u32 i;
    int first;
    int second;

    for (i = 0; (int)i < FACING_SHUFFLE_SWAPS; i++) {
        first = rand_range(0, 3);
        second = rand_range(0, 3);
        facing_swap(&table.v[first], &table.v[second]);
    }
    for (i = 0; i < DIRECTION_COUNT; i++) {
        if (step_allowed(table.v[i]))
            return table.v[i];
    }
    return facing;
}

void AnimalActorBase::facing_swap(int *first, int *second)
{
    int saved = *first;
    *first = *second;
    *second = saved;
}

const FourFacings animal_ranked_facings = {{FACING_DOWN, FACING_RIGHT, FACING_UP, FACING_LEFT}};

/* facing_select's ranks: how far a direction is from the bearing to the target. */
enum FacingRank { RANK_WITHIN_45, RANK_WITHIN_90, RANK_WITHIN_135, RANK_BEYOND };

/* The facing that turns the actor toward `target`: the free direction nearest to the target's
 * bearing, never (with `away_check`) the one behind the actor; its own facing when none is free. Of
 * two directions exactly 90 degrees off, a coin flip is meant to say which comes first. */
int AnimalActorBase::facing_select(VecFx32 *target, bool away_check)
{
    FourFacings order = animal_ranked_facings;
    /* the directions' angles as FX_Atan2Idx gives them: 0 = right, a quarter turn = down */
    u16 bearing[DIRECTION_COUNT] = {ANGLE_90, 0, ANGLE_270, ANGLE_180};
    u16 off[DIRECTION_COUNT];
    int ranked[DIRECTION_COUNT];
    u16 angle;
    u32 i;
    bool tie;
    int rank;

    angle = FX_Atan2Idx(target->z - pos()->z, target->x - pos()->x);
    for (i = 0; i < DIRECTION_COUNT; i++)
        ranked[i] = 0;
    tie = false;
    for (i = 0; i < DIRECTION_COUNT; i++) {
        off[i] = angle - bearing[i];
        if (off[i] > ANGLE_180)
            off[i] = ~off[i];
        if (off[i] < ANGLE_45) {
            rank = RANK_WITHIN_45;
        } else if (off[i] < ANGLE_90) {
            rank = RANK_WITHIN_90;
        } else if (off[i] == ANGLE_90) {
            /* BUG: for a target straight above or below, right comes out one short of ANGLE_90 or
             * left does (`~` instead of `-`), so the two get one rank and left replaces right. An
             * animal whose way up or down is blocked then steps left, or away from the target, but
             * never right. */
            rank = !tie ? RANK_WITHIN_90 : RANK_WITHIN_135;
            tie = true;
        } else if (off[i] < ANGLE_135) {
            rank = RANK_WITHIN_135;
        } else {
            rank = RANK_BEYOND;
        }
        ranked[rank] = order.v[i];
    }
    if (tie && rand_percent(50))
        facing_swap(&ranked[RANK_WITHIN_90], &ranked[RANK_WITHIN_135]);
    for (i = 0; i < DIRECTION_COUNT; i++) {
        if (away_check && ranked[i] == facing_opposite_table[facing])
            continue;
        if (step_allowed(ranked[i]))
            return ranked[i];
    }
    return facing;
}

/* Whether the animal can step toward `dir`: no door unless ignore_doors, nothing in the way. */
bool AnimalActorBase::step_allowed(int dir)
{
    FieldScene *scene = AnimalManager::instance()->scene;
    Map3d *map = scene->map3d;
    Ground *ground = scene->ground;
    Vec offset; /* a Vec, so `offset = step` copies as a block */
    Vec world;
    Vec step;
    int probe;
    bool allowed = true;
    int distance;

    if (map != 0) {
        if (ground != 0 && ground->point_in_area(pos()))
            distance = FX32_CONST(1.0999);
        else
            distance = FX32_CONST(4.5);
        step = vector_for_facing(dir, distance);
        offset = step;
        VEC_Add(pos(), &offset.vec, &world.vec);
        probe = map->script_event_under(&world.vec);
        if ((ignore_doors || probe < 0 || probe > EVENT_DOOR_LAST) &&
            !is_step_blocked(&offset.vec, 0))
            allowed = true;
        else
            allowed = false;
    }
    return allowed;
}

/* Whether `target` stands within `range` steps of `owner`; false without a target. */
bool AnimalActorBase::target_in_range(FieldObject *owner, FieldObject *target, int range)
{
    if (target != 0) {
        if (point_in_range(owner, target->pos(), range))
            return true;
    }
    return false;
}

/* Whether `point` lies within `range` steps (ANIMAL_RANGE_STEP) of `center`, on each axis. */
bool AnimalActorBase::point_in_range(FieldObject *center, VecFx32 *point, int range)
{
    RegionBox box = range_box_build(center, range);
    int x, z;

    z = point->z;
    x = point->x;
    if (box.left < x && x < box.right && box.top < z && z < box.bottom)
        return true;
    return false;
}

/* The box `range` steps (ANIMAL_RANGE_STEP) to each side of `center`. */
RegionBox AnimalActorBase::range_box_build(FieldObject *center, int range)
{
    fx32 radius = range * ANIMAL_RANGE_STEP;

    return RegionBox(center->pos()->x - radius, center->pos()->z - radius,
                     center->pos()->x + radius, center->pos()->z + radius);
}

/* Shows `icon` above the animal's head, until icon_clear when `endless`. */
void AnimalActorBase::icon_show(int icon, u8 endless)
{
    icon_clear();
    effect_spawn(icon, endless);
}

void AnimalActorBase::icon_hide()
{
    icon_clear();
}

/* The actor's first look: the type's effect height, sprite and shadow, a random facing (right or
 * left for a pregnant animal in its pen, else one of four) and the resting pose. */
void AnimalActorBase::pose_init()
{
    Facing start_facing;

    set_effect_height(animal_type_effect_heights[type]);
    sprite_load();
    shadow_load();
    start_facing = FACING_DOWN;
    if (record != 0 && record->is_pregnant(1)) {
        start_facing = rand_percent(50) ? FACING_RIGHT : FACING_LEFT;
    } else {
        switch (rand_range(DIRECTION_DOWN, DIRECTION_LEFT)) {
        case DIRECTION_DOWN:
            start_facing = FACING_DOWN;
            break;
        case DIRECTION_RIGHT:
            start_facing = FACING_RIGHT;
            break;
        case DIRECTION_UP:
            start_facing = FACING_UP;
            break;
        case DIRECTION_LEFT:
            start_facing = FACING_LEFT;
            break;
        }
    }
    pose.request(pose.rest_pose_take(), start_facing, 15, 1);
}

/* Loads the type's sprite, "<animal_sprite_dir><type name>.xbb". */
void AnimalActorBase::sprite_load()
{
    char path[ANIMAL_CELL_NAME_SIZE] = {0};

    strcat(path, animal_sprite_dir);
    strcat(path, animal_type_sprite_names[type]);
    strcat(path, ".xbb");
    cellset_create(path, animal_type_motion_cell_counts[type], 0, 0, 0);
}

/* Loads the type's shadow (animal_type_shadows): a cell from "<animal_sprite_dir><type
 * name>_shadow.xbb" (cell_shadow), an effect (shadow, its kind from animal_type_shadow_kinds), or
 * none. */
void AnimalActorBase::shadow_load()
{

    switch (animal_type_shadows[type]) {
    case ANIMAL_SHADOW_CELL: {
        char path[ANIMAL_CELL_NAME_SIZE] = {0};

        strcat(path, animal_sprite_dir);
        strcat(path, animal_type_sprite_names[type]);
        strcat(path, "_shadow");
        strcat(path, ".xbb");
        cell_shadow.create(path, 0);
        break;
    }
    case ANIMAL_SHADOW_EFFECT:
        shadow.spawn(animal_type_shadow_kinds[type], -4);
        break;
    }
}

/* Puts the shadow at the actor's position, on the ground: the effect, or the cell, whose
 * sequence count (8 or 4 facings) picks the facing's sequence. */
void AnimalActorBase::shadow_place()
{
    VecFx32 shadow_pos;
    int z;
    int sequence;

    z = pos()->z;
    shadow_pos.x = pos()->x;
    shadow_pos.y = 0;
    shadow_pos.z = z;
    switch (animal_type_shadows[type]) {
    case ANIMAL_SHADOW_CELL:
        switch (cell_shadow.sequence_count()) {
        case FACING_COUNT:
            sequence = eight_facing_sequences[facing];
            break;
        case DIRECTION_COUNT:
            sequence = four_facing_sequences[facing];
            break;
        default:
            sequence = 0;
            break;
        }
        cell_shadow.place(&shadow_pos, sequence);
        break;
    case ANIMAL_SHADOW_EFFECT:
        shadow.place(&shadow_pos);
        break;
    }
}

/* The first call of every AnimalActorBase::update: an animal on the Ranch (MAP_RANCH_AREA) or in a
 * greenhouse, not held, that stands on a spot which blocks a step (point_blocks_step) moves to a
 * random point of an area: in the greenhouse its one area, on the Ranch the area of its type (the
 * chickens, the cows and sheep, the dog and horse, the rest). */
void AnimalActorBase::blocked_spot_leave()
{
    u8 value; /* the map, then the held mark */
    Ground *ground;
    bool on_ranch;
    bool in_greenhouse;
    VecFx32 *here;

    if (record == 0)
        return;
    ground = AnimalManager::instance()->scene->ground;
    value = record->map_id;
    on_ranch = value == MAP_RANCH_AREA;
    in_greenhouse = value == MAP_GREENHOUSE_SMALL_ROOM || value == MAP_GREENHOUSE_XL_ROOM;
    value = record->marks[ANIMAL_MARK_HELD];
    if (ground == 0)
        return;
    if (!on_ranch && !in_greenhouse)
        return;
    if (value != 0)
        return;
    here = pos();
    if (!ground->point_in_area(here))
        return;
    if (!ground->point_blocks_step(here))
        return;

    RegionBox livestock_area(FX32_CONST(80), FX32_CONST(-55), FX32_CONST(100), FX32_CONST(-45));
    RegionBox chicken_area(FX32_CONST(10), FX32_CONST(-55), FX32_CONST(30), FX32_CONST(-45));
    RegionBox dog_horse_area(FX32_CONST(-9.4), FX32_CONST(122.1), FX32_CONST(2.1),
                             FX32_CONST(133.3));
    RegionBox ranch_area(FX32_CONST(-10), FX32_CONST(130), FX32_CONST(10), FX32_CONST(150));
    RegionBox greenhouse_area(FX32_CONST(-10), FX32_CONST(25), FX32_CONST(10), FX32_CONST(33));
    RegionBox *area;

    if (on_ranch) {
        switch (type) {
        case ANIMAL_CHICK:
        case ANIMAL_CHICKEN:
            area = &chicken_area;
            break;
        case ANIMAL_CALF:
        case ANIMAL_COW:
        case ANIMAL_COW_PREGNANT:
        case ANIMAL_LAMB:
        case ANIMAL_SHEEP:
        case ANIMAL_SHEEP_NAKED:
        case ANIMAL_SHEEP_PREGNANT:
            area = &livestock_area;
            break;
        case ANIMAL_DOG:
        case ANIMAL_HORSE:
            area = &dog_horse_area;
            break;
        default:
            area = &ranch_area;
            break;
        }
    } else {
        area = &greenhouse_area;
    }
    if (area == 0)
        return;

    s32 left = area->left >> FX32_SHIFT;
    s32 top = area->top >> FX32_SHIFT;
    s32 width = (area->right >> FX32_SHIFT) - left;
    s32 depth = (area->bottom >> FX32_SHIFT) - top;
    s32 x = (rand_range(0, width) + left) << FX32_SHIFT;
    s32 z = (rand_range(0, depth) + top) << FX32_SHIFT;
    VecFx32 dest = {x, 0, z};
    set_pos(&dest);
}

/* Ground's cell accessors (game/field/ground.hpp), which the original has in this file: a cell of
 * the map by its index, a mushroom log's from MUSHROOM_LOG_INDEX on. */
signed char Ground::cell_type_at(int index)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        GroundCell *extra = mushroom_logs;
        if (extra == 0)
            return -1;
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return -1;
        return extra[index - MUSHROOM_LOG_INDEX].type;
    } else {
        if (index >= 0 && index < cell_count)
            return cells[index].type;
        return -1;
    }
}

/* A cell's hit points: a breakable object's or mine rock's (GroundCellRock::hp), else a tree's
 * (GroundCellTree::hp). */
u32 Ground::cell_hp_at_index(int index)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        if (mushroom_logs == 0)
            return 0;
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return 0;
        return mushroom_logs[index - MUSHROOM_LOG_INDEX].tree.hp;
    }
    if (index < 0 || index >= cell_count)
        return 0;
    if (crop_type_is_break_object(cells[index].type))
        return cells[index].rock.hp;
    if (crop_type_is_mine_rock(cells[index].type))
        return cells[index].rock.hp;
    return cells[index].tree.hp;
}

/* The growth stage of ground cell `index` (or a mushroom log); 0 out of range. */
int Ground::cell_stage_at(int index)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        GroundCell *extra = mushroom_logs;
        if (extra == 0)
            return 0;
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return 0;
        return extra[index - MUSHROOM_LOG_INDEX].stage;
    }
    if (index >= 0 && index < cell_count)
        return cells[index].stage;
    return 0;
}

signed char Ground::cell_attr_at(int index)
{
    if (index >= MUSHROOM_LOG_INDEX) {
        GroundCell *extra = mushroom_logs;
        if (extra == 0)
            return 0;
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return 0;
        return extra[index - MUSHROOM_LOG_INDEX].attr;
    } else {
        if (index >= 0 && index < cell_count)
            return cells[index].attr;
        return 0;
    }
}

/* What stands on the cell under a point (a CropType), -1 when nothing does or there is no cell. */
int Ground::type_at_point(VecFx32 *point)
{
    int index = index_at_point(point);

    if (index >= MUSHROOM_LOG_INDEX) {
        if (mushroom_logs == 0)
            return -1;
        if (index >= MUSHROOM_LOG_INDEX + MUSHROOM_LOG_COUNT)
            return -1;
        return mushroom_logs[index - MUSHROOM_LOG_INDEX].type;
    }
    if (index < 0 || index >= cell_count)
        return -1;
    return cells[index].type;
}

/* Whether `index` is a cell of the map. */
bool Ground::is_cell_index_at(int index)
{
    return index >= 0 && index < cell_count;
}

/* The icon above the animal's head. While none is on show, the animal is not on the run from a hit
 * and no script moves it: the icon of the minigame it has on offer (AnimalRecord::minigame_icon),
 * else the sleep icon while it sleeps. An icon goes when its reason does. */
void AnimalActorBase::icon_update()
{
    if (!is_effect_alive()) {
        if (selector.is_current(BEHAVIOR_HIT))
            return;
        if (move.is_active())
            return;
        if (!minigame_icon_visible && record != 0 && record->has_minigame()) {
            icon_show(record->minigame_icon(), 1);
            minigame_icon_visible = true;
            sleep_icon_visible = false;
            return;
        }
        if (sleep_icon_visible)
            return;
        if (!pose.is_sleeping())
            return;
        icon_show(EFFECT_MENTALICON_08, 1);
        minigame_icon_visible = false;
        sleep_icon_visible = true;
        return;
    }

    if (minigame_icon_visible && record != 0 && !record->has_minigame()) {
        icon_clear();
        return;
    }
    if (!sleep_icon_visible)
        return;
    if (pose.is_sleeping())
        return;
    icon_clear();
}

/* After an animal's minigame: starts the minigame's own event (minigame_event_get), once no script
 * runs. */
void AnimalActorBase::minigame_result_event()
{
    if (record == 0)
        return;
    if (!record->has_minigame_result())
        return;
    if (AnimalManager::instance()->scene->is_running())
        return;
    action_event(minigame_event_get());
}

/* Takes the icon above the animal away. */
void AnimalActorBase::icon_clear()
{

    effect_release();
    minigame_icon_visible = false;
    sleep_icon_visible = false;
}

/* Whether the animals move: not while a text box or a menu is open. */
bool AnimalActorBase::can_act()
{
    AnimalManager *manager = AnimalManager::instance();

    if (!manager->scene->text_box->is_active()) {
        if (GameState::instance()->menu_lock != 1)
            return true;
    }
    return false;
}

AnimalPose::AnimalPose(AnimalActorBase *owner)
    : Behavior(owner), pose(-1), pending_pose(-1), frames_left(0), step_distance(0),
      walked_distance(0)
{
    step_clear();
}

AnimalPose::~AnimalPose()
{
}

void AnimalPose::update()
{
    walk();
    tick();
}

/* Shows `pose` facing `facing` for `frame_count` frames. A change between a lying and a standing
 * pose goes through ANIMAL_POSE_LIE_DOWN or _GET_UP first, with `pose` queued as pending; `restart`
 * restarts an unchanged pose. */
void AnimalPose::request(int pose, int facing, int frame_count, u8 restart)
{
    if (pose == -1)
        return;
    if (!has_pending_pose()) {
        if (!is_lying_pose(this->pose) && is_lying_pose(pose)) {
            pending_pose = pose;
            pose = ANIMAL_POSE_LIE_DOWN;
        } else if (is_lying_pose(this->pose) && !is_lying_pose(pose)) {
            pending_pose = pose;
            pose = ANIMAL_POSE_GET_UP;
        } else {
            pending_pose = -1;
        }
    } else {
        pending_pose = -1;
    }
    if (restart != 0 || pose != this->pose) {
        AnimalActorBase *owner = this->owner;
        owner->pose_cell_set(pose_sequence_get(pose), facing);
    } else {
        owner->set_facing(facing);
    }
    this->pose = pose;
    this->frames_left = frame_count;
    step_distance_set(pose_step_distance(pose));
    if (owner->record != 0) {
        u8 slot = owner->record->serial;
        animal_asleep[slot] = is_sleeping();
    }
    if (pose == ANIMAL_POSE_RUN) {
        int run_sequence = pose_sequence_get(ANIMAL_POSE_RUN);
        int walk_sequence = pose_sequence_get(ANIMAL_POSE_WALK);
        if (run_sequence == walk_sequence)
            owner->motion.cell->set_animation_speed(FX32_CONST(4));
    }
}

void AnimalPose::step_set(const VecFx32 *vec)
{
    step.x = vec->x;
    step.y = vec->y;
    step.z = vec->z;
    walked_distance_clear();
}

void AnimalPose::step_clear()
{
    step.z = 0;
    step.y = 0;
    step.x = 0;
    walked_distance_clear();
}

/* The step distance along the facing; a dragonfly flies twice as fast. */
void AnimalPose::step_distance_set(int value)
{
    AnimalType type;
    step_distance = value;
    walked_distance_clear();
    type = owner->type;
    if (type != ANIMAL_DRAGONFLY && type != ANIMAL_DRAGONFLY_RED)
        return;
    step_distance = FX_Mul(step_distance, FX32_CONST(2));
}

/* Turns the owner toward where this frame's step leads: the stored vector, or `step_distance` along
 * its facing. */
void AnimalPose::face_step()
{
    VecFx32 target = {0, 0, 0};
    int x;
    int y;
    int z;
    if (VEC_Mag(&step) > 0) {
        z = step.z;
        y = step.y;
        x = step.x;
        target.x = x;
        target.y = y;
        target.z = z;
    } else if (step_distance > 0) {
        const Vec &forward = owner->facing_vector(step_distance);
        target.x = forward.x;
        target.y = forward.y;
        target.z = forward.z;
    }
    if (VEC_Mag(&target) > 0) {
        VEC_Add(owner->pos(), &target, &target);
        owner->face_point(&target);
    }
}

/* This frame's step vector, as face_step computes it. */
PoseStep AnimalPose::step_vector()
{
    PoseStep vector = {0, 0, 0};
    int x;
    int y;
    int z;
    if (VEC_Mag(&step) > 0) {
        z = step.z;
        y = step.y;
        x = step.x;
        vector.vec.x = x;
        vector.vec.y = y;
        vector.vec.z = z;
    } else if (step_distance > 0) {
        const Vec &forward = owner->facing_vector(step_distance);
        vector.vec.x = forward.x;
        vector.vec.y = forward.y;
        vector.vec.z = forward.z;
    }
    return vector;
}

/* The pose has run its time, or its animation has ended. */
bool AnimalPose::is_done()
{
    bool done = true;
    if (owner->motion.cell->animation_active()) {
        if (frames_left > 0)
            done = false;
    }
    return done;
}

bool AnimalPose::step_pending()
{
    return VEC_Mag(&step) > 0 || step_distance > 0;
}

/* ANIMAL_POSE_SLEEP: the night idle choice (AnimalIdleBehavior::pose_select) and the Zzz effect go
 * with it. */
bool AnimalPose::is_sleeping()
{
    return pose == ANIMAL_POSE_SLEEP;
}

int AnimalPose::pose_step_distance(int pose)
{
    return animal_pose_info[pose].step_distance;
}

/* A lying mode (AnimalPoseInfo::lying) the owner's type has a lying pose for. */
bool AnimalPose::is_lying_pose(int pose)
{
    if (animal_pose_info[pose].lying != 0 && pose_sequence_get(ANIMAL_POSE_LYING) != -1)
        return true;
    return false;
}

/* The pose to rest in: asleep, once, for an animal that slept when it was last on the field
 * (animal_asleep), lying for a pregnant cow or sheep, else standing. */
AnimalPoseId AnimalPose::rest_pose_take()
{
    AnimalActorBase *owner = this->owner;
    if (owner->record != 0) {
        u8 slot = owner->record->serial;
        if (animal_asleep[slot] != 0) {
            animal_asleep[slot] = 0;
            return ANIMAL_POSE_SLEEP;
        }
    }
    switch (owner->type) {
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_SHEEP_PREGNANT:
        return ANIMAL_POSE_LYING;
    default:
        return ANIMAL_POSE_STAND;
    }
}

int AnimalPose::frames_left_get()
{
    return frames_left;
}

/* Walks the owner this frame: the queued step vector, or `step_distance` along its facing. Walking
 * along the facing, a blocked way turns the owner (its behavior picks the new facing; no turn stops
 * it); the way ahead is looked at again every 2.2 units, on the field every frame. */
void AnimalPose::walk()
{
    int distance;
    Ground *items = AnimalManager::instance()->scene->ground;
    VecFx32 walk = {0, 0, 0};
    PoseStep from;
    VecFx32 to;

    distance = step_distance;
    int x;
    int y;
    int z;

    if (VEC_Mag(&step) > 0) {
        z = step.z;
        y = step.y;
        x = step.x;
        walk.x = x;
        walk.y = y;
        walk.z = z;
        walked_distance_clear();
    } else if (distance > 0) {
        if (walked_distance <= 0 && !owner->step_allowed(owner->facing)) {
            AnimalBehavior *behavior = owner->selector.current_get();
            int facing = behavior != 0 ? behavior->turn_facing_select() : owner->facing_random();
            if (facing == owner->facing)
                distance = 0;
            else
                owner->set_facing(facing);
        }
        walked_distance += distance;
        if (walked_distance > FX32_CONST(2.2) || (items != 0 && items->point_in_area(owner->pos())))
            walked_distance_clear();
        const Vec &along = owner->facing_vector(distance);
        walk.x = along.x;
        walk.y = along.y;
        walk.z = along.z;
    } else {
        walked_distance_clear();
    }
    if (VEC_Mag(&walk) <= 0)
        return;
    from = *(PoseStep *)owner->pos();
    VEC_Add(&from.vec, &walk, &to);
    owner->set_pos(&to);
}

/* Starts the pending mode once the transition pose has run, else counts the shown pose down. */
void AnimalPose::tick()
{
    if (has_pending_pose()) {
        if (!is_done())
            return;
        commit_pending();
        return;
    }
    if (!owner->motion.cell->animation_active())
        return;
    if (frames_left == POSE_FRAMES_ENDLESS)
        return;
    frames_left -= 1;
    if (frames_left <= 0)
        frames_left = 0;
}

void AnimalPose::commit_pending()
{
    request(pending_pose, owner->facing, frames_left, 0);
}

bool AnimalPose::has_pending_pose()
{
    return pending_pose != -1;
}

int AnimalPose::pose_sequence_get(int slot)
{
    AnimalType row = owner->type;
    return animal_pose_sequences[row][slot];
}

void AnimalPose::walked_distance_clear()
{
    walked_distance = 0;
}

ActorMove::ActorMove(AnimalActorBase *owner, int x, int z)
    : Behavior(owner), active(0), target_x(x), target_z(z), step(0)
{
}

ActorMove::~ActorMove()
{
}

/* One frame toward the target, clamped to `step` on each axis. */
void ActorMove::update()
{
    VecFx32 delta = {0, 0, 0};
    delta.x = axis_step(position_x(), target_x, step);
    delta.z = axis_step(position_z(), target_z, step);
    if (VEC_Mag(&delta) > 0)
        pose_step_apply(&delta);
    else
        pose_step_clear();
}

void ActorMove::activate()
{
    active = true;
}

void ActorMove::deactivate()
{
    AnimalActorBase *owner;
    active = false;
    owner = this->owner;
    owner->pose.request(owner->pose.rest_pose_take(), owner->facing, 30, 0);
}

bool ActorMove::is_active()
{
    return active;
}

void ActorMove::set_type(u32 type)
{
    if (type >= ANIMAL_TYPE_COUNT)
        return;
    owner->type_set((AnimalType)type);
}

void ActorMove::set_position(int x, int z)
{
    FieldActor *owner = (FieldActor *)this->owner;
    VecFx32 *pos;
    pos = owner->pos();
    owner->set_xyz(x, pos->y, z);
    target_x = x;
    target_z = z;
}

void ActorMove::set_target_x(int x, int step)
{
    target_x = x;
    target_z = position_z();
    this->step = step;
}

void ActorMove::set_target_z(int z, int step)
{
    target_x = position_x();
    target_z = z;
    this->step = step;
}

void ActorMove::set_pose(unsigned int pose)
{
    AnimalActorBase *owner = this->owner;
    int checked_pose = -1;
    if (pose < ANIMAL_POSE_COUNT)
        checked_pose = pose;
    owner->pose.request(checked_pose, owner->facing, POSE_FRAMES_ENDLESS, 0);
    this->owner->pose.step_distance_set(0);
}

void ActorMove::set_facing(unsigned int facing)
{
    int checked_facing = 0;
    /* BUG: the bound is one short, so FACING_DOWN_LEFT falls back to FACING_DOWN like an
     * out-of-range facing: a script that turns an actor down-left sees it face down. */
    if (facing < FACING_DOWN_LEFT)
        checked_facing = facing;
    owner->set_facing(checked_facing);
}

void ActorMove::face_point(FieldObject *target)
{
    FieldActor *owner = (FieldActor *)this->owner;
    owner->face_point(target->pos());
}

void ActorMove::icon_show(int icon, u8 endless)
{
    owner->icon_show(icon, endless);
}

void ActorMove::icon_clear()
{
    owner->icon_hide();
}

bool ActorMove::effect_alive()
{
    return owner->is_effect_alive();
}

bool ActorMove::step_pending()
{
    return owner->pose.step_pending();
}

int ActorMove::position_x()
{
    return owner->pos()->x;
}

int ActorMove::position_z()
{
    return owner->pos()->z;
}

u8 ActorMove::record_serial_get()
{
    return owner->record->serial;
}

void ActorMove::pose_step_apply(const VecFx32 *delta)
{
    owner->pose.step_set(delta);
    owner->pose.step_distance_set(0);
}

void ActorMove::pose_step_clear()
{
    owner->pose.step_clear();
    owner->pose.step_distance_set(0);
}

int ActorMove::axis_step(int from, int to, int step)
{
    int delta = to - from;
    int step_abs = labs(step);
    int delta_abs = labs(delta);
    int result = delta;
    if (delta_abs >= step_abs)
        result = delta < 0 ? -step : step;
    return result;
}

BehaviorSelector::BehaviorSelector(AnimalActorBase *owner)
    : Behavior(owner), current(0), index(BEHAVIOR_IDLE)
{
    for (AnimalBehavior **slot = slots.begin(); slot != slots.end(); slot++)
        *slot = 0;
}

BehaviorSelector::~BehaviorSelector()
{
}

void BehaviorSelector::update()
{
    if (current != 0)
        current->update();
}

/* Puts `behavior` in slot `index`; when that slot runs, the running behavior stops and the new one
 * starts. */
void BehaviorSelector::assign(BehaviorSlot index, AnimalBehavior *behavior)
{
    if (slots[index] == behavior)
        return;
    if (is_current(index) && current != 0) {
        current->stop();
        current = behavior;
        behavior->start();
        this->index = index;
    }
    slots[index] = behavior;
}

/* Switches to slot `index`'s behavior; `restart` restarts the running one. */
void BehaviorSelector::select(BehaviorSlot index, int restart)
{
    AnimalBehavior *next = slots[index];
    if (current != 0 && restart == 0 && index == this->index)
        return;
    if (next == 0)
        return;
    if (current != 0)
        current->stop();
    current = next;
    next->start();
    this->index = index;
}

bool BehaviorSelector::is_current(BehaviorSlot index)
{
    return this->index == index;
}

AnimalBehavior *BehaviorSelector::current_get()
{
    return current;
}

AnimalIdleBehavior::AnimalIdleBehavior(AnimalActorBase *owner)
    : AnimalBehavior(owner), walking_to_food(0)
{
}

AnimalIdleBehavior::~AnimalIdleBehavior()
{
    walkers_remove();
}

void AnimalIdleBehavior::start()
{
    AnimalActorBase *owner = this->owner;
    owner->pose.request(owner->pose.rest_pose_take(), owner->facing, FRAMES_PER_SECOND, 0);
    walking_to_food = false;
}

void AnimalIdleBehavior::update()
{
    if (walking_to_food)
        walk_to_food();
    if (!owner->pose.is_done())
        return;
    walkers_remove();
    pose_select();
}

void AnimalIdleBehavior::stop()
{
    walkers_remove();
}

/* Walks to the animal's food and, within reach, plays the eating pose; on the Ranch it eats there
 * and then. With nothing to eat, on to the next pose. */
void AnimalIdleBehavior::walk_to_food()
{
    VecFx32 target;
    AnimalRecord *record;
    if (can_eat()) {
        owner->record->food_position_get(&target);
        if (VEC_Distance(owner->pos(), &target) <= FX32_CONST(5)) {
            owner->pose.request(ANIMAL_POSE_EAT, owner->facing, 2 * FRAMES_PER_SECOND, 0);
            record = owner->record;
            if (record->map_id == MAP_RANCH_AREA)
                record->eat();
            walking_to_food = false;
            return;
        }
        if (owner->pose.is_done())
            return;
        if (owner->pose.frames_left_get() % FRAMES_PER_SECOND == 0)
            owner->set_facing(owner->facing_select(&target, 1));
        return;
    }
    pose_select();
}

/* The hours that choose between animal_idle_pose_choices' day rows and its night rows (21:00 to
 * 5:59). */
#define ANIMAL_DAY_FIRST_HOUR 6
#define ANIMAL_NIGHT_FIRST_HOUR 21
#define POSE_FRAMES_TO_FOOD                                                                        \
    999 /* the walk to the food: at 0.25 a frame about 250 units, less than the longest way */

/* Draws the owner's next idle pose: a weighted choice from animal_idle_pose_choices by its type,
 * the hour and its health. IDLE_WALK_TO_FOOD walks it to its grass patch or feeder when it can eat
 * (walk_to_food takes over). The dog and the horse mind where they are: in a building they do not
 * run, away from the ranch they stand still, and on the Ranch the dog barks or walks about while a
 * wild dog is out. */
void AnimalIdleBehavior::pose_select()
{
    const IdlePoseChoice *choices;
    bool elsewhere, indoors, scared;
    AnimalRecord *record = owner->record;
    AnimalType type = owner->type;
    int hour = game_clock_get()->hour;
    int night;
    if (hour >= ANIMAL_DAY_FIRST_HOUR && hour < ANIMAL_NIGHT_FIRST_HOUR)
        night = 0;
    else
        night = 1;
    int sick = record != 0 && record->is_sick();
    choices = animal_idle_pose_choices[type][night][sick];
    bool is_dog = false;
    if (record != 0 && type == ANIMAL_DOG)
        is_dog = true;
    bool is_horse = false;
    if (record != 0 && type == ANIMAL_HORSE)
        is_horse = true;
    scared = indoors = elsewhere = 0;
    bool walk_to_eat = can_eat();

    if (is_dog || is_horse) {
        switch (record->map_id) {
        case MAP_RANCH_AREA:
            if (is_dog && GameState::instance()->wild_dog_is_prowling())
                scared = 1;
            break;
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
            indoors = 1;
            break;
        default:
            elsewhere = 1;
            break;
        }
        if (record->map_id != MAP_STABLE_ROOM)
            walk_to_eat = false;
    }
    /* BUG: an animal in the Stable is allowed to walk to its food, but the Stable is also
     * `indoors`, which forbids it: unlike the barn's and the coop's animals, the dog and the horse
     * never walk to their full feeder. The night feeds them all the same. */
    if (elsewhere || indoors || scared)
        walk_to_eat = false;
    if (!walkers_have_room())
        walk_to_eat = false;

    int pose = -1;
    int count = 0;
    int facing = owner->facing;
    u32 roll = rand_range(0, 99);
    u32 total = 0;
    for (u32 i = 0; i < IDLE_CHOICES; i++) {
        total += choices[i].weight;
        if (roll < total) {
            pose = animal_idle_pose_modes[i];
            if (i == IDLE_WALK_TO_FOOD && walk_to_eat) {
                VecFx32 target;
                record->food_position_get(&target);
                facing = owner->facing_select(&target, 1);
                count = POSE_FRAMES_TO_FOOD;
                walking_to_food = true;
            } else {
                count = idle_frames_roll(choices[i].delay_level);
                walking_to_food = false;
            }
            break;
        }
    }

    if (elsewhere) {
        switch (pose) {
        case ANIMAL_POSE_WALK:
        case ANIMAL_POSE_RUN:
            pose = ANIMAL_POSE_STAND;
            count = idle_frames_roll(IDLE_DELAY_1_3S);
            break;
        }
    } else if (indoors) {
        if (pose == ANIMAL_POSE_RUN)
            pose = ANIMAL_POSE_WALK;
    } else if (scared) {
        if (rand_percent(50)) {
            pose = ANIMAL_POSE_EAT;
            count = 60;
        } else {
            pose = ANIMAL_POSE_WALK;
            count = idle_frames_roll(IDLE_DELAY_3_5S);
        }
    }

    if (owner->pose.pose_step_distance(pose) > 0) {
        if (!walkers_have_room())
            pose = ANIMAL_POSE_STAND;
        else
            walkers_add();
    } else {
        walkers_remove();
    }
    if (!walking_to_food) {
        if (owner->pose.pose_step_distance(pose) > 0)
            facing = owner->facing_random();
        else
            facing = owner->facing;
    }
    owner->pose.request(pose, facing, count, 0);
}

/* A random length for a pose, in frames, by its IdleDelayLevel. */
int AnimalIdleBehavior::idle_frames_roll(int level)
{
    int delay_min;
    int delay_max;
    switch (level) {
    case IDLE_DELAY_1_3S:
        delay_min = 1;
        delay_max = 3;
        break;
    case IDLE_DELAY_2_4S:
        delay_min = 2;
        delay_max = 4;
        break;
    case IDLE_DELAY_3_5S:
        delay_min = 3;
        delay_max = 5;
        break;
    case IDLE_DELAY_5_10S:
        delay_min = 5;
        delay_max = 10;
        break;
    case IDLE_DELAY_10_15S:
        delay_min = 10;
        delay_max = 15;
        break;
    case IDLE_DELAY_15_20S:
        delay_min = 15;
        delay_max = 20;
        break;
    default:
        delay_min = 0;
        delay_max = 0;
        break;
    }
    return rand_range(delay_min, delay_max) * FRAMES_PER_SECOND;
}

bool AnimalIdleBehavior::can_eat()
{
    AnimalRecord *record = owner->record;
    if (record != 0 && record->can_eat())
        return true;
    return false;
}

void AnimalIdleBehavior::walkers_add()
{
    animal_idle_walkers.actors.insert(owner);
}

void AnimalIdleBehavior::walkers_remove()
{
    animal_idle_walkers.actors.remove(owner);
}

bool AnimalIdleBehavior::walkers_have_room()
{
    return !animal_idle_walkers.actors.is_full();
}

AnimalHitBehavior::AnimalHitBehavior(AnimalActorBase *owner)
    : AnimalBehavior(owner), mode(MODE_REACT), runs_left(0)
{
}

AnimalHitBehavior::~AnimalHitBehavior()
{
}

void AnimalHitBehavior::start()
{
    runs_left = rand_range(4, 5);
    set_mode(MODE_REACT);
}

void AnimalHitBehavior::update()
{
    switch (mode) {
    case MODE_REACT:
        react_update();
        break;
    case MODE_RUN_ABOUT:
        run_about_update();
        break;
    }
}

void AnimalHitBehavior::stop()
{
    owner->motion.cell->set_animation_speed(FX32_ONE);
    owner->icon_hide();
}

void AnimalHitBehavior::set_mode(Mode mode)
{
    this->mode = mode;
    switch (mode) {
    case MODE_REACT:
        react_start();
        break;
    case MODE_RUN_ABOUT:
        run_about_start();
        break;
    }
}

void AnimalHitBehavior::react_start()
{
    AnimalActorBase *actor;
    owner->icon_show(EFFECT_MENTALICON_02, 0);
    owner->cry_play();
    actor = owner;
    actor->pose.request(actor->pose.rest_pose_take(), actor->facing, FRAMES_PER_SECOND, 0);
}

void AnimalHitBehavior::react_update()
{
    if (can_run_about()) {
        if (!owner->pose.is_done())
            return;
        set_mode(MODE_RUN_ABOUT);
    } else {
        if (owner->is_effect_alive())
            return;
        owner->selector.select(BEHAVIOR_IDLE, 0);
    }
}

void AnimalHitBehavior::run_about_start()
{
    int length;
    owner->icon_show(EFFECT_MENTALICON_23, 1);
    length = rand_range(2, 3) * FRAMES_PER_SECOND;
    owner->pose.request(ANIMAL_POSE_RUN, owner->facing_random(), length, 0);
}

void AnimalHitBehavior::run_about_update()
{
    if (!owner->pose.is_done())
        return;
    if (--runs_left > 0) {
        set_mode(MODE_RUN_ABOUT);
        return;
    }
    owner->selector.select(BEHAVIOR_IDLE, 0);
}

/* A pregnant animal stays where it is. */
bool AnimalHitBehavior::can_run_about()
{
    AnimalRecord *record = owner->record;
    return record == 0 || !record->is_pregnant(1);
}

AnimalFollowBehavior::AnimalFollowBehavior(AnimalActorBase *owner) : AnimalBehavior(owner), pose(-1)
{
}

AnimalFollowBehavior::~AnimalFollowBehavior()
{
    followers_remove();
}

void AnimalFollowBehavior::start()
{
}

void AnimalFollowBehavior::update()
{
    PoseStep step;
    AnimalRecord *record;
    bool held;
    owner->pose.face_step();
    if (pose != -1) {
        record = owner->record;
        held = record != 0 && record->marks[ANIMAL_MARK_HELD] != 0;
        step = owner->pose.step_vector();
        if (!held && VEC_Mag(&step.vec) > 0) {
            VEC_Add(owner->pos(), &step.vec, &step.vec);
            owner->face_point(&step.vec);
            followers_add();
        } else {
            owner->set_facing_from_player();
        }
        owner->pose.request(pose, owner->facing, POSE_FRAMES_ENDLESS, 0);
    }
    touch_notify();
}

void AnimalFollowBehavior::stop()
{
    owner->pose.step_clear();
    set_pose(-1);
    followers_remove();
}

void AnimalFollowBehavior::set_pose(int pose)
{
    this->pose = pose;
}

bool AnimalFollowBehavior::followers_admit()
{
    return !animal_followers.actors.is_full() || animal_followers.actors.contains(owner);
}

void AnimalFollowBehavior::touch_notify()
{
    Player *target;
    if (!owner->touch_result)
        return;
    target = AnimalManager::instance()->scene->player;
    if (target == 0)
        return;
    target->animal_follow_step_touch_noop();
}

void AnimalFollowBehavior::followers_add()
{
    animal_followers.actors.insert(owner);
}

void AnimalFollowBehavior::followers_remove()
{
    animal_followers.actors.remove(owner);
}

AnimalApproachBehavior::AnimalApproachBehavior(AnimalActorBase *owner)
    : AnimalBehavior(owner), target(0), countdown(0)
{
    int y;
    int z;
    z = owner->pos()->z;
    y = owner->pos()->y;
    destination.x = owner->pos()->x;
    destination.y = y;
    destination.z = z;
}

AnimalApproachBehavior::~AnimalApproachBehavior()
{
}

void AnimalApproachBehavior::start()
{
    AnimalRecord *record;
    walk_toward();
    record = owner->record;
    if (record == 0)
        return;
    set_countdown(record->approach_frames());
}

void AnimalApproachBehavior::update()
{
    AnimalActorBase *owner;
    bool arrived;
    owner = this->owner;
    arrived = AnimalActorBase::point_in_range(owner, destination_get(), 1);
    owner = this->owner;
    if (arrived) {
        owner->approach_arrived();
        return;
    }
    if (owner->pose.is_done()) {
        walk_toward();
        return;
    }
    countdown -= 1;
    if (countdown < 0)
        this->owner->selector.select(BEHAVIOR_IDLE, 0);
}

void AnimalApproachBehavior::stop()
{
}

int AnimalApproachBehavior::turn_facing_select()
{
    AnimalActorBase *owner = this->owner;
    return owner->facing_select(destination_get(), 0);
}

void AnimalApproachBehavior::set_target(FieldObject *target)
{
    this->target = target;
}

void AnimalApproachBehavior::set_destination(const VecFx32 *pos)
{
    int z = pos->z;
    int y = pos->y;
    int x = pos->x;
    destination.x = x;
    destination.y = y;
    destination.z = z;
}

void AnimalApproachBehavior::set_countdown(int count)
{
    countdown = count;
}

VecFx32 *AnimalApproachBehavior::destination_get()
{
    if (target == 0)
        return &destination;
    return target->pos();
}

void AnimalApproachBehavior::walk_toward()
{
    AnimalActorBase *owner = this->owner;
    int facing = owner->facing_select(destination_get(), 1);
    this->owner->pose.request(ANIMAL_POSE_WALK, facing, 30, 0);
}

/* A held animal draws in front of the player, and has no shadow of its own. */
void AnimalActorBase::held_draw_update()
{
    AnimalType animal_type = type;
    AnimalRecord *animal = record;
    PlayerUser *player;
    VecFx32 *player_pos;
    VecFx32 *here;
    Cell *cell;

    if (animal_type != ANIMAL_CHICK && animal_type != ANIMAL_CHICKEN && animal_type != ANIMAL_DOG) {
        return;
    }
    if (animal == 0) {
        return;
    }
    if (animal->marks[ANIMAL_MARK_HELD] != 0) {
        cell = this->motion.cell;
        cell->set_z(cell->world_z + FX32_CONST(4));
        player = AnimalManager::instance()->scene->player;
        if (player != 0) {
            player_pos = player->pos();
            here = pos();
            if (player_pos->x == here->x) {
                player = AnimalManager::instance()->scene->player;
                player_pos = player->pos();
                here = pos();
                if (player_pos->z == here->z) {
                    shadow.hide();
                    cell_shadow.hide();
                    return;
                }
            }
        }
        shadow.show();
        cell_shadow.show();
        return;
    } else {
        shadow.show();
        cell_shadow.show();
    }
}

/* Unused: nothing reads or writes it. */
static int unk_0216A4B4;
