/* field_actor_step.cpp: the field actors' (FieldActor) facing, effect and step helpers, the
 * step's check against the field's cells, and the facing's animation sequence. */
#include "game/animals/field_actor_step.hpp"

#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>

#include "common/facing.hpp"
#include "common/object_manager.hpp"

#include "game/animals/animal_behavior.hpp"
#include "game/animals/field_actor.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// CONSTANTS
// --------------------

/* FieldActor::field_cell_blocks_step's four neighbors of the actor, in its offset tables' order. */
enum StepSide {
    STEP_SIDE_LEFT,  /* -x */
    STEP_SIDE_UP,    /* -z */
    STEP_SIDE_RIGHT, /* +x */
    STEP_SIDE_DOWN,  /* +z */
    STEP_SIDE_COUNT,
};

// --------------------
// DATA
// --------------------

/* The facing tables: the facing for an angle rounded to the nearest eighth or quarter turn (the
 * actors drawn in 8 or 4 facings), and each facing's animation sequence for the actors drawn in 8
 * or 4 facings. */
const int facing_by_angle_eighths[FACING_COUNT] = {
    /* 0 */ FACING_RIGHT,
    /* 1 eighth of a turn */ FACING_DOWN_RIGHT,
    /* 2 eighths */ FACING_DOWN,
    /* 3 eighths */ FACING_DOWN_LEFT,
    /* 4 eighths */ FACING_LEFT,
    /* 5 eighths */ FACING_UP_LEFT,
    /* 6 eighths */ FACING_UP,
    /* 7 eighths */ FACING_UP_RIGHT,
};
const int facing_opposite_table[FACING_COUNT] = {
    /* FACING_DOWN */ FACING_UP,
    /* FACING_DOWN_RIGHT */ FACING_UP_LEFT,
    /* FACING_RIGHT */ FACING_LEFT,
    /* FACING_UP_RIGHT */ FACING_DOWN_LEFT,
    /* FACING_UP */ FACING_DOWN,
    /* FACING_UP_LEFT */ FACING_DOWN_RIGHT,
    /* FACING_LEFT */ FACING_RIGHT,
    /* FACING_DOWN_LEFT */ FACING_UP_RIGHT,
};
const int facing_by_angle_quarters[DIRECTION_COUNT] = {
    /* 0 */ FACING_RIGHT,
    /* 1 quarter of a turn */ FACING_DOWN,
    /* 2 quarters */ FACING_LEFT,
    /* 3 quarters */ FACING_UP,
};
/* Each of the four facings turned a quarter; nothing reads it. */
const int direction_quarter_turn_table[DIRECTION_COUNT] = {3, 0, 1, 2};
const int four_facing_sequences[FACING_COUNT] = {
    /* FACING_DOWN */ 0,
    /* FACING_DOWN_RIGHT */ 0,
    /* FACING_RIGHT */ 3,
    /* FACING_UP_RIGHT */ 3,
    /* FACING_UP */ 2,
    /* FACING_UP_LEFT */ 2,
    /* FACING_LEFT */ 1,
    /* FACING_DOWN_LEFT */ 1,
};
const int eight_facing_sequences[FACING_COUNT] = {
    /* FACING_DOWN */ 0,
    /* FACING_DOWN_RIGHT */ 7,
    /* FACING_RIGHT */ 6,
    /* FACING_UP_RIGHT */ 5,
    /* FACING_UP */ 4,
    /* FACING_UP_LEFT */ 3,
    /* FACING_LEFT */ 2,
    /* FACING_DOWN_LEFT */ 1,
};
/* The eight facings, each turned a quarter; nothing reads it. */
const int facing_quarter_turn_table[FACING_COUNT] = {
    /* FACING_DOWN */ FACING_LEFT,
    /* FACING_DOWN_RIGHT */ FACING_DOWN_LEFT,
    /* FACING_RIGHT */ FACING_DOWN,
    /* FACING_UP_RIGHT */ FACING_DOWN_RIGHT,
    /* FACING_UP */ FACING_RIGHT,
    /* FACING_UP_LEFT */ FACING_UP_RIGHT,
    /* FACING_LEFT */ FACING_UP,
    /* FACING_DOWN_LEFT */ FACING_UP_LEFT,
};

