/* minigame_camera.hpp: the class of src/game/minigames/minigame_camera.cpp. */
#ifndef IOH_MINIGAME_CAMERA_HPP
#define IOH_MINIGAME_CAMERA_HPP

#include "common/fx.hpp"
#include "common/types.h"

/* MinigameCamera: the minigames' camera (MinigameScene::camera): a perspective projection and a
 * look-at camera that apply loads into NitroSystem's G3D global state each frame. The minigames
 * place it (set_position, set_target). */
struct MinigameCamera {
    MinigameCamera();  /* empty */
    ~MinigameCamera(); /* empty */
    void init();       /* the projection and the start position */
    void apply();      /* NNS_G3dGlb's projection and camera */
    void set_position(const VecFx32 *position);
    void set_target(const VecFx32 *point);

    VecFx32 pos;
    VecFx32 target;
    VecFx32 up;
    /* No code touches unk_24 or unk_68; Test3DScene's camera has the same two gaps between the same
     * members. */
    u8 unk_24[0x30];
    fx32 fovy_sin;
    fx32 fovy_cos;
    fx32 aspect;
    fx32 z_near;
    fx32 z_far;
    u8 unk_68[0x18];
    fx32 distance; /* the orbit distance, 0x30000 */
    u16 angle[3];  /* the orbit angles */
};
IOH_CHECK_OFFSET(MinigameCamera, target, 0x0C);
IOH_CHECK_OFFSET(MinigameCamera, up, 0x18);
IOH_CHECK_OFFSET(MinigameCamera, fovy_sin, 0x54);
IOH_CHECK_OFFSET(MinigameCamera, z_far, 0x64);
IOH_CHECK_OFFSET(MinigameCamera, distance, 0x80);
IOH_CHECK_OFFSET(MinigameCamera, angle, 0x84);
IOH_CHECK_SIZE(MinigameCamera, 0x8C);

#endif
