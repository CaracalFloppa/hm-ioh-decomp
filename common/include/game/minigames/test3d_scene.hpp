/* test3d_scene.hpp: the class of src/game/minigames/test3d_scene.cpp. */
#ifndef IOH_TEST3D_SCENE_HPP
#define IOH_TEST3D_SCENE_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "system/objects/object_node.hpp"

/* The 3D test scene: the scene manager builds it as the overlay's scene. An ObjectNode that owns
 * the two object pools s_pools (a SheepWoolModelNode; up to 16 Test3DSheepWool), sets up the
 * display and a perspective camera, and drops a Test3DSheepWool on each tap (TOUCH_PRESSED). */
struct Test3DScene : ObjectNode {
    Test3DScene();
    virtual ~Test3DScene();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* empty */

    void display_init(); /* the display banks and the light color */
    void frame_reset();  /* the model list and the G3X state */
    void colors_apply(); /* the light, the polygon attribute, the clear color */

    u8 light_r; /* GX_LIGHT_CHANNEL_FULL from display_init */
    u8 light_g;
    u8 light_b;
    VecFx32 cam_pos;
    VecFx32 cam_target;
    VecFx32 cam_up;
    /* No code touches unk_38 or unk_7C; MinigameCamera has the same two gaps between the same
     * members. */
    u8 unk_38[0x68 - 0x38];
    fx32 fovy_sin;
    fx32 fovy_cos;
    fx32 aspect;
    fx32 z_near;
    fx32 z_far;
    u8 unk_7C[0x94 - 0x7C];
    fx32 distance; /* the camera's distance for the orbit position (overridden) */
    u16 angle_x;
    u16 angle_y;
    u16 angle_z;
};
IOH_CHECK_OFFSET(Test3DScene, light_r, 0x11);
IOH_CHECK_OFFSET(Test3DScene, cam_pos, 0x14);
IOH_CHECK_OFFSET(Test3DScene, cam_target, 0x20);
IOH_CHECK_OFFSET(Test3DScene, cam_up, 0x2C);
IOH_CHECK_OFFSET(Test3DScene, fovy_sin, 0x68);
IOH_CHECK_OFFSET(Test3DScene, z_far, 0x78);
IOH_CHECK_OFFSET(Test3DScene, distance, 0x94);
IOH_CHECK_OFFSET(Test3DScene, angle_z, 0x9C);

#endif
