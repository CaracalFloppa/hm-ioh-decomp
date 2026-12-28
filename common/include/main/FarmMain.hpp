/* FarmMain.hpp: the application object (FarmMain.cpp), built once by global_objects.cpp's static
 * initializer and run by NitroMain. */
#ifndef IOH_FARMMAIN_HPP
#define IOH_FARMMAIN_HPP

#include "common/types.h"

class DebugAssertDisplayCtx;
class SceneManager;

/* The application. The constructor brings up the SDK, the heap, the file system, the save device,
 * touch input, sound, the assert handler and the frame loop's object pool, then the scene manager
 * with the first scene. The one object is a global of the static initializer's file
 * (main/global_objects.hpp); NitroMain runs its frame loop. */

class GameApp
{
  public:
    GameApp();
    void run(); /* the frame loop, until the card is pulled out */
    virtual ~GameApp()
    {
    }

    DebugAssertDisplayCtx *assert_ctx; /* new ("FarmMain.cpp(263)"), installed */
    SceneManager *scene_manager;       /* in the frame loop's pool */
    s8 show_frame_meters; /* the frame loop prints its three frame-time meters while set */
};

IOH_CHECK_OFFSET(GameApp, assert_ctx, 0x04);
IOH_CHECK_OFFSET(GameApp, scene_manager, 0x08);
IOH_CHECK_OFFSET(GameApp, show_frame_meters, 0x0C);
IOH_CHECK_SIZE(GameApp, 0x10);

/* Set while the frame loop may take the L+R+START+SELECT soft reset; the title clears
 * it while it loads and sets it when the title is up; the Wi-Fi game clears it while it runs. */
extern bool soft_reset_allowed;

int frame_time_percent(float value);
void game_vblank_handler(void);
void game_vblank_handler_copy(void);
void soft_reset(u32 parameter);
void vblank_handler_install(bool alternate);

#endif
