/* screen_fade.hpp: the header of screen_fade.cpp: ScreenFade, the color fade over the field, and
 * byte_swap, with which its constructor puts the fade's two alphas in order. */
#ifndef IOH_SCREEN_FADE_HPP
#define IOH_SCREEN_FADE_HPP

#include "common/types.h"

#include "game/field/field_object.hpp"

#include "system/sprite/sprite_types.hpp"

/* A ScreenFade's r, g and b at their brightest (5 bits each), and its alpha fully opaque (0:
 * clear). */
#define SCREEN_FADE_COLOR_FULL 31
#define SCREEN_FADE_ALPHA_OPAQUE 31

/* ScreenFade::mode: how the alpha moves. */
enum ScreenFadeMode {
    SCREEN_FADE_RISE, /* up to the target */
    SCREEN_FADE_FALL, /* down to the target */
    SCREEN_FADE_HOLD, /* the one alpha (the holding constructor) */
};

/* Swap two bytes. */
void byte_swap(u8 *first, u8 *second);

/* The color fade over the field: a field object that steps the full-screen FADE sprite's alpha
 * from one level to another in the given color, or holds one alpha (SCREEN_FADE_HOLD). */
struct ScreenFade : FieldObject {
    /* Fade in color r/g/b (0..31) from alpha `from` to `to`; `speed` < 0 steps 2 every
     * -speed + 1 frames, 0 steps 2 a frame, > 0 steps 2 * speed + 2 a frame. */
    ScreenFade(int red, int green, int blue, int speed, u8 from, u8 to, u8 mode,
               CellSprite *sprite);
    ScreenFade(int red, int green, int blue, u8 alpha, CellSprite *sprite); /* hold `alpha` */
    virtual ~ScreenFade();
    virtual bool update(); /* one step every delay+1 frames; always 1 */
    virtual void render(); /* queue the sprite on the billboard draw list */
    void set_depth(int z); /* the sprite's z (CellSprite::set_depth) */

    u8 mode;            /* ScreenFadeMode */
    u8 step;            /* alpha per step */
    u8 target;          /* the alpha the fade ends at */
    s32 ticks;          /* frames since the last step */
    s32 delay;          /* frames skipped between steps */
    CellSprite *sprite; /* the FADE sprite: rect.alpha is its alpha, tint its color */
};
IOH_CHECK_OFFSET(ScreenFade, mode, 0x24);
IOH_CHECK_OFFSET(ScreenFade, target, 0x26);
IOH_CHECK_OFFSET(ScreenFade, delay, 0x2C);
IOH_CHECK_OFFSET(ScreenFade, sprite, 0x30);
IOH_CHECK_SIZE(ScreenFade, 0x34);
IOH_CHECK_OFFSET(ScreenFade, ticks, 0x28);

#endif
