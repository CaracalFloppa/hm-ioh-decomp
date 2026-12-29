/* field_actor_step.hpp: the field actors' (FieldActor) facing, effect and step helpers, and their
 * facing tables. */
#ifndef IOH_FIELD_ACTOR_STEP_HPP
#define IOH_FIELD_ACTOR_STEP_HPP

#include "common/facing.hpp"
#include "common/fx.hpp"

#include "game/field/Game.hpp"

#include "system/scene/scene_manager.hpp"

/* A 3-int vector the facing-vector members return (FieldActor::facing_vector, vector_for_facing,
 * vector_from_angle). `v` copies it as a block; `vec` is the same vector for the SDK's VEC_
 * calls. */
typedef union Vec {
    struct {
        int x;
        int y;
        int z;
    };
    int v[3];
    VecFx32 vec;
} Vec;

/* The field scene, the one live node of its pool. */
inline FieldScene *field_scene()
{
    return static_cast<FieldScene *>(g_scene_pool_table[WORLD_SCENE_FIELD]->live_head->next);
}

/* The facing tables: the facing for each of the 4 or 8 directions
 * FieldActor::facing_toward_point_for_pose rounds to, and each facing's animation sequence for
 * the actors drawn with 8 or 4 facings (FieldActor::facing_sequence,
 * AnimalActorBase::shadow_place). Nothing reads the two quarter-turn tables. */
extern const Facing facing_by_angle_quarters[DIRECTION_COUNT];
extern const int eight_facing_sequences[FACING_COUNT];
extern const int four_facing_sequences[FACING_COUNT];
extern const Facing facing_quarter_turn_table[FACING_COUNT];
extern const int direction_quarter_turn_table[DIRECTION_COUNT];
extern const Facing facing_opposite_table[FACING_COUNT]; /* the facing turned around */
extern const Facing facing_by_angle_eighths[FACING_COUNT];

#endif
