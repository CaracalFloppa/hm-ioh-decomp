/* full_screen_sprite.hpp: the class of src/game/minigames/full_screen_sprite.cpp. */
#ifndef IOH_FULL_SCREEN_SPRITE_HPP
#define IOH_FULL_SCREEN_SPRITE_HPP

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"

/* FullScreenSprite: a 256x192 sprite centered on the screen, on SCENE_UI_LAYER_BACKGROUND: a
 * minigame's background picture. */
class FullScreenSprite
{
  public:
    FullScreenSprite();
    ~FullScreenSprite(); /* release */

    void create(const char *tiles, const char *palette);
    void release();
    void submit();

    SpriteHandle sprite;
};
IOH_CHECK_SIZE(FullScreenSprite, 0x4);

#endif
