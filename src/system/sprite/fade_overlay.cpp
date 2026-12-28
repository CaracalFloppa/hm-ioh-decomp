/* fade_overlay.cpp: the fade overlay, the one global FadeOverlay that holds the FADE screen sprite
 * and the ScreenFade running on it. */
#include "system/sprite/fade_overlay.hpp"

#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/sprite/sprite.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

FadeOverlay::FadeOverlay()
{
    sprite = 0;
    fade = 0;
}

FadeOverlay::~FadeOverlay()
{
    retire_fade();
}

/* The full-screen FADE sprite; a running fade draws on it. */
void FadeOverlay::create_sprite()
{
    sprite = sprite_create_screen_sized("rom/effect/FADE.NCBR", "rom/effect/FADE.NCLR", 128, 96,
                                        320, 256, 0);
    if (fade != 0)
        fade->sprite = sprite;
}

/* Stop the running fade and delete the screen sprite. */
void FadeOverlay::release()
{
    retire_fade();
    if (sprite != 0) {
        CellSprite::destroy(sprite);
        sprite = 0;
    }
}

/* Release the running fade and start a new one. */
void FadeOverlay::start_fade(int red, int green, int blue, s8 speed, u8 from, u8 to, u8 mode)
{
    if (fade != 0)
        fade->release = 1;
    fade = new (g_object_manager.pool[POOL_SCREEN_FADE])
        ScreenFade(red, green, blue, speed, from, to, mode, sprite);
}

/* Release the running fade and hold color r/g/b at `alpha`. */
void FadeOverlay::show_tint(int red, int green, int blue, u8 alpha)
{
    if (fade != 0)
        fade->release = 1;
    fade =
        new (g_object_manager.pool[POOL_SCREEN_FADE]) ScreenFade(red, green, blue, alpha, sprite);
}

/* The running fade's depth. */
void FadeOverlay::set_depth(int z)
{
    if (fade != 0)
        fade->set_depth(z);
}

/* Release the running fade. */
void FadeOverlay::stop_fade()
{
    retire_fade();
}
