/* The camera of the field scene's events. */
#include "game/field/scene_camera.hpp"

#include <nitro/fx/fx_mtx43.h>
#include <nitro/fx/fx_vec.h>
#include <nitro/gx/g3imm.h>
#include <nitro/gx/g3_util.h>
#include <nnsys/g3d/glbstate.h>

// --------------------
// CONSTANTS
// --------------------

/* The camera is as far up as it is back from what it looks at. */
#define CAMERA_HEIGHT FX32_CONST(100)
#define CAMERA_BACK FX32_CONST(100)
#define CAMERA_DISTANCE FX32_CONST(141.4214) /* the two together: 100 times the square root of 2 */

/* The screen shows 48 x 36 units, with the point looked at a little below its middle. */
#define VIEW_HALF_WIDTH FX32_CONST(24)
#define VIEW_HALF_HEIGHT FX32_CONST(18)
#define VIEW_DEPTH FX32_CONST(1024)
#define VIEW_CENTER_BACK FX32_CONST(4.5)

// --------------------
// FUNCTIONS
// --------------------

/* It looks at the map's origin until it is moved or follows something. */
SceneCamera::SceneCamera(FieldObject *target) : target(target)
{
    moving = 0;
    shaking = 0;
    NNS_G3dGlbSetViewPort(0, 0, 255, 191);
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    NNS_G3dGlbOrthoW(VIEW_HALF_HEIGHT, -VIEW_HALF_HEIGHT, -VIEW_HALF_WIDTH, VIEW_HALF_WIDTH,
                     -VIEW_DEPTH, VIEW_DEPTH, FX32_ONE);
    follow_target();
    place(0, 0);
}

bool SceneCamera::update()
{
    if (target != NULL) {
        follow_target();
        VecFx32 look_point = *target->pos();
        static const VecFx32 up = {0, 1, 0}; /* 1/4096 long: only the direction counts */
        look_point.y = 0;
        look_point.z -= VIEW_CENTER_BACK;
        NNS_G3dGlbLookAt(&position, &up, &look_point);
    } else {
        VecFx32 look_point = look_at;
        static const VecFx32 up = {0, 1, 0}; /* 1/4096 long: only the direction counts */
        look_point.z -= VIEW_CENTER_BACK;
        NNS_G3dGlbLookAt(&position, &up, &look_point);
    }
    if (moving) {
        VEC_MultAdd(speed, &direction, &look_at, &look_at);
        VEC_MultAdd(speed, &direction, &position, &position);
        if (VEC_Distance(&goal, &look_at) <= FX32_ONE)
            moving = 0;
    }
    if (shaking) {
        if (frames > 0 || frames == -1) {
            if (!moving) {
                move_to(center.x + side * amplitude, center.z, shake_speed);
                side *= -1;
            }
            frames--;
        } else {
            stop_shake();
        }
    }
    return true;
}

/* Set the view for the sprites, which are drawn in pixels. */
void SceneCamera::render()
{
    G3_ViewPort(0, 0, 255, 191);
    VecFx32 cam = {0, 0, CAMERA_DISTANCE};
    VecFx32 up = {0, 1, 0};
    VecFx32 look_point = {0, 0, 0};
    MtxFx43 mtx;

    if (target != NULL) {
        cam.z = target->pos()->z + CAMERA_DISTANCE;
        look_point.z = target->pos()->z;
    } else {
        cam.z = look_at.z + CAMERA_DISTANCE;
        look_point.z = look_at.z;
    }
    MTX_LookAt(&cam, &up, &look_point, &mtx);
    G3_OrthoW(0, FX32_CONST(192), 0, FX32_CONST(256), -VIEW_DEPTH, VIEW_DEPTH, VIEW_DEPTH, NULL);
    G3_MultMtx43(&mtx);
    G3_StoreMtx(0);
    G3_MtxMode(GX_MTXMODE_POSITION);
}

/* Stand over the target; at the origin without one. */
void SceneCamera::follow_target()
{
    FieldObject *followed = target;
    fx32 z;

    if (followed == NULL) {
        position.x = 0;
        position.y = 0;
        position.z = 0;
        return;
    }
    z = followed->pos()->z + CAMERA_BACK;
    followed = target;
    position.x = followed->pos()->x;
    position.y = CAMERA_HEIGHT;
    position.z = z;
}

void SceneCamera::place(fx32 x, fx32 z)
{
    position.x = x;
    position.y = CAMERA_HEIGHT;
    position.z = z + CAMERA_BACK;
    look_at.x = x;
    look_at.y = 0;
    look_at.z = z;
}

/* Follow `object`, or with NULL stay where the last one stands. */
void SceneCamera::set_target(FieldObject *object)
{
    if (object == NULL && target != NULL) {
        VEC_Set(&position, target->pos()->x, CAMERA_HEIGHT, target->pos()->z + CAMERA_BACK);
        VEC_Set(&look_at, target->pos()->x, 0, target->pos()->z);
    }
    target = object;
}

/* Slide to (x, z), moving `percent` hundredths of a unit a frame. */
void SceneCamera::move_to(fx32 x, fx32 z, int percent)
{
    moving = 1;
    speed = FX_F32_TO_FX32((float)percent / 100.0f);
    goal.x = x;
    goal.y = 0;
    goal.z = z;
    VEC_Subtract(&goal, &look_at, &distance);
    VEC_Normalize(&distance, &direction);
}

/* Swing `amplitude` to either side for `frames` updates. shake_speed already is percent / 100 in
 * fixed point (4096 is 1), and move_to takes it for a percentage and divides it by 100 again. So a
 * swing moves 4096 / 100 / 100, about 0.41, times `percent` units an update. */
void SceneCamera::shake(fx32 amplitude, int percent, int frames)
{
    shaking = 1;
    this->amplitude = amplitude;
    shake_speed = FX_F32_TO_FX32((float)percent / 100.0f);
    this->frames = frames;
    center = look_at;
    side = -1;
    move_to(center.x + this->amplitude, center.z, shake_speed);
}

void SceneCamera::stop_shake()
{
    shaking = 0;
    moving = 0;
    look_at = center;
}

SceneCamera::~SceneCamera()
{
}
