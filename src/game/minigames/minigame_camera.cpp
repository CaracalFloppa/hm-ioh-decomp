/* minigame_camera.cpp: the minigames' camera.
 * The class is in game/minigames/minigame_camera.hpp. */
#include "game/minigames/minigame_camera.hpp"

#include <nitro/fx/fx_trig.h>
#include <nitro/gx/g3.h>
#include <nnsys/g3d/glbstate.h>

// --------------------
// FUNCTIONS
// --------------------

MinigameCamera::MinigameCamera()
{
}

MinigameCamera::~MinigameCamera()
{
}

void MinigameCamera::init()
{
    int cosine;
    int sine;
    fovy_sin = FX32_CONST(0.342);
    fovy_cos = FX32_CONST(0.9397);
    aspect = FX32_CONST(1.3333);
    z_near = FX32_ONE;
    z_far = FX32_CONST(400);
    distance = FX32_CONST(48);
    target.x = 0;
    target.y = FX32_CONST(1.5);
    target.z = 0;
    angle[0] = 0;
    angle[1] = 0;
    angle[2] = 0;
    cosine = FX_CosIdx(angle[0]);
    sine = FX_SinIdx(angle[0]);
    /* The orbit position from the distance and the angle, replaced at once by a fixed point. */
    pos.x = cosine * (distance >> FX32_SHIFT);
    pos.y = sine * (distance >> FX32_SHIFT);
    pos.z = cosine * (distance >> FX32_SHIFT);
    pos.x = 0;
    pos.y = FX32_CONST(6);
    pos.z = FX32_CONST(12);
    up.x = 0;
    up.y = FX32_ONE;
    up.z = 0;
}

void MinigameCamera::apply()
{
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    NNS_G3dGlbPerspectiveW(fovy_sin, fovy_cos, aspect, z_near, z_far, FX32_ONE);
    NNS_G3dGlbLookAt(&pos, &up, &target);
}

void MinigameCamera::set_position(const VecFx32 *position)
{
    VEC_Set(&pos, position->x, position->y, position->z);
}

void MinigameCamera::set_target(const VecFx32 *point)
{
    VEC_Set(&target, point->x, point->y, point->z);
}
