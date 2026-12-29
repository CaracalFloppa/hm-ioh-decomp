/* scene_manager.hpp: SceneManager: the world scenes (the field, the minigames, Wi-Fi, the title),
 * each with its own overlay and object pool, one at a time. The menus inside the field are
 * SceneRequest's (game/field/scene_request.hpp).
 *
 * A request names a world scene; the manager's update releases the current scene's pool, swaps the
 * overlays (scene_overlay_table), builds a new object pool for the scene and constructs the scene
 * object in it. render and vblank pass the current scene's pool on. */
#ifndef IOH_SCENE_MANAGER_HPP
#define IOH_SCENE_MANAGER_HPP

#include "common/singleton.h"
#include "common/types.h"

#include "system/objects/object_node.hpp"

/* The world scenes (SceneManager::request), named by the scene class update constructs. */
enum WorldSceneId {
    WORLD_SCENE_FIELD_ENTRY = 0, /* FieldEntryScene: requests WORLD_SCENE_FIELD at once */
    WORLD_SCENE_FIELD = 1,
    WORLD_SCENE_MINIGAME = 2, /* MinigameScene: petting, milking and shearing */
    WORLD_SCENE_WIFI_SETUP = 3,
    WORLD_SCENE_WIFI_GAME = 4,
    WORLD_SCENE_TEST_3D = 5,
    WORLD_SCENE_TITLE = 6,
    /* not scenes: scene_overlay_table's resident overlays (SceneManager::resident) */
    WORLD_SCENE_RESIDENT_WIFI = 7,    /* the Wi-Fi library: with the Wi-Fi scenes and the title */
    WORLD_SCENE_RESIDENT_SCRATCH = 8, /* the scratch buffer (scratch_buffer): with the others */
    WORLD_SCENE_NONE = 9,
};

/* SceneManager::state: the loader's steps. */
enum SceneManagerState {
    SCENE_MANAGER_RELEASE, /* release the current scene's pool */
    SCENE_MANAGER_UNLOAD,  /* delete it and unload its overlays */
    SCENE_MANAGER_LOAD,    /* load the next scene's overlays and build it */
    SCENE_MANAGER_RUN,
};

class SceneManager : public ObjectNode, public Singleton<SceneManager>
{
  public:
    SceneManager();
    virtual ~SceneManager()
    {
    }
    virtual bool update(); /* the loader state machine */
    virtual void render();
    virtual void vblank();
    void request(WorldSceneId scene); /* arm the loader for world scene `scene` */

    WorldSceneId current; /* the scene on screen: index into g_scene_pool_table */
    /* the resident overlay's slot in scene_overlay_table: WORLD_SCENE_RESIDENT_* */
    WorldSceneId resident;
    WorldSceneId next; /* the requested scene, WORLD_SCENE_NONE once it is built */
    s32 loaded;        /* the scene overlay that is loaded */
    SceneManagerState state;
};

IOH_CHECK_OFFSET(SceneManager, current, 0x18);
IOH_CHECK_OFFSET(SceneManager, next, 0x20);
IOH_CHECK_OFFSET(SceneManager, state, 0x28);
IOH_CHECK_SIZE(SceneManager, 0x2C);

extern ObjectPool
    *g_scene_pool_table[WORLD_SCENE_NONE]; /* each world scene's object pool, by scene id */

#endif
