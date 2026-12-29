/* scene_request.cpp: the field's scene requests. A menu or script asks for a screen (a menu, the
 * diary, a shop, the field itself with its HUD) with SceneRequest::begin / submit; the field's one
 * SceneRequest node (FieldScene builds it) then steps the request each frame (SceneRequestState).
 * The request state is the class's static record. */
#include "game/field/scene_request.hpp"

#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/calendar/Calendar.hpp"
#include "game/cooking/Cook.hpp"
#include "game/field/Game.hpp"
#include "game/field/map3d.hpp"
#include "game/game_state/game_state.hpp"
#include "game/shops/ShopMain.hpp"

#include "system/objects/object_node.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"

#include "ui/assets_book/ShisanMain.hpp"
#include "ui/diary/Diary.hpp"
#include "ui/field/MiniMap.hpp"
#include "ui/field/SubEvent.hpp"
#include "ui/field/SubTutorial.hpp"
#include "ui/name_entry/InputBirthday.hpp"
#include "ui/name_entry/InputScreen.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxTool.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/ruck.hpp"
#include "ui/title/OpeningScreen.hpp"
#include "ui/title/Staffroll.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SCENE_FADE_SPEED 4 /* for brightness_fade_start: five brightness steps a frame */

// --------------------
// DATA
// --------------------

SceneRequestRecord SceneRequest::s_record;

// --------------------
// FUNCTIONS
// --------------------

/* Reset the record to ready and pick the first screen: the diary (a new game's file or a
 * load) while no save slot is chosen (GameState::save_slot -1), else the mini map. */
SceneRequest::SceneRequest(FieldScene *scene)
{
    this->scene = scene;
    s_record.screen = 0;
    s_record.state = SCENE_STATE_READY;
    BillboardDrawList::instance()->in_world_scene = 1;
    WidgetList::instance()->in_world_scene = 1;
    if (GameState::instance()->save_slot_get() == -1) {
        if (GameState::instance()->is_new_game()) {
            s_record.built_scene = SCENE_DIARY_NEW_GAME_FILE;
            s_record.screen = new (g_object_manager.pool[POOL_DIARY_SCREEN])
                DiaryScreen(this->scene, DIARY_NEW_GAME_FILE);
        } else {
            s_record.built_scene = SCENE_DIARY_LOAD;
            s_record.screen =
                new (g_object_manager.pool[POOL_DIARY_SCREEN]) DiaryScreen(this->scene, DIARY_LOAD);
        }
    } else {
        s_record.built_scene = SCENE_HUD;
        s_record.screen = MiniMap::open();
    }
    saved_type = MAP_NONE;
}

SceneRequest::~SceneRequest()
{
}

/* One phase a frame, while neither of the two displays fades. */
bool SceneRequest::update()
{
    if (!brightness_fade_active(FADE_SCREEN_MAIN) && !brightness_fade_active(FADE_SCREEN_SUB)) {
        switch (s_record.state) {
        case SCENE_STATE_RETIRE:
            screen_retire();
            s_record.state = SCENE_STATE_DETACH_WORLD;
            break;
        case SCENE_STATE_DETACH_WORLD:
            if (!keeps_world(s_record.requested_scene)) {
                if (scene->map3d != 0) {
                    saved_type = scene->map3d->type;
                    scene->map3d->release = 1;
                }
                scene->map3d = 0;
            }
            s_record.state = SCENE_STATE_REBUILD_WORLD;
            break;
        case SCENE_STATE_REBUILD_WORLD: {
            s_record.state = SCENE_STATE_BUILD;
            if (keeps_world(s_record.requested_scene) && s_record.screen != 0 &&
                !keeps_world(s_record.built_scene) && saved_type != MAP_NONE) {
                if (s_record.requested_scene == SCENE_SUB_EVENT) {
                    new (g_object_manager.pool[POOL_MAP3D])
                        Map3d((MapId)saved_type, scene,
                              (signed char)GameState::instance()->festival_decoration_get(
                                  s_record.sub_event_title));
                } else {
                    new (g_object_manager.pool[POOL_MAP3D]) Map3d((MapId)saved_type, scene, -1);
                }
            }
            /* SCENE_EMPTY ends the request here, before the build and the fade-in: with `fade`
             * set the screens stay black. */
            if (s_record.requested_scene == SCENE_EMPTY) {
                s_record.built_scene = s_record.requested_scene;
                s_record.requested_scene = SCENE_NONE;
                s_record.state = SCENE_STATE_READY;
            }
            break;
        }
        case SCENE_STATE_BUILD:
            screen_create();
            s_record.built_scene = s_record.requested_scene;
            s_record.requested_scene = SCENE_NONE;
            s_record.state = SCENE_STATE_FADE_IN;
            break;
        case SCENE_STATE_FADE_IN:
            if (s_record.fade != 0) {
                brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, SCENE_FADE_SPEED,
                                      FADE_SCREEN_MAIN);
                brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, SCENE_FADE_SPEED,
                                      FADE_SCREEN_SUB);
            }
            s_record.state = SCENE_STATE_SETTLE;
            break;
        case SCENE_STATE_SETTLE:
            s_record.state = SCENE_STATE_READY;
            break;
        case SCENE_STATE_READY:
            if (s_record.built_scene == SCENE_EMPTY) {
                s_record.built_scene = SCENE_NONE;
                s_record.requested_scene = SCENE_NONE;
            }
            break;
        }
    }
    return true;
}

