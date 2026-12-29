/* scene_manager.cpp: the world scene manager, SceneManager (system/scene/scene_manager.hpp), and
 * its Singleton<SceneManager> functions. update constructs the scene classes in their new pools. */
#include "system/scene/scene_manager.hpp"

#include <nitro/fs/file.h>
#include <nitro/fs/overlay.h>

#include "common/heap.h"
#include "common/types.h"

#include "game/field/Game.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/minigames/test3d_scene.hpp"
#include "game/wifi/wifi_setup_scene.hpp"
#include "game/wifi/WifiGame.hpp"

#include "system/scene/field_entry_scene.hpp"

#include "ui/field/MiniMap.hpp"
#include "ui/title/title_scene.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

ObjectPool *g_scene_pool_table[WORLD_SCENE_NONE];

/* Each world scene's overlay, then the two resident ones. */
FSOverlayID scene_overlay_table[] = {
    /* WORLD_SCENE_FIELD_ENTRY */ 1,
    /* WORLD_SCENE_FIELD */ 2,
    /* WORLD_SCENE_MINIGAME */ 3,
    /* WORLD_SCENE_WIFI_SETUP */ 6,
    /* WORLD_SCENE_WIFI_GAME */ 5,
    /* WORLD_SCENE_TEST_3D */ 7,
    /* WORLD_SCENE_TITLE */ 4,
    /* WORLD_SCENE_RESIDENT_WIFI */ 8,
    /* WORLD_SCENE_RESIDENT_SCRATCH */ 9,
};

// --------------------
// FUNCTIONS
// --------------------

SceneManager::SceneManager()
{
    current = WORLD_SCENE_NONE;
    resident = WORLD_SCENE_NONE;
    next = WORLD_SCENE_NONE;
}

/* One step of the loader: release the scene's pool, delete it and swap the overlays, then load the
 * new scene's overlays, build its pool and construct the scene in it; every frame the current
 * scene's pool runs. */
bool SceneManager::update()
{
    if (state == SCENE_MANAGER_RELEASE) {
        g_scene_pool_table[current]->release_all();
        state = SCENE_MANAGER_UNLOAD;
    } else if (state == SCENE_MANAGER_UNLOAD) {
        delete g_scene_pool_table[current];
        /* Same overlay: nothing is unloaded, and the loads below read both overlays in again
         * over themselves (FS_LoadOverlay does not test for a loaded overlay). */
        if (loaded == scene_overlay_table[next]) {
            state = SCENE_MANAGER_LOAD;
        } else {
            FS_UnloadOverlay(MI_PROCESSOR_ARM9, scene_overlay_table[current]);
            FS_UnloadOverlay(MI_PROCESSOR_ARM9, scene_overlay_table[resident]);
            state = SCENE_MANAGER_LOAD;
        }
    }
    if (state == SCENE_MANAGER_LOAD) {
        FS_LoadOverlay(MI_PROCESSOR_ARM9, loaded = scene_overlay_table[next]);
        switch (next) {
        case WORLD_SCENE_WIFI_SETUP:
        case WORLD_SCENE_WIFI_GAME:
        case WORLD_SCENE_TITLE:
            resident = WORLD_SCENE_RESIDENT_WIFI;
            break;
        default:
            resident = WORLD_SCENE_RESIDENT_SCRATCH;
            break;
        }
        FS_LoadOverlay(MI_PROCESSOR_ARM9, scene_overlay_table[resident]);
        switch (next) {
        case WORLD_SCENE_FIELD_ENTRY:
            g_scene_pool_table[next] = new ObjectPool(sizeof(FieldEntryScene), 1);
            new (g_scene_pool_table[WORLD_SCENE_FIELD_ENTRY]) FieldEntryScene;
            break;
        case WORLD_SCENE_FIELD:
            g_scene_pool_table[next] = new ObjectPool(sizeof(FieldScene), 1);
            new (g_scene_pool_table[WORLD_SCENE_FIELD]) FieldScene;
            break;
        case WORLD_SCENE_MINIGAME:
            g_scene_pool_table[next] = new ObjectPool(sizeof(MinigameScene), 1);
            new MinigameScene; /* its operator new takes the block from the scene's pool */
            break;
        case WORLD_SCENE_WIFI_SETUP:
            g_scene_pool_table[next] = new ObjectPool(sizeof(WifiSetupScene), 1);
            new (g_scene_pool_table[WORLD_SCENE_WIFI_SETUP]) WifiSetupScene;
            break;
        case WORLD_SCENE_WIFI_GAME:
            g_scene_pool_table[next] = new ObjectPool(sizeof(WifiGame), 1);
            new (g_scene_pool_table[WORLD_SCENE_WIFI_GAME]) WifiGame;
            break;
        case WORLD_SCENE_TEST_3D:
            g_scene_pool_table[next] = new ObjectPool(sizeof(Test3DScene), 1);
            new (g_scene_pool_table[WORLD_SCENE_TEST_3D]) Test3DScene;
            break;
        case WORLD_SCENE_TITLE:
            g_scene_pool_table[next] = new ObjectPool(sizeof(TitleScene), 1);
            new (g_scene_pool_table[WORLD_SCENE_TITLE]) TitleScene;
            break;
        }
        state = SCENE_MANAGER_RUN;
        current = next;
        next = WORLD_SCENE_NONE;
    }
    g_scene_pool_table[current]->update();
    return true;
}

void SceneManager::render()
{
    g_scene_pool_table[current]->render();
}

/* The scene's V-blank pass, then the HUD's. */
void SceneManager::vblank()
{
    g_scene_pool_table[current]->vblank();
    hud_pool_vblank();
}

/* A request made with no scene on screen skips the teardown. */
void SceneManager::request(WorldSceneId scene)
{
    next = scene;
    state = current == WORLD_SCENE_NONE ? SCENE_MANAGER_LOAD : SCENE_MANAGER_RELEASE;
}
