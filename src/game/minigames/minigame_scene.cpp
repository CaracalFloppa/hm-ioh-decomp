/* minigame_scene.cpp: the world scene of the animals' minigames, MinigameScene
 * (game/minigames/minigame_scene.hpp), and its helpers. */
#include "game/minigames/minigame_scene.hpp"

#include <nitro/gx/g3x.h>
#include <nitro/gx/g3imm.h>
#include <nnsys/g2d/g2d_Softsprite.h>
#include <nnsys/g3d/glbstate.h>

#include "common/sound_labels.hpp"

#include "game/animals/animal_record.hpp"
#include "game/minigames/cell_sprite_handles.hpp"
#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/minigame.hpp"
#include "game/minigames/nadenade_minigame.hpp"
#include "game/minigames/sheep_minigame.hpp"

#include "system/render/model.hpp"
#include "system/render/widget_list.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/field/MiniMap.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The camera, then the minigame; the screens fade in (for petting only the main one). */
MinigameScene::MinigameScene() : minigame(0), exit_scene_id(WORLD_SCENE_NONE), fading_out(0)
{
    init_hook();
    camera.init();
    create_minigame();
    brightness_fade_state_reset();
    if (active_minigame_get() != ANIMAL_MINIGAME_PETTING) {
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 1, FADE_SCREEN_SUB);
    }
    brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 1, FADE_SCREEN_MAIN);
}

/* The minigame and this frame's render lists go, and the scene manager gets the exit scene. */
MinigameScene::~MinigameScene()
{
    delete minigame;
    BillboardDrawList::instance()->clear();
    WidgetList::instance()->clear();
    ModelList::instance()->clear();
    SceneManager::instance()->request(exit_scene_id);
}

/* Returns 0 (release the node) once an exit scene is set, keeping the minigame's progress for
 * the script. */
bool MinigameScene::update()
{
    if (exit_requested()) {
        minigame_exit_progress = minigame->progress;
        return false;
    }
    frame_reset();
    camera.apply();
    if (!fading_out) {
        minigame->update();
    }
    if (active_minigame_get() == ANIMAL_MINIGAME_PETTING) {
        hud_pool_update();
    }
    WidgetList::instance()->update();
    brightness_fade_update();
    if (fading_out) {
        if ((!brightness_fade_active(FADE_SCREEN_SUB) &&
             active_minigame_get() != ANIMAL_MINIGAME_PETTING) ||
            !brightness_fade_active(FADE_SCREEN_MAIN)) {
            exit_scene_id = WORLD_SCENE_FIELD;
        }
    }
    post_update_hook();
    return true;
}

/* The screens fade out (for petting only the main one). */
void MinigameScene::fade_out()
{
    if (active_minigame_get() != ANIMAL_MINIGAME_PETTING) {
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 1, FADE_SCREEN_SUB);
    }
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 1, FADE_SCREEN_MAIN);
    fading_out = true;
}

/* The minigame, the HUD when petting, then the billboard, widget and model lists. */
void MinigameScene::render()
{
    minigame_scene_lights_setup();
    minigame->render();
    if (active_minigame_get() == ANIMAL_MINIGAME_PETTING) {
        hud_pool_render();
    }
    NNS_G2dSetupSoftwareSpriteCamera();
    BillboardDrawList::instance()->draw();
    WidgetList::instance()->render();
    ModelList::instance()->draw();
}

void MinigameScene::vblank()
{
    minigame->vblank();
    active_minigame_get(); /* the result is not used */
}

/* The scene is a block of WORLD_SCENE_MINIGAME's pool. */
void *MinigameScene::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_scene_pool_table[WORLD_SCENE_MINIGAME]);
}

/* The z depth (pixels) of each UI layer. */
static const s32 ui_layer_z_table[SCENE_UI_LAYER_COUNT] = {
    /* SCENE_UI_LAYER_BACKGROUND */ -1000,
    /* SCENE_UI_LAYER_LOW */ 10,
    /* SCENE_UI_LAYER_MIDDLE */ 11,
    /* SCENE_UI_LAYER_HIGH */ 12,
    /* SCENE_UI_LAYER_HIGHER */ 13,
    /* SCENE_UI_LAYER_TOP */ 20,
};

/* The z depth of UI layer `layer`; the minigames' cell and sprite handles sit at it. */
s32 MinigameScene::ui_layer_z(SceneUiLayer layer)
{
    return ui_layer_z_table[layer];
}

/* The minigame the player plays with the active animal (AnimalMinigame). */
int active_minigame_get(void)
{
    return active_minigame;
}

/* Called once by the constructor before the minigame exists; empty. */
void MinigameScene::init_hook()
{
}

/* The minigame of the active animal, then its music. */
void MinigameScene::create_minigame()
{
    int minigame_type = active_minigame_get();
    int group = 0;
    int sequence = 0;

    switch (minigame_type) {
    case ANIMAL_MINIGAME_PETTING:
        minigame = new NadenadeMinigame(this);
        /* the petting has no sound group of its own */
        group = GROUP_SE_MINIGAME_SHEEP;
        sequence = SEQ_MINIGAME_NADENADE;
        break;
    case ANIMAL_MINIGAME_MILKING:
        minigame = new CowMinigame(this);
        /* Milking shares the shearing tune: SEQ_MINIGAME_COW is a 48-byte placeholder in
         * sound_data.sdat. */
        group = GROUP_SE_MINIGAME_COW;
        sequence = SEQ_MINIGAME_SHEEP;
        break;
    case ANIMAL_MINIGAME_SHEARING:
        minigame = new SheepMinigame(this);
        group = GROUP_SE_MINIGAME_SHEEP;
        sequence = SEQ_MINIGAME_SHEEP;
        break;
    }
    play_sequence(group, sequence);
}

/* Load a sound group, then the sequence from the saved sound-heap state, and start it. */
void MinigameScene::play_sequence(int group, int sequence)
{
    sound_heap_set_state(1);
    sound_load_group(group);
    sound_heap_save_state();
    sound_load_sequence(sequence);
    sound_play(sequence, SOUND_VOICE_BGM);
}

/* The per-frame reset before the update: the shared render lists, the G3X state and the sound
 * library's frame. */
void MinigameScene::frame_reset()
{
    BillboardDrawList::instance()->clear();
    WidgetList::instance()->clear();
    ModelList::instance()->clear();
    G3X_Reset();
    G3X_ResetMtxStack();
    sound_update();
}

/* The render's G3 material colors, polygon attributes and four lights. */
void minigame_scene_lights_setup(void)
{
    G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
    G3_PolygonAttr(GX_LIGHTMASK_0123, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();
    NNS_G3dGlbLightVector(GX_LIGHTID_0, 0, -FX16_ONE, 0);
    NNS_G3dGlbLightVector(GX_LIGHTID_1, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightVector(GX_LIGHTID_2, FX16_ONE - 1, FX16_ONE - 1, -FX16_ONE);
    NNS_G3dGlbLightVector(GX_LIGHTID_3, -FX16_ONE, FX16_ONE - 1, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(GX_LIGHTID_2, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
}

/* Whether an exit scene is set. */
bool MinigameScene::exit_requested()
{
    return exit_scene_id != WORLD_SCENE_NONE;
}

/* Called at the end of every update; empty. */
void MinigameScene::post_update_hook()
{
}
