/* minigame_scene.hpp: the minigames' world scene, src/game/minigames/minigame_scene.cpp. */
#ifndef IOH_MINIGAME_SCENE_HPP
#define IOH_MINIGAME_SCENE_HPP

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"
#include "game/minigames/minigame_camera.hpp"

#include "system/objects/object_node.hpp"
#include "system/scene/scene_manager.hpp"

class Minigame;

/* The world scene that runs an animal's minigame (WORLD_SCENE_MINIGAME), which
 * SceneManager::update builds. It owns the minigame (one of three, by active_minigame_get),
 * the camera the minigames place, and the scene to request when it goes (exit_scene_id; the
 * destructor hands it to the SceneManager). A minigame calls fade_out when its last step is
 * done; once a screen has faded out (petting fades only the main one) the update sets
 * exit_scene_id to the field, and the next update returns 0, which releases the node. */
struct MinigameScene : ObjectNode {
    MinigameScene();
    virtual ~MinigameScene();
    virtual bool update();
    virtual void render();
    virtual void vblank();
    void fade_out(); /* fade out; the update waits for the fades */
    /* A block of g_scene_pool_table[WORLD_SCENE_MINIGAME]. */
    static void *operator new(size_t size);
    s32 ui_layer_z(SceneUiLayer layer); /* a UI layer's z depth */
    void init_hook();                   /* empty, from the constructor */
    void create_minigame();             /* the minigame for active_minigame_get */
    void play_sequence(int group, int sequence);
    void frame_reset();      /* before each update */
    bool exit_requested();   /* an exit scene is set */
    void post_update_hook(); /* empty, at the end of the update */

    Minigame *minigame; /* made by create_minigame, deleted by the destructor */
    MinigameCamera camera;
    /* the world scene the destructor requests; WORLD_SCENE_NONE until then */
    WorldSceneId exit_scene_id;
    bool fading_out; /* set by fade_out: the minigame stops updating */
};
IOH_CHECK_OFFSET(MinigameScene, minigame, 0x14);
IOH_CHECK_OFFSET(MinigameScene, camera, 0x18);
IOH_CHECK_OFFSET(MinigameScene, exit_scene_id, 0xA4);
IOH_CHECK_OFFSET(MinigameScene, fading_out, 0xA8);
IOH_CHECK_SIZE(MinigameScene, 0xAC);

/* The minigame's progress when the scene ends, -1 while none waits: the event script reads it back,
 * and the animal's mood bonus (animal_record.cpp) uses it up. */
extern int minigame_exit_progress;

int active_minigame_get(void);
void minigame_scene_lights_setup(void);

#endif
