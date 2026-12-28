/* field_actor.cpp: the field actors' base FieldActor: its constructors and destructors, the
 * motion cells and the facing, and FieldObject::player_face_toward. */
#include "game/animals/field_actor.hpp"

#include <nitro/fx/fx_trig.h>

#include "game/animals/field_actor_step.hpp"
#include "game/field/Game.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/scene/scene_manager.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

FieldActor::FieldActor()
{
    facing = 0;
    effect = 0;
    effect_height = 0;
    ignores_field_cells = 0;
}

/* Placed at (x, y, z) by the virtual set_xyz. */
FieldActor::FieldActor(int x, int y, int z)
{
    facing = 0;
    effect = 0;
    effect_height = 0;
    ignores_field_cells = 0;
    set_xyz(x, y, z);
}

/* The cells and the effect. */
FieldActor::~FieldActor()
{
    motion.release();
    effect_release();
}

void FieldActor::cellset_create(const char *name, int count, int resource, int shown, int sequence)
{
    motion.create(name, count, resource, shown, sequence);
}

/* A palette resource per cell. */
void FieldActor::cellset_create_from_array(const char *name, int count, const int *resources,
                                           int shown, int sequence)
{
    motion.create_from_array(name, count, resources, shown, sequence);
}

/* Place the shown cell at the actor's position and submit it. */
void FieldActor::cell_submit()
{
    motion.cell->set_world_position(pos());
    motion.cell_submit();
}

/* Show cell `pose`, turned to `facing`. */
void FieldActor::pose_cell_set(int pose, int facing)
{
    this->facing = facing;
    motion.cell_sequence_set(pose, facing_sequence(pose, facing));
}

/* A new facing turns the shown cell. */
void FieldActor::set_facing(int facing)
{
    if (facing == this->facing)
        return;
    this->facing = facing;
    motion.cell->sequence_set(facing_sequence(motion.shown, facing));
}

void FieldActor::current_cell_sequence_set(int sequence)
{
    motion.cell->sequence_set(sequence);
}

/* The facing toward `point`. */
void FieldActor::face_point(VecFx32 *point)
{
    set_facing(facing_toward_point(point));
}

void FieldActor::face_player()
{
    PlayerUser *player = field_scene()->player;

    if (player == 0)
        return;
    face_point(player->pos());
}

/* The player turns toward this object. */
void FieldObject::player_face_toward()
{
    PlayerUser *player = field_scene()->player;

    if (player == 0)
        return;
    VecFx32 *from = player->pos();
    player->face_angle(FX_Atan2Idx(pos()->x - from->x, pos()->z - from->z));
}