// --------------------
// FUNCTIONS
// --------------------

/* Face the way the player faces. The player's facing_direction counts the eight directions the
 * other way round, so the table translates it. */
void FieldActor::set_facing_from_player()
{
    PlayerUser *player = field_scene()->player;

    if (player == 0)
        return;
    int player_facing_to_actor[FACING_COUNT] = {0, 7, 6, 5, 4, 3, 2, 1};
    set_facing(player_facing_to_actor[player->facing_direction]);
}

/* Replace the actor's effect with a new one, EffectManager's `id`, at the actor's position (-1:
 * none). */
void FieldActor::effect_spawn(int id, unsigned char endless)
{
    if (effect != 0)
        effect_release();
    if (id == -1)
        return;
    EffectManager *manager = EffectManager::instance();
    VecFx32 *x = pos();
    VecFx32 *y = pos();
    VecFx32 *z = pos();
    effect = manager->spawn(id, x->x, y->y, z->z, 2, endless, 0, 0);
}

/* Release the actor's effect (the effect pool deletes it on its next update). */
void FieldActor::effect_release()
{
    Effect *current = effect;

    if (current == 0)
        return;
    current->release = 1;
    effect = 0;
}

/* Is the actor's effect still alive in the effect manager? */
bool FieldActor::is_effect_alive()
{
    return EffectManager::instance()->is_alive(effect);
}

/* Keep the effect's cell at the actor, at height (effect_height + y) << 12, depth 2; or forget an
 * effect that has died. The actor's y is already fx32 and is shifted too, so the height is right
 * only at y 0. */
void FieldActor::effect_update()
{
    if (is_effect_alive()) {
        Cell *cell = effect->get_cell();
        VecFx32 *x = pos();
        VecFx32 *y = pos();
        VecFx32 *z = pos();
        cell->set_world_position(x->x, (effect_height + y->y) << 12, z->z);
        cell = effect->get_cell();
        cell->set_depth(2);
    } else {
        effect = 0;
    }
}

void FieldActor::set_effect_height(int height)
{
    effect_height = height;
}

/* The step of `length` the actor's facing points along. */
Vec FieldActor::facing_vector(int length)
{
    return vector_for_facing(facing, length);
}

/* The step of `length` along `facing` (FACING_DOWN = +z, then counterclockwise on the screen). */
Vec FieldActor::vector_for_facing(int facing, int length)
{
    Vec step;

    step.z = 0;
    step.y = 0;
    step.x = 0;
    switch (facing) {
    case FACING_DOWN:
        step.z = length;
        break;
    case FACING_RIGHT:
        step.x = length;
        break;
    case FACING_UP:
        step.z = -length;
        break;
    case FACING_LEFT:
        step.x = -length;
        break;
    case FACING_DOWN_RIGHT: {
        const Vec &diagonal = vector_from_angle(ANGLE_45, length);
        step.x = diagonal.x;
        step.y = diagonal.y;
        step.z = diagonal.z;
        break;
    }
    case FACING_UP_RIGHT: {
        const Vec &diagonal = vector_from_angle(ANGLE_135, length);
        step.x = diagonal.x;
        step.y = diagonal.y;
        step.z = diagonal.z;
        break;
    }
    case FACING_UP_LEFT: {
        const Vec &diagonal = vector_from_angle(ANGLE_225, length);
        step.x = diagonal.x;
        step.y = diagonal.y;
        step.z = diagonal.z;
        break;
    }
    case FACING_DOWN_LEFT: {
        const Vec &diagonal = vector_from_angle(ANGLE_315, length);
        step.x = diagonal.x;
        step.y = diagonal.y;
        step.z = diagonal.z;
        break;
    }
    }
    return step;
}

