/* The base class of everything that stands on the field. */
#ifndef IOH_FIELD_OBJECT_H
#define IOH_FIELD_OBJECT_H

#include <nitro/fx/fx_vec.h>

#include "common/types.h"

#include "game/field/ground.hpp"

#include "system/objects/object_node.hpp"

/* A thing with a place on the field, a facing, and a reach within which others count as near. */
struct FieldObject : ObjectNode {
    FieldObject();
    virtual ~FieldObject();
    virtual void set_pos(VecFx32 *pos)
    {
        position.x = pos->x;
        position.y = pos->y;
        position.z = pos->z;
    }
    virtual void set_xyz(int x, int y, int z)
    {
        position.x = x;
        position.y = y;
        position.z = z;
    }
    virtual VecFx32 *pos()
    {
        return &position;
    }
    /* Where others look for it. */
    virtual VecFx32 *target_pos()
    {
        return &position;
    }
    /* The player's also sets its angle. */
    virtual void set_facing_direction(int dir)
    {
        facing_direction = dir;
    }
    virtual bool in_reach(VecFx32 *point)
    {
        return VEC_Distance(pos(), point) <= reach;
    }
    virtual bool touched();

    /* Turn the player toward this object; nothing without a player on the field. */
    void player_face_toward();

    static const s32 default_reach;
    static const s16 touch_range_x; /* in pixels */
    static const s16 touch_range_y;

    s8 facing_direction;
    s32 reach;
    VecFx32 position;
};
IOH_CHECK_OFFSET(FieldObject, release, 0x10);
IOH_CHECK_OFFSET(FieldObject, facing_direction, 0x11);
IOH_CHECK_OFFSET(FieldObject, reach, 0x14);
IOH_CHECK_OFFSET(FieldObject, position, 0x18);
IOH_CHECK_SIZE(FieldObject, 0x24);

#endif
