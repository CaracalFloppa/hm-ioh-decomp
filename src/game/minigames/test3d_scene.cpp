/* test3d_scene.cpp: Test3DScene, the 3D test scene: the display and a perspective camera, a
 * sheep model (SheepWoolModelNode) and the Test3DSheepWool nodes dropped on each tap
 * (TOUCH_PRESSED). colors_apply reads the light display_init sets. The class is in
 * game/minigames/test3d_scene.hpp. */
#include "game/minigames/test3d_scene.hpp"

#include <nitro.h>
#include <nnsys/g3d/glbstate.h>
#include <nnsys/g3d/util.h>

#include "game/minigames/sheep_wool_model_node.hpp"
#include "game/minigames/Test3DSheepWool.hpp"

#include "system/input/input.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/model.hpp"

// --------------------
// DATA
// --------------------

/* The scene's object pools: [0] the sheep model, [1] up to 16 Test3DSheepWool nodes. */
static ObjectPool *s_pools[2];

// --------------------
// FUNCTIONS
// --------------------

/* The display, the pools and the sheep model, then the camera (the orbit
 * position from distance and angle_x is computed, then set to a fixed point). */
Test3DScene::Test3DScene()
{
    int i;

    display_init();
    for (i = 0; i < ARRAY_COUNT(s_pools); i++) {
        s_pools[i] = 0;
    }
    s_pools[0] = new ObjectPool(sizeof(SheepWoolModelNode), 1);
    new (s_pools[0]) SheepWoolModelNode;
    s_pools[1] = new ObjectPool(sizeof(Test3DSheepWool), 16);
    fovy_sin = FX32_CONST(0.342);
    fovy_cos = FX32_CONST(0.9397);
    aspect = FX32_CONST(1.3333);
    z_near = FX32_ONE;
    z_far = FX32_CONST(400);
    distance = FX32_CONST(48);
    cam_target.x = 0;
    cam_target.y = FX32_CONST(1.5);
    cam_target.z = 0;
    angle_x = 0;
    angle_y = 0;
    angle_z = 0;
    {
        fx16 sine = FX_SinIdx(angle_x);
        fx16 cosine = FX_CosIdx(angle_x);
        cam_pos.x = cosine * (distance >> FX32_SHIFT);
        cam_pos.y = sine * (distance >> FX32_SHIFT);
        cam_pos.z = cosine * (distance >> FX32_SHIFT);
    }
    cam_pos.x = 0;
    cam_pos.y = FX32_CONST(6);
    cam_pos.z = FX32_CONST(12);
    cam_up.x = 0;
    cam_up.y = FX32_ONE;
    cam_up.z = 0;
}

Test3DScene::~Test3DScene()
{
}

/* The projection and the camera, a Test3DSheepWool on each tap (TOUCH_PRESSED),
 * then both pools. */
bool Test3DScene::update()
{
    frame_reset();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    NNS_G3dGlbPerspectiveW(fovy_sin, fovy_cos, aspect, z_near, z_far, FX32_ONE);
    NNS_G3dGlbLookAt(&cam_pos, &cam_up, &cam_target);
    if ((g_touch_flags & TOUCH_PRESSED) != 0) {
        new (s_pools[1]) Test3DSheepWool;
    }
    s_pools[0]->update();
    s_pools[1]->update();
    return true;
}

/* The light and clear color, both pools, then the model list. */
void Test3DScene::render()
{
    colors_apply();
    s_pools[0]->render();
    s_pools[1]->render();
    ModelList::instance()->draw();
}

void Test3DScene::vblank()
{
}

/* The display off, every VRAM bank released, the G3 and display state reset,
 * the light white. */
void Test3DScene::display_init()
{
    GX_DispOff();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    FX_Init();
    NNS_G3dInit();
    gx_display_init_hook_pre_main();
    gx_display_init_main();
    gx_display_init_hook_pre_sub();
    gx_display_init_sub();
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    light_r = GX_LIGHT_CHANNEL_FULL;
    light_g = GX_LIGHT_CHANNEL_FULL;
    light_b = GX_LIGHT_CHANNEL_FULL;
    OS_WaitVBlankIntr();
}

/* The model list emptied, the G3X state and matrix stack reset. */
void Test3DScene::frame_reset()
{
    ModelList::instance()->clear();
    G3X_Reset();
    G3X_ResetMtxStack();
}

/* The light color as diffuse with a white ambient, the polygon attribute, an empty vertex pass,
 * light 0 and the clear color. */
void Test3DScene::colors_apply()
{
    G3_MaterialColorDiffAmb(GX_RGB(light_r, light_g, light_b), GX_RGB(31, 31, 31), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();
    NNS_G3dGlbLightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_0, GX_RGB(light_r, light_g, light_b));
    G3X_SetClearColor(GX_RGB(0, 31, 8), 31, 0x7FFF, 63, 0);
}
