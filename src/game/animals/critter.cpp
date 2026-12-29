/* The field critters: butterflies, cicadas, fireflies, dragonflies and frogs, the AnimalActorBase
 * actors of ANIMAL_BUTTERFLY to ANIMAL_FROG, and the behavior each drives
 * (game/animals/critter.hpp). */
#include "game/animals/critter.hpp"

#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>

#include "common/animal_types.hpp"
#include "common/map_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/animal_actor.hpp"
#include "game/animals/animal_manager.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/field/Game.hpp"
#include "game/field/map3d.hpp"

#include "system/math/random.hpp"

// --------------------
// DATA
// --------------------

const SecondsRange FireflyBehavior::flight_times[3] = {{5, 10}, {5, 10}, {0, 0}};
const SecondsRange FireflyBehavior::rest_times[3] = {{5, 10}, {15, 20}, {15, 20}};

// --------------------
// FUNCTIONS
// --------------------

Butterfly::Butterfly(int x, int z) : AnimalActorBase(ANIMAL_BUTTERFLY, x, z), behavior(this)
{
    selector.assign(BEHAVIOR_IDLE, &behavior);
    selector.select(BEHAVIOR_IDLE, 0);
    ignores_field_cells = 1;
}

Butterfly::~Butterfly()
{
}

ButterflyBehavior::ButterflyBehavior(AnimalActorBase *owner) : AnimalBehavior(owner), target(0)
{
    last_position_store();
}

ButterflyBehavior::~ButterflyBehavior()
{
}

void ButterflyBehavior::start()
{
}

void ButterflyBehavior::update()
{
    int count, facing;

    if (at_target()) {
        count = rand_range(5, 10) * FRAMES_PER_SECOND;
        owner->pose.request(ANIMAL_POSE_STAND, owner->facing, count, 0);
        target = 0;
    } else if (owner->pose.is_done() || target_behind()) {
        count = rand_range(3, 5) * FRAMES_PER_SECOND;
        target_clear();
        if (target)
            facing = owner->facing_select(target, 1);
        else
            facing = owner->facing_random();
        owner->pose.request(ANIMAL_POSE_WALK, facing, count, 0);
    }
    last_position_store();
}

void ButterflyBehavior::stop()
{
}

void ButterflyBehavior::target_clear()
{
    target = 0;
}

void ButterflyBehavior::last_position_store()
{
    VecFx32 *pos = owner->pos();
    VEC_Set(&last_position, pos->x, pos->y, pos->z);
}

bool ButterflyBehavior::at_target()
{
    bool result = false;

    if (target != 0)
        result = owner->pos()->x == target->x && owner->pos()->z == target->z;
    return result;
}

/* Despite its name true for a target ahead, as `moved` points back the way the butterfly came.
 * Nothing sets a target. */
bool ButterflyBehavior::target_behind()
{
    VecFx32 moved;
    VecFx32 ahead;
    VecFx32 *pos;
    bool behind = false;

    if (target != 0) {
        if (at_target()) {
            behind = true;
        } else {
            pos = owner->pos();
            VEC_Subtract(&last_position, pos, &moved);
            VEC_Normalize(&moved, &moved);
            VEC_Subtract(target, pos, &ahead);
            VEC_Normalize(&ahead, &ahead);
            behind = VEC_DotProduct(&moved, &ahead) < 0;
        }
    }
    return behind;
}

Cicada::Cicada(int x, int z) : AnimalActorBase(ANIMAL_CICADA, x, z), behavior(this)
{
    Map3d *map;
    MapId map_id;
    int lift;

    selector.assign(BEHAVIOR_IDLE, &behavior);
    selector.select(BEHAVIOR_IDLE, 0);
    ignores_field_cells = 1;
    map = AnimalManager::instance()->scene->map3d;
    if (map != 0) {
        map_id = map->type;
        {
            VecFx32 pos = {0, 0, 0};
            lift = (map_id == MAP_JUNGLE_AREA) ? FX32_CONST(20) : FX32_CONST(8);
            pos.z = z;
            /* Three spawn points of critter_maps_cicada, known by their z, sit at another
             * height. */
            if (map_id == MAP_RICE_FIELD_AREA && z == FX32_CONST(-66.5))
                lift = FX32_CONST(12);
            if (map_id == MAP_FOREST_AREA && z == FX32_CONST(47))
                lift = FX32_CONST(20);
            if (map_id == MAP_FOREST_AREA && z == FX32_CONST(120))
                lift = FX32_CONST(12);
            pos.x = x;
            pos.y += lift;
            pos.z += lift;
            set_pos(&pos);
        }
    }
}

Cicada::~Cicada()
{
}

CicadaBehavior::CicadaBehavior(AnimalActorBase *owner) : AnimalBehavior(owner)
{
}

CicadaBehavior::~CicadaBehavior()
{
}