/* What the menus, the scripts and the overlays call. */

/* Request scene `scene_id` (with the fade-out pair when `fade` is set); 0 while a request
 * is still running. */
bool SceneRequest::begin(int scene_id, bool fade)
{
    if (s_record.state != SCENE_STATE_READY) {
        return false;
    }
    s_record.requested_scene = scene_id;
    s_record.fade = fade;
    if (fade) {
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, SCENE_FADE_SPEED, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, SCENE_FADE_SPEED, FADE_SCREEN_SUB);
    }
    s_record.state = SCENE_STATE_RETIRE;
    return true;
}

/* Begin, with the SubEvent card's page and title (read back after commit). */
bool SceneRequest::submit(SceneId scene_id, int page, int title, bool fade)
{
    if (s_record.state != SCENE_STATE_READY) {
        return false;
    }
    s_record.requested_scene = scene_id;
    s_record.fade = fade;
    if (fade) {
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, SCENE_FADE_SPEED, FADE_SCREEN_MAIN);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, SCENE_FADE_SPEED, FADE_SCREEN_SUB);
    }
    s_record.state = SCENE_STATE_RETIRE;
    s_record.sub_event_page = page;
    s_record.sub_event_title = title;
    return true;
}

/* The scene the last request built. */
u8 SceneRequest::built_scene()
{
    return s_record.built_scene;
}

/* The current screen. */
ObjectNode *SceneRequest::screen()
{
    return s_record.screen;
}

/* Whether no request is running. */
bool SceneRequest::ready()
{
    return s_record.state == SCENE_STATE_READY;
}

/* Commit the SubEvent card's page and title. */
void SceneRequest::commit()
{
    s_record.committed_page = s_record.sub_event_page;
    s_record.committed_title = s_record.sub_event_title;
}

int SceneRequest::committed_page()
{
    return s_record.committed_page;
}

int SceneRequest::committed_title()
{
    return s_record.committed_title;
}

/* Whether scene `scene_id` keeps the field's 3D world (the HUD, a script's scene, the
 * tutorials). */
bool SceneRequest::keeps_world(int scene_id)
{
    switch (scene_id) {
    case SCENE_HUD:
    case SCENE_SUB_EVENT:
    case SCENE_TUTORIAL_BASIC_CONTROLS:
    case SCENE_TUTORIAL_GROW_CROPS:
    case SCENE_TUTORIAL_SHIPPING:
    case SCENE_TUTORIAL_GETTING_MATERIALS:
    case SCENE_TUTORIAL_ANIMAL_CARE:
    case SCENE_TUTORIAL_FISHING:
        return true;
    }
    return false;
}

/* Release the current screen. */
void SceneRequest::screen_retire()
{
    ObjectNode *widget = s_record.screen;
    if (widget != 0) {
        widget->release = 1;
    }
}

