/* title_scene.cpp: the title screen's world scene and its page object.
 */
#include "ui/title/title_scene.hpp"

#include <nitro.h>
#include <nnsys/g2d/g2d_Softsprite.h>
#include <nnsys/g3d/glbstate.h>
#include <nnsys/g3d/util.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/g3x.h>

#include "common/object_manager.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/minigames/minigame_scene.hpp"

#include "main/FarmMain.hpp"

#include "system/debug/debug_print.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/widget_list.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/title/10thLogo.hpp"
#include "ui/title/LanguageMain.hpp"
#include "ui/title/LicenseLogo.hpp"
#include "ui/title/MMVLogo.hpp"
#include "ui/title/NATLogo.hpp"
#include "ui/title/TitleBack.hpp"
#include "ui/title/TitleMain.hpp"
#include "ui/title/WifiInit.hpp"

// --------------------
// DATA
// --------------------

ObjectPool *title_object_pools[TITLE_POOL_COUNT];

// --------------------
// FUNCTIONS
// --------------------

/* The title scene (WORLD_SCENE_TITLE): the display set-up, the music stopped, both screens
 * white; the pools of the seven page classes and of the page loader, which starts with the Wi-Fi
 * start page. */
TitleScene::TitleScene()
{
    int i;

    soft_reset_allowed = 0;
    GameState::instance()->new_game_storage_init();
    debug_print_mode(1);
    debug_print_mode(0);
    display_init();
    sound_stop_sequence(0, SOUND_VOICE_BGM);
    brightness_fade_state_reset();
    GX_SetMasterBrightness(MASTER_BRIGHTNESS_WHITE);
    GXS_SetMasterBrightness(MASTER_BRIGHTNESS_WHITE);
    for (i = 0; i < TITLE_POOL_COUNT; i++)
        title_object_pools[i] = 0;
    title_object_pools[TITLE_POOL_PAGE_LOADER] = new ObjectPool(sizeof(TitlePageLoader), 1);
    title_object_pools[TITLE_POOL_10TH_LOGO] = new ObjectPool(sizeof(TenthLogo), 1);
    title_object_pools[TITLE_POOL_MMV_LOGO] = new ObjectPool(sizeof(MMVLogo), 1);
    title_object_pools[TITLE_POOL_NAT_LOGO] = new ObjectPool(sizeof(NATLogo), 1);
    title_object_pools[TITLE_POOL_LICENSE_LOGO] = new ObjectPool(sizeof(LicenseLogo), 1);
    title_object_pools[TITLE_POOL_LANGUAGE_MAIN] = new ObjectPool(sizeof(LanguageMain), 1);
    title_object_pools[TITLE_POOL_TITLE_MAIN] = new ObjectPool(sizeof(TitleMain), 1);
    title_object_pools[TITLE_POOL_WIFI_INIT] = new ObjectPool(sizeof(WifiInit), 1);
    unk_16 = -1;
    new (title_object_pools[TITLE_POOL_PAGE_LOADER]) TitlePageLoader(this);
    title_page_request(TITLE_PAGE_WIFI_INIT, 0);
    state = TITLE_SCENE_RUN;
    game_clock_paused = 1;
}

TitleScene::~TitleScene()
{
}

/* The eight pools run; once the menu choice's fade is done every page goes and the music stops,
 * then the chosen world scene (the field or Wi-Fi) is requested and the pools go. Returns 0 once
 * the scene is left. */
bool TitleScene::update()
{
    int i;
    WorldSceneId scene;
    GameState *game_state;

    frame_reset();
    sound_update();
    title_object_pools[TITLE_POOL_PAGE_LOADER]->update();
    title_object_pools[TITLE_POOL_10TH_LOGO]->update();
    title_object_pools[TITLE_POOL_MMV_LOGO]->update();
    title_object_pools[TITLE_POOL_NAT_LOGO]->update();
    title_object_pools[TITLE_POOL_LICENSE_LOGO]->update();
    title_object_pools[TITLE_POOL_LANGUAGE_MAIN]->update();
    title_object_pools[TITLE_POOL_TITLE_MAIN]->update();
    title_object_pools[TITLE_POOL_WIFI_INIT]->update();
    switch (state) {
    case TITLE_SCENE_RUN:
        break;
    case TITLE_SCENE_FADE_OUT:
        if (brightness_fade_active(1) || brightness_fade_active(0))
            break;
        for (i = 0; i < TITLE_POOL_COUNT; i++) {
            if (title_object_pools[i] != 0) {
                title_object_pools[i]->release_all();
                title_object_pools[i]->update();
            }
        }
        BillboardDrawList::instance()->clear();
        WidgetList::instance()->clear();
        sound_stop_sequence(1, SOUND_VOICE_BGM);
        state = TITLE_SCENE_LEAVE;
        break;
    case TITLE_SCENE_LEAVE:
        if (brightness_fade_active(1) || brightness_fade_active(0))
            break;
        scene = WORLD_SCENE_FIELD;
        game_state = GameState::instance();
        switch (choice) {
        case TITLE_CHOICE_NEW_GAME:
            game_state->continued_set(0);
            break;
        case TITLE_CHOICE_WIFI:
            sound_stop_sequence(1, SOUND_VOICE_BGM);
            scene = WORLD_SCENE_WIFI_SETUP;
            game_state->continued_set(0);
            break;
        case TITLE_CHOICE_CONTINUE:
            game_state->continued_set(1);
            break;
        }
        game_state->save_slot_clear();
        SceneManager::instance()->request(scene);
        for (i = 0; i < TITLE_POOL_COUNT; i++) {
            if (title_object_pools[i] != 0)
                delete title_object_pools[i];
        }
        soft_reset_allowed = 1;
        return false;
    }
    brightness_fade_update();
    return true;
}