void CicadaBehavior::start()
{
    owner->pose.request(ANIMAL_POSE_STAND, owner->facing, POSE_FRAMES_ENDLESS, 0);
}

void CicadaBehavior::update()
{
    AnimalManager::instance()->critter_sound_play(STRM_CICADA, 120);
}

void CicadaBehavior::stop()
{
}

Firefly::Firefly(int x, int z) : AnimalActorBase(ANIMAL_FIREFLY, x, z), behavior(this)
{
    selector.assign(BEHAVIOR_IDLE, &behavior);
    selector.select(BEHAVIOR_IDLE, 0);
    ignores_field_cells = 1;
}

Firefly::~Firefly()
{
}

FireflyBehavior::FireflyBehavior(AnimalActorBase *owner)
    : AnimalBehavior(owner), timer(0), heading(0), sway_phase(0), speed(0)
{
    variant = rand_range(0, 2);
    owner->current_cell_sequence_set(variant);
}

FireflyBehavior::~FireflyBehavior()
{
}

void FireflyBehavior::start()
{
}

void FireflyBehavior::update()
{
    if (speed > 0)
        fly_step();
    else
        rest_step();
}

void FireflyBehavior::stop()
{
}

/* One step of the flight: the direction sways round `heading` by up to an eighth of a turn. When
 * the flight's time is up the firefly slows down, and then rests. */
void FireflyBehavior::fly_step()
{
    sway_phase += FIREFLY_SWAY_PHASE_STEP;
    sway_phase = (u16)sway_phase;
    const fx16 sway = FX_SinIdx(sway_phase);
    const fx32 step_length = speed;
    const s32 offset = FX_Mul(sway, FX32_CONST(8192)) >> FX32_SHIFT;
    const int angle = (u16)(heading + offset);
    VecFx32 step;
    VEC_Set(&step, FX_Mul(step_length, FX_SinIdx(angle)), 0, FX_Mul(step_length, FX_CosIdx(angle)));
    owner->pose.step_set(&step);
    if (--timer >= 0)
        return;
    if ((speed -= FIREFLY_SPEED_DECAY) >= 0)
        return;
    timer = rand_range(rest_times[variant].min, rest_times[variant].max) * FRAMES_PER_SECOND;
    speed = 0;
    owner->pose.step_clear();
}

void FireflyBehavior::rest_step()
{
    if (--timer >= 0)
        return;
    timer = rand_range(flight_times[variant].min, flight_times[variant].max) * FRAMES_PER_SECOND;
    heading = rand_range(0, 0xffff);
    speed = FX32_CONST(0.125);
}

Dragonfly::Dragonfly(int red, int x, int z)
    : AnimalActorBase(red == 0 ? ANIMAL_DRAGONFLY : ANIMAL_DRAGONFLY_RED, x, z), behavior(this)
{
    selector.assign(BEHAVIOR_IDLE, &behavior);
    selector.select(BEHAVIOR_IDLE, 0);
    ignores_field_cells = 1;
}

Dragonfly::~Dragonfly()
{
}

DragonflyBehavior::DragonflyBehavior(AnimalActorBase *owner) : AnimalBehavior(owner)
{
}

DragonflyBehavior::~DragonflyBehavior()
{
}

void DragonflyBehavior::start()
{
}

void DragonflyBehavior::update()
{
    AnimalActorBase *actor;
    int count;

    actor = owner;
    if (!actor->pose.is_done())
        return;
    count = rand_range(30, 60);
    if (owner->pose.step_pending()) {
        actor = owner;
        actor->pose.request(ANIMAL_POSE_WALK, actor->facing, count, 0);
        owner->pose.step_distance_set(0);
        return;
    }
    actor = owner;
    actor->pose.request(ANIMAL_POSE_WALK, actor->facing_random(), count, 0);
}

void DragonflyBehavior::stop()
{
}

Frog::Frog(int x, int z) : AnimalActorBase(ANIMAL_FROG, x, z), behavior(this)
{
    selector.assign(BEHAVIOR_IDLE, &behavior);
    selector.select(BEHAVIOR_IDLE, 0);
    ignores_field_cells = 1;
}

Frog::~Frog()
{
}

FrogBehavior::FrogBehavior(AnimalActorBase *owner) : AnimalBehavior(owner)
{
}

FrogBehavior::~FrogBehavior()
{
}

void FrogBehavior::start()
{
}

void FrogBehavior::update()
{
    AnimalActorBase *actor;
    int count;

    actor = owner;
    if (!actor->pose.is_done())
        return;
    count = rand_range(3, 5) * FRAMES_PER_SECOND;
    if (owner->pose.step_pending()) {
        actor = owner;
        actor->pose.request(ANIMAL_POSE_STAND, actor->facing, count, 0);
        return;
    }
    actor = owner;
    actor->pose.request(ANIMAL_POSE_WALK, actor->facing_random(), count, 0);
}

void FrogBehavior::stop()
{
}