/* Build the requested screen into the record (0 when the pool is full). */
void SceneRequest::screen_create()
{

    WidgetList::instance()->in_world_scene = 0;
    BillboardDrawList::instance()->in_world_scene = 0;
    switch (s_record.requested_scene) {
    case SCENE_HUD:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen = MiniMap::open();
        return;
    case SCENE_CALENDAR:
        s_record.screen = new (g_object_manager.pool[POOL_CALENDAR]) Calendar(scene);
        return;
    case SCENE_RUCK:
        s_record.screen = new (g_object_manager.pool[POOL_RUCK]) Ruck(scene);
        return;
    case SCENE_COOK:
        s_record.screen = new (g_object_manager.pool[POOL_COOK]) Cook(scene);
        return;
    case SCENE_DIARY:
        s_record.screen =
            new (g_object_manager.pool[POOL_DIARY_SCREEN]) DiaryScreen(scene, DIARY_SAVE_OR_LOAD);
        return;
    case SCENE_DIARY_LOAD:
        s_record.screen = new (g_object_manager.pool[POOL_DIARY_SCREEN]) DiaryScreen(0, DIARY_LOAD);
        return;
    case SCENE_DIARY_NEW_GAME_FILE:
        s_record.screen =
            new (g_object_manager.pool[POOL_DIARY_SCREEN]) DiaryScreen(0, DIARY_NEW_GAME_FILE);
        return;
    case SCENE_INPUT_BIRTHDAY:
        s_record.screen = new (g_object_manager.pool[POOL_INPUT_BIRTHDAY]) InputBirthday(scene);
        return;
    case SCENE_SHISAN_MAIN:
        s_record.screen =
            new (g_object_manager.pool[POOL_SHISAN_MAIN]) ShisanMain(scene, SHISAN_MODE_BOOK, 0, 0);
        return;
    case SCENE_INPUT_SCREEN_TEST:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_TEST);
        return;
    case SCENE_TOOL_BOX:
        s_record.screen =
            new (g_object_manager.pool[POOL_BOX_TOOL]) BoxTool(scene, CONSOLE_KIND_TOOL_BOX);
        return;
    case SCENE_REFRIGERATOR:
        s_record.screen =
            new (g_object_manager.pool[POOL_BOX_TOOL]) BoxTool(scene, CONSOLE_KIND_REFRIGERATOR);
        return;
    case SCENE_CABINET:
        s_record.screen =
            new (g_object_manager.pool[POOL_BOX_TOOL]) BoxTool(scene, CONSOLE_KIND_CABINET);
        return;
    case SCENE_BEAUTY_BOX:
        s_record.screen =
            new (g_object_manager.pool[POOL_BOX_TOOL]) BoxTool(scene, CONSOLE_KIND_BEAUTY_BOX);
        return;
    case SCENE_QUALITY_IMPROVER:
        s_record.screen = new (g_object_manager.pool[POOL_BOX_TOOL])
            BoxTool(scene, CONSOLE_KIND_QUALITY_IMPROVER);
        return;
    case SCENE_BOX_SUTEKI:
        s_record.screen = new (g_object_manager.pool[POOL_BOX_SUTEKI]) BoxSuteki(scene);
        return;
    case SCENE_SHOP_GENERAL_STORE:
        s_record.screen = new ShopMain(scene, SHOP_KIND_GENERAL_STORE);
        return;
    case SCENE_SHOP_ACCESSORIES:
        s_record.screen = new ShopMain(scene, SHOP_KIND_ACCESSORIES);
        return;
    case SCENE_SHOP_ANIMAL_GOODS:
        s_record.screen = new ShopMain(scene, SHOP_KIND_ANIMAL_GOODS);
        return;
    case SCENE_SHOP_LUMBER_TOOLS:
        s_record.screen = new ShopMain(scene, SHOP_KIND_LUMBER);
        return;
    case SCENE_SHOP_BUILD_LIST:
        s_record.screen = new ShopMain(scene, SHOP_KIND_BUILDINGS);
        return;
    case SCENE_SHOP_NOODLE_RICE_MENU:
        s_record.screen = new ShopMain(scene, SHOP_KIND_DINER);
        return;
    case SCENE_SHOP_BREAD_MENU:
        s_record.screen = new ShopMain(scene, SHOP_KIND_CAFE);
        return;
    case SCENE_SHISAN_MAIN_CHICKENS:
        s_record.screen = new (g_object_manager.pool[POOL_SHISAN_MAIN])
            ShisanMain(scene, SHISAN_MODE_CHICKENS, 0, 0);
        return;
    case SCENE_SHISAN_MAIN_COWS:
        s_record.screen =
            new (g_object_manager.pool[POOL_SHISAN_MAIN]) ShisanMain(scene, SHISAN_MODE_COWS, 0, 0);
        return;
    case SCENE_SHISAN_MAIN_SHEEP:
        s_record.screen = new (g_object_manager.pool[POOL_SHISAN_MAIN])
            ShisanMain(scene, SHISAN_MODE_SHEEP, 0, 0);
        return;
    case SCENE_INPUT_SCREEN_NAME:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_NAME);
        return;
    case SCENE_INPUT_SCREEN_NICKNAME:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_NICKNAME);
        return;
    case SCENE_INPUT_SCREEN_CHILD_NAME:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_CHILD_NAME);
        return;
    case SCENE_INPUT_SCREEN_ISLAND_NAME:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_ISLAND_NAME);
        return;
    case SCENE_INPUT_SCREEN_RANCH_NAME:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_RANCH_NAME);
        return;
    case SCENE_INPUT_SCREEN_DOG:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_DOG_NAME);
        return;
    case SCENE_INPUT_SCREEN_HORSE:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_HORSE_NAME);
        return;
    case SCENE_INPUT_SCREEN_CHICK:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_CHICK_NAME);
        return;
    case SCENE_INPUT_SCREEN_CHICKEN:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_CHICKEN_NAME);
        return;
    case SCENE_INPUT_SCREEN_CALF:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_CALF_NAME);
        return;
    case SCENE_INPUT_SCREEN_COW:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_COW_NAME);
        return;
    case SCENE_INPUT_SCREEN_LAMB:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_LAMB_NAME);
        return;
    case SCENE_INPUT_SCREEN_SHEEP:
        s_record.screen =
            new (g_object_manager.pool[POOL_INPUT_SCREEN]) InputScreen(INPUT_MODE_SHEEP_NAME);
        return;
    case SCENE_SUB_EVENT:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen = new (g_object_manager.pool[POOL_SUB_EVENT])
            SubEvent(s_record.sub_event_page, s_record.sub_event_title);
        return;
    case SCENE_UNUSED_28:
    case SCENE_UNUSED_29:
    case SCENE_UNUSED_2A:
    case SCENE_UNUSED_2B:
        /* No screen is built: s_record.screen still points to the one screen_retire just released,
         * as for any id without a case. */
        break;
    case SCENE_STAFFROLL:
        s_record.screen = new Staffroll;
        return;
    case SCENE_OPENING_SCREEN:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen = new (g_object_manager.pool[POOL_OPENING_SCREEN]) OpeningScreen();
        return;
    case SCENE_TUTORIAL_BASIC_CONTROLS:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen =
            new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_BASIC_CONTROLS);
        return;
    case SCENE_TUTORIAL_GROW_CROPS:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen =
            new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_GROW_CROPS);
        return;
    case SCENE_TUTORIAL_SHIPPING:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen =
            new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_SHIPPING);
        return;
    case SCENE_TUTORIAL_GETTING_MATERIALS:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen =
            new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_GETTING_MATERIALS);
        return;
    case SCENE_TUTORIAL_ANIMAL_CARE:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen =
            new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_ANIMAL_CARE);
        return;
    case SCENE_TUTORIAL_FISHING:
        WidgetList::instance()->in_world_scene = 1;
        BillboardDrawList::instance()->in_world_scene = 1;
        s_record.screen = new (g_object_manager.pool[POOL_SUB_EVENT]) SubTutorial(TUTORIAL_FISHING);
        return;
    }
}
