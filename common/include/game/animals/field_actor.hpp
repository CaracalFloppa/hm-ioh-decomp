/* field_actor.hpp: FieldActor, the base class of the actors on the field. Its effect, step and
 * facing members are defined in field_actor_step.cpp. */
#ifndef IOH_FIELD_ACTOR_HPP
#define IOH_FIELD_ACTOR_HPP

#include "common/facing.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/field/field_object.hpp"
#include "game/player/motion.hpp"

struct Effect;
union Vec;

/* The actors' base, a FieldObject with a motion cell set and an effect. It adds no
 * virtual functions and leaves update, render and vblank pure. AnimalActorBase
 * (animal_behavior.hpp) and Inhabitant derive from it. */
struct FieldActor : FieldObject {
    FieldActor();
    FieldActor(int x, int y, int z); /* placed with set_xyz */
    virtual ~FieldActor();
    virtual bool update() = 0;
    virtual void render() = 0;
    virtual void vblank() = 0;

    /* The motion cells (the cell set's create forwarded unchanged) and the facing
     * (field_actor.cpp). */
    void cellset_create(const char *name, int count, int resource, int shown, int sequence);
    void cellset_create_from_array(const char *name, int count, const int *resources, int shown,
                                   int sequence);
    void cell_submit();                       /* the shown cell at pos(), then submitted */
    void pose_cell_set(int pose, int facing); /* show cell `pose`, turned to `facing` */
    void set_facing(int facing);              /* turns the shown cell when it changes */
    void current_cell_sequence_set(int sequence);
    void face_point(VecFx32 *point);
    void face_player(); /* no-op while no player is loaded */
    /* The animation sequence that shows a facing: by how many sequences the pose cell's animation
     * bank has, 8 (eight facings) or 2 / 4 (four); 0 otherwise. */
    int facing_sequence(int pose, int facing);

    /* The step of `length` along the facing, a facing (0..7) or an angle (field_actor_step.cpp). */
    Vec facing_vector(int length);
    Vec vector_for_facing(int facing, int length);
    Vec vector_from_angle(int angle, int length);

    /* The player's facing, the effect, the step probes and the facing toward a point
     * (field_actor_step.cpp). */
    void set_facing_from_player(); /* the player's facing, remapped */
    /* Replace the effect with a new one, an EffectManager id, at the actor's position (-1: none) */
    void effect_spawn(int id, unsigned char endless);
    void effect_release(); /* the effect pool deletes it on its next update */
    bool is_effect_alive();
    void effect_update(); /* the effect's cell follows the actor, effect_height units up */
    void set_effect_height(int height);
    /* Is `step` blocked? (`out`: a point, see field_actor_step.cpp; every caller passes 0) */
    bool is_step_blocked(VecFx32 *step, VecFx32 *out);
    /* The same, the map's ground placement deciding */
    bool is_step_blocked_ground(VecFx32 *step, VecFx32 *out);
    /* Does another object of pool `pool_index` have `point` in reach? */
    bool is_point_in_reach_of_pool(VecFx32 *point, ObjectPoolId pool_index);
    Facing facing_toward_point(VecFx32 *point); /* for the shown pose */
    /* For pose `pose`, rounded to its 8 or 4 facings */
    Facing facing_toward_point_for_pose(VecFx32 *point, int pose);

    /* Does a field cell beside the actor or along the step of `distance` along `dir` block it? */
    bool field_cell_blocks_step(VecFx32 *dir, int distance);

    MotionCellSet motion;     /* the cells; motion.shown = the pose's cell index */
    s32 facing;               /* set_facing */
    Effect *effect;           /* effect_spawn's effect, released with the actor */
    s32 effect_height;        /* set_effect_height */
    bool ignores_field_cells; /* set: field_cell_blocks_step finds nothing */
};
IOH_CHECK_OFFSET(FieldActor, motion, 0x24);
IOH_CHECK_OFFSET(FieldActor, facing, 0x44);
IOH_CHECK_OFFSET(FieldActor, effect, 0x48);
IOH_CHECK_OFFSET(FieldActor, effect_height, 0x4C);
IOH_CHECK_OFFSET(FieldActor, ignores_field_cells, 0x50);
IOH_CHECK_SIZE(FieldActor, 0x54);

#endif
