/* The fade overlay: the screen sprite a ScreenFade tints (the master-brightness fades of the two
 * screens are brightness_fade.cpp's, system/sprite/brightness_fade.hpp). */
#ifndef IOH_FADE_OVERLAY_HPP
#define IOH_FADE_OVERLAY_HPP

#include "common/singleton.h"
#include "common/types.h"

#include "game/field/field_object.hpp"

#include "system/sprite/screen_fade.hpp"
#include "system/sprite/sprite_types.hpp"

/* The fade overlay: the one global object, a Singleton<FadeOverlay>. It owns the FADE.NCBR screen
 * sprite and the running ScreenFade on it. */
class FadeOverlay : public Singleton<FadeOverlay>
{
  public:
    FadeOverlay();
    virtual ~FadeOverlay();
    void create_sprite(); /* the screen sprite (also the running fade's) */
    void release();       /* stop the fade, delete the screen sprite */
    /* Replace the running fade with a new ScreenFade (see its constructor). */
    void start_fade(int red, int green, int blue, s8 speed, u8 from, u8 to, u8 mode);
    void show_tint(int red, int green, int blue, u8 alpha); /* hold one alpha */
    void set_depth(int z);                                  /* the running fade's z */
    void stop_fade();                                       /* release the running fade */

  private:
    void retire_fade()
    {
        if (fade != 0) {
            fade->release = 1;
            fade = 0;
        }
    }

  public:
    ScreenFade *fade;   /* the running fade; replaced by each new one */
    CellSprite *sprite; /* the FADE.NCBR screen sprite (create_sprite) */
};
IOH_CHECK_OFFSET(FadeOverlay, fade, 0x04);
IOH_CHECK_OFFSET(FadeOverlay, sprite, 0x08);
IOH_CHECK_SIZE(FadeOverlay, 0x0C);

#endif