/* (sin, 0, cos) of `angle` scaled by `length`, rounded: angle 0 points along +z (FACING_DOWN). */
Vec FieldActor::vector_from_angle(int angle, int length)
{
    long long x = (long long)length * FX_SinIdx(angle) + FX32_HALF;
    long long z = (long long)length * FX_CosIdx(angle) + FX32_HALF;
    Vec step;

    step.x = (int)((unsigned long long)x >> FX32_SHIFT);
    step.y = 0;
    step.z = (int)((unsigned long long)z >> FX32_SHIFT);
    return step;
}

/* Is `step` (its length is the step distance) blocked? A zero length is not. When a field cell
 * blocks it (FieldActor::field_cell_blocks_step) `out` gets the actor's position; otherwise a point
 * in a field area is never blocked, and Map3d::ray_hit decides (on a map hit `out` gets (0, 0,
 * 0)). */
bool FieldActor::is_step_blocked(VecFx32 *step, VecFx32 *out)
{
    Ground *ground = field_scene()->ground;
    VecFx32 unit;
    VecFx32 target;
    int distance = VEC_Mag(step);

    if (distance <= 0)
        return false;
    VEC_Normalize(step, &unit);
    if (field_cell_blocks_step(&unit, distance)) {
        if (out != 0) {
            VecFx32 *here = pos();
            out->x = here->x;
            out->y = here->y;
            out->z = here->z;
        }
        return true;
    }
    if (ground != 0) {
        if (ground->point_in_area(pos()))
            return false;
    }
    Map3d *map = field_scene()->map3d;
    if (map != 0) {
        VEC_Add(pos(), step, &target);
        return map->ray_hit(pos(), &unit, distance, out, &target) != false;
    }
    return false;
}

/* is_step_blocked with the map's ground placement deciding: the actor's position raised by half a
 * unit is placed along the step, and the step is blocked when the placed point is not the step's
 * end in x and z (`out`: the placed point). */
bool FieldActor::is_step_blocked_ground(VecFx32 *step, VecFx32 *out)
{
    Ground *ground = field_scene()->ground;
    int distance = VEC_Mag(step);
    VecFx32 unit;
    Vec raised;
    Vec snapped;

    if (distance <= 0)
        return false;
    VEC_Normalize(step, &unit);
    if (field_cell_blocks_step(&unit, distance)) {
        if (out != 0) {
            VecFx32 *here = pos();
            out->x = here->x;
            out->y = here->y;
            out->z = here->z;
        }
        return true;
    }
    if (ground != 0) {
        if (ground->point_in_area(pos()))
            return false;
    }
    Map3d *map = field_scene()->map3d;
    if (map != 0) {
        raised = *reinterpret_cast<const Vec *>(pos());
        raised.y += FX32_CONST(0.5);
        VEC_Normalize(step, &unit);
        map->move_resolve(&raised.vec, &unit, distance, &snapped.vec);
        VEC_MultAdd(distance, &unit, pos(), &raised.vec);
        bool blocked = raised.x != snapped.x || raised.z != snapped.z;
        if (out != 0) {
            *out = snapped.vec;
        }
        return blocked;
    }
    return false;
}

/* Does another object of pool `pool_index` have `point` in reach (FieldObject::in_reach)? */
bool FieldActor::is_point_in_reach_of_pool(VecFx32 *point, int pool_index)
{
    ObjectPool *pool = g_object_manager.pool[pool_index];

    for (ObjectNode *node = pool->live_head->next; node != pool->live_head; node = node->next) {
        if (node != this && static_cast<FieldObject *>(node)->in_reach(point))
            return true;
    }
    return false;
}

