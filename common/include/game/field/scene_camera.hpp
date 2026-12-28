/* The camera of the field scene's events. */
#ifndef IOH_SCENE_CAMERA_HPP
#define IOH_SCENE_CAMERA_HPP

#include <nitro/fx/fx.h>

#include "game/field/field_object.hpp"

#include "system/objects/object_node.hpp"

/* The camera the scripts move during an event (SCRIPT_CMD_CAMERA_CREATE and those after it). It
 * follows `target`, or stands over `look_at`, which move_to slides and shake swings from side to
 * side. */
struct SceneCamera : ObjectNode {
    SceneCamera(FieldObject *target);
    virtual ~SceneCamera();
    virtual bool update();
    virtual void render();

    void follow_target();
    void place(fx32 x, fx32 z);
    void set_target(FieldObject *object);
    void move_to(fx32 x, fx32 z, int percent);
    void shake(fx32 amplitude, int percent, int frames);
    void stop_shake();

    FieldObject *target; /* followed while set */
    VecFx32 position;
    VecFx32 look_at;
    s8 moving;
    VecFx32 direction; /* unit vector toward goal */
    VecFx32 goal;
    fx32 speed;       /* the move's step a frame */
    VecFx32 distance; /* from look_at to goal, when the move started */
    s8 shaking;
    fx32 amplitude;   /* how far the shake swings to either side */
    fx32 shake_speed; /* move_to's `percent` for the shake */
    s32 frames;       /* updates left to shake; -1 is one, like 1 */
    VecFx32 center;   /* look_at when the shake started */
    s8 side;          /* 1 or -1: where the next swing goes */
};

IOH_CHECK_OFFSET(SceneCamera, target, 0x14);
IOH_CHECK_OFFSET(SceneCamera, look_at, 0x24);
IOH_CHECK_OFFSET(SceneCamera, moving, 0x30);
IOH_CHECK_OFFSET(SceneCamera, direction, 0x34);
IOH_CHECK_OFFSET(SceneCamera, speed, 0x4C);
IOH_CHECK_OFFSET(SceneCamera, shaking, 0x5C);
IOH_CHECK_OFFSET(SceneCamera, center, 0x6C);
IOH_CHECK_OFFSET(SceneCamera, side, 0x78);
IOH_CHECK_SIZE(SceneCamera, 0x7C);

#endif