/* The 3D background, the pools' sprites, then the billboards and
 * the widgets. */
void TitleScene::render()
{
    colors_apply();
    title_object_pools[TITLE_POOL_PAGE_LOADER]->render();
    title_object_pools[TITLE_POOL_10TH_LOGO]->render();
    title_object_pools[TITLE_POOL_MMV_LOGO]->render();
    title_object_pools[TITLE_POOL_NAT_LOGO]->render();
    title_object_pools[TITLE_POOL_LICENSE_LOGO]->render();
    title_object_pools[TITLE_POOL_LANGUAGE_MAIN]->render();
    title_object_pools[TITLE_POOL_TITLE_MAIN]->render();
    title_object_pools[TITLE_POOL_WIFI_INIT]->render();
    NNS_G2dSetupSoftwareSpriteCamera();
    BillboardDrawList::instance()->sort(0);
    BillboardDrawList::instance()->draw();
    WidgetList::instance()->render();
}

/* The pools' vblank pass. */
void TitleScene::vblank()
{
    title_object_pools[TITLE_POOL_PAGE_LOADER]->vblank();
    title_object_pools[TITLE_POOL_10TH_LOGO]->vblank();
    title_object_pools[TITLE_POOL_MMV_LOGO]->vblank();
    title_object_pools[TITLE_POOL_NAT_LOGO]->vblank();
    title_object_pools[TITLE_POOL_LICENSE_LOGO]->vblank();
    title_object_pools[TITLE_POOL_LANGUAGE_MAIN]->vblank();
    title_object_pools[TITLE_POOL_TITLE_MAIN]->vblank();
    title_object_pools[TITLE_POOL_WIFI_INIT]->vblank();
}

/* The display off and every VRAM bank released, the 2D and 3D engines set up again, the light
 * and the material white. */
void TitleScene::display_init()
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

/* The frame's draw and widget lists emptied, the 3D state reset. */
void TitleScene::frame_reset()
{
    BillboardDrawList::instance()->clear();
    WidgetList::instance()->clear();
    G3X_Reset();
    G3X_ResetMtxStack();
}

/* An empty polygon list with the light in light_r, light_g, light_b and a white ambient, and the
 * clear color. */
void TitleScene::colors_apply()
{
    G3_MaterialColorDiffAmb(GX_RGB(light_r, light_g, light_b), GX_RGB(31, 31, 31), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Begin(GX_BEGIN_TRIANGLES);
    G3_End();
    NNS_G3dGlbLightVector(GX_LIGHTID_0, 0, -FX16_ONE, -FX16_ONE);
    NNS_G3dGlbLightColor(GX_LIGHTID_0, GX_RGB(light_r, light_g, light_b));
    G3X_SetClearColor(GX_RGB(31, 31, 31), 31, 0x7fff, 63, FALSE);
}

/* TitleMain's menu choice: the selection kept, both screens fade out. */
void TitleScene::choice_confirm(u8 choice)
{
    this->choice = choice;
    state = TITLE_SCENE_FADE_OUT;
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 1, 1);
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 1, 0);
}

/* The page object; the page state idle on the Wi-Fi start page. */
TitlePageLoader::TitlePageLoader(TitleScene *scene)
{
    this->scene = scene;
    title_page_state.page = 0;
    title_page_state.step = TITLE_PAGE_STEP_IDLE;
    title_page_state.current_id = TITLE_PAGE_WIFI_INIT;
}

TitlePageLoader::~TitlePageLoader()
{
}

