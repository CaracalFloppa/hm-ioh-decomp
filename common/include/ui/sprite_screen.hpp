/* sprite_screen.hpp: SpriteScreen, the sprite base of the upper-screen Sub* screens. */
#ifndef IOH_SPRITE_SCREEN_HPP
#define IOH_SPRITE_SCREEN_HPP

#include "common/types.h"

/* Sprite-screen base: a class with no data whose constructor resets the sprite layer, sets the
 * screen bounds (-32,-32,288,224) and clears the first 96 bytes of the OAM shadow
 * sub_oam_shadow; the destructor hides every OBJ of both engines' OAM. A base of the Sub*
 * screens that draw sprites, not a screen itself. */
struct SpriteScreen {
    SpriteScreen();
    virtual ~SpriteScreen();
};

IOH_CHECK_SIZE(SpriteScreen, 0x4);

#endif
