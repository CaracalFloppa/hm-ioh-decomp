/* full_screen_sprite.cpp: a sprite covering the screen.
 *
 * The class is in game/minigames/full_screen_sprite.hpp.
 */
#include "game/minigames/full_screen_sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

FullScreenSprite::FullScreenSprite()
{
}

FullScreenSprite::~FullScreenSprite()
{
    release();
}

void FullScreenSprite::create(const char *tiles, const char *palette)
{
    release();
    sprite.create_sized(tiles, palette, 0x80, 0x60, 0x100, 0xC0, SCENE_UI_LAYER_BACKGROUND);
}

void FullScreenSprite::release()
{
    sprite.release();
}

void FullScreenSprite::submit()
{
    sprite.submit();
}