/* The facing toward `point` for the actor's shown pose. */
int FieldActor::facing_toward_point(VecFx32 *point)
{
    return facing_toward_point_for_pose(point, motion.shown);
}

/* The facing toward `point` , rounded to the 8 or 4 facings the pose is drawn in. */
int FieldActor::facing_toward_point_for_pose(VecFx32 *point, int pose)
{
    const HeapArray<Cell *> &cells = motion.cells;
    int count = cells[pose]->anim_bank->numSequences;
    VecFx32 *here = pos();
    int angle = FX_Atan2Idx(point->z - here->z, point->x - pos()->x);

    switch (count) {
    case FACING_COUNT:
        return facing_by_angle_eighths[((angle + ANGLE_22_5) & 0xffff) / ANGLE_45];
    case DIRECTION_COUNT:
        return facing_by_angle_quarters[((angle + ANGLE_45) & 0xffff) / ANGLE_90];
    }
    return 0;
}

/* Whether a field cell blocks the step: half a unit to each side the step goes toward, then the
 * points along it. */
bool FieldActor::field_cell_blocks_step(VecFx32 *dir, int distance)
{
    u32 axis;
    Ground *ground = field_scene()->ground;

    if (ground != 0 && !ignores_field_cells) {
        const int offsets_x[STEP_SIDE_COUNT] = {
            /* STEP_SIDE_LEFT */ -1,
            /* STEP_SIDE_UP */ 0,
            /* STEP_SIDE_RIGHT */ 1,
            /* STEP_SIDE_DOWN */ 0,
        };
        const int offsets_z[STEP_SIDE_COUNT] = {
            /* STEP_SIDE_LEFT */ 0,
            /* STEP_SIDE_UP */ -1,
            /* STEP_SIDE_RIGHT */ 0,
            /* STEP_SIDE_DOWN */ 1,
        };
        VecFx32 point;
        VecFx32 march;
        VecFx32 delta;

        for (axis = 0; axis < ARRAY_COUNT(offsets_x); ++axis) {
            bool toward = false;
            switch (axis) {
            case STEP_SIDE_LEFT:
                toward = dir->x < 0;
                break;
            case STEP_SIDE_UP:
                toward = dir->z < 0;
                break;
            case STEP_SIDE_RIGHT:
                toward = dir->x > 0;
                break;
            case STEP_SIDE_DOWN:
                toward = dir->z > 0;
                break;
            }
            if (!toward)
                continue;

            fx32 dx = FX32_CONST(offsets_x[axis]);
            fx32 x = pos()->x;
            point.x = x + FX_MUL(dx, FX32_CONST(0.5f));
            point.y = pos()->y;
            fx32 dz = FX32_CONST(offsets_z[axis]);
            fx32 z = pos()->z;
            point.z = z + FX_MUL(dz, FX32_CONST(0.5f));

            if (ground->point_in_area(&point)) {
                if (ground->point_blocks_step(&point))
                    return true;
            }
        }

        for (int step = 0; step <= distance; step += FX32_CONST(1.0999)) {
            delta.x = dir->x < 0 ? -step : (dir->x > 0 ? step : 0);
            delta.y = 0;
            delta.z = dir->z < 0 ? -step : (dir->z > 0 ? step : 0);
            VEC_Add(pos(), &delta, &march);
            if (ground->point_in_area(&march)) {
                if (ground->point_blocks_step(&march))
                    return true;
            }
        }
    }
    return false;
}

/* The animation sequence that shows `facing` in `pose`: by whether it is drawn in 8 or 4
 * facings. */
int FieldActor::facing_sequence(int pose, int facing)
{
    const FixedArray<Cell *> &cells = motion.cells;
    int sequence_count = cells[pose]->anim_bank->numSequences;

    switch (sequence_count) {
    case FACING_COUNT:
        return eight_facing_sequences[facing];
    case 2:
    case DIRECTION_COUNT:
        return four_facing_sequences[facing];
    }
    return 0;
}