/* Once both fades are done, one step of a requested page change (TitlePageStep).
 * TITLE_PAGE_UNK_37 is taken but builds nothing. */
bool TitlePageLoader::update()
{
    if (!brightness_fade_active(1) && !brightness_fade_active(0)) {
        switch (title_page_state.step) {
        case TITLE_PAGE_STEP_RELEASE:
            page_release();
            title_page_state.step = TITLE_PAGE_STEP_TAKE_REQUEST;
            break;
        case TITLE_PAGE_STEP_TAKE_REQUEST:
            title_page_state.step = TITLE_PAGE_STEP_BUILD;
            if (title_page_state.pending_id == TITLE_PAGE_UNK_37) {
                title_page_state.current_id = title_page_state.pending_id;
                title_page_state.pending_id = TITLE_PAGE_NONE;
                title_page_state.step = TITLE_PAGE_STEP_IDLE;
            }
            break;
        case TITLE_PAGE_STEP_BUILD:
            page_build();
            if (title_page_state.fade != 0) {
                brightness_fade_start(BRIGHTNESS_FADE_FROM_WHITE, 0, 1);
                brightness_fade_start(BRIGHTNESS_FADE_FROM_WHITE, 0, 0);
            }
            title_page_state.current_id = title_page_state.pending_id;
            title_page_state.pending_id = TITLE_PAGE_NONE;
            title_page_state.step = TITLE_PAGE_STEP_FADE_IN;
            break;
        case TITLE_PAGE_STEP_FADE_IN:
            title_page_state.step = TITLE_PAGE_STEP_IDLE;
            break;
        case TITLE_PAGE_STEP_IDLE:
            if (title_page_state.current_id == TITLE_PAGE_UNK_37) {
                title_page_state.current_id = TITLE_PAGE_NONE;
                title_page_state.pending_id = TITLE_PAGE_NONE;
            }
            break;
        }
    }
    return true;
}

/* Request page `id` once the page state is idle; with `fade` both screens fade
 * out first. 0 while a change is under way. */
bool title_page_request(u8 id, bool fade)
{
    if (title_page_state.step != TITLE_PAGE_STEP_IDLE)
        return false;
    title_page_state.pending_id = id;
    title_page_state.fade = fade;
    if (fade) {
        brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 0, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 0, 0);
    }
    title_page_state.step = TITLE_PAGE_STEP_RELEASE;
    return true;
}

/* The same for a page that has faded the screens itself and ends itself (its update returns false):
 * no fade out and no release step. title_page_state.fade keeps the last request's value, so the new
 * page still fades in when that request had asked for a fade. */
bool title_page_request_no_release(TitlePageId id)
{
    if (title_page_state.step != TITLE_PAGE_STEP_IDLE)
        return false;
    title_page_state.pending_id = id;
    title_page_state.step = TITLE_PAGE_STEP_TAKE_REQUEST;
    return true;
}

/* The current page released (the pool's next update deletes it). */
void TitlePageLoader::page_release()
{
    if (title_page_state.page != 0)
        title_page_state.page->release = 1;
}

/* The requested page, built in its pool. */
void TitlePageLoader::page_build()
{
    switch (title_page_state.pending_id) {
    case TITLE_PAGE_NAT_LOGO:
        title_page_state.page = new (title_object_pools[TITLE_POOL_NAT_LOGO]) NATLogo;
        break;
    case TITLE_PAGE_LICENSE_LOGO:
        title_page_state.page = new (title_object_pools[TITLE_POOL_LICENSE_LOGO]) LicenseLogo;
        break;
    case TITLE_PAGE_LANGUAGE_MAIN:
        title_page_state.page = new (title_object_pools[TITLE_POOL_LANGUAGE_MAIN]) LanguageMain;
        break;
    case TITLE_PAGE_MMV_LOGO:
        title_page_state.page = new (title_object_pools[TITLE_POOL_MMV_LOGO]) MMVLogo(scene);
        break;
    case TITLE_PAGE_10TH_LOGO:
        title_page_state.page = new (title_object_pools[TITLE_POOL_10TH_LOGO]) TenthLogo(scene);
        break;
    case TITLE_PAGE_TITLE_MAIN:
        title_page_state.page = new (title_object_pools[TITLE_POOL_TITLE_MAIN]) TitleMain(scene);
        break;
    case TITLE_PAGE_WIFI_INIT:
        title_page_state.page = new (title_object_pools[TITLE_POOL_WIFI_INIT]) WifiInit;
        break;
    }
}

/* Unused: no code writes or reads it, and its purpose is unknown. */
u32 title_unk_word;

TitlePageState title_page_state;

/* Unused: no code writes or reads them. */
static u32 s_unk_0216f410[4];
