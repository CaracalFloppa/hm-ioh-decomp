/* screen_fade.cpp: the color fade over the field. The class is ScreenFade
 * (system/sprite/screen_fade.hpp), a FieldObject on the fade overlay's FADE sprite. */
#include "system/sprite/screen_fade.hpp"

#include "common/types.h"

#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Swap two bytes. */
void byte_swap(u8 *first, u8 *second)
{
    u8 saved = *first;
    *first = *second;
    *second = saved;
}

/* A fade from alpha `from` to `to` (SCREEN_FADE_FALL orders the pair high to low,
 * the others low to high). */
ScreenFade::ScreenFade(int red, int green, int blue, int speed, u8 from, u8 to, u8 mode,
                       CellSprite *sprite)
{
    this->mode = mode;
    (this->sprite = sprite)->draw_flags_set(CELL_SPRITE_TINTED);
    this->sprite->set_depth(9);

    if (this->mode == SCREEN_FADE_FALL) {
        if (from < to)
            byte_swap(&from, &to);
    } else {
        if (from > to)
            byte_swap(&from, &to);
    }

    this->sprite->rect.alpha = from;
    this->sprite->tint = GX_RGB(red, green, blue);
    target = to;

    if (mode != SCREEN_FADE_HOLD) {
        if (speed < 0) {
            delay = -speed;
            step = 2;
        } else if (speed == 0) {
            delay = 0;
            step = 2;
        } else if (speed > 0) {
            delay = 0;
            step = 2 * speed + 2;
        }
    } else {
        delay = 0;
        step = 0;
    }
    ticks = 0;
}

/* Hold color r/g/b at `alpha`. */
ScreenFade::ScreenFade(int red, int green, int blue, u8 alpha, CellSprite *sprite)
{
    (this->sprite = sprite)->draw_flags_set(CELL_SPRITE_TINTED);
    this->sprite->set_depth(9);
    this->sprite->rect.alpha = alpha;
    this->sprite->tint = GX_RGB(red, green, blue);
    mode = SCREEN_FADE_HOLD;
    delay = 0;
    step = 0;
    ticks = 0;
}

ScreenFade::~ScreenFade()
{
}

/* Every delay+1 frames, step the alpha toward the target. */
bool ScreenFade::update()
{
    ticks++;
    if (ticks > delay) {
        ticks = 0;
        if (mode == SCREEN_FADE_FALL) {
            if (sprite->rect.alpha > step + target)
                sprite->rect.alpha -= step;
            else
                sprite->rect.alpha = target;
        } else if (mode == SCREEN_FADE_RISE) {
            sprite->rect.alpha += step;
            if (sprite->rect.alpha > target)
                sprite->rect.alpha = target;
        }
    }
    return true;
}

/* Draw the sprite. */
void ScreenFade::render()
{
    BillboardDrawList::instance()->submit(sprite);
}

void ScreenFade::set_depth(int z)
{
    sprite->set_depth(z);
}
