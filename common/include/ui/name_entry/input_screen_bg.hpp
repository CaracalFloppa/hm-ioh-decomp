/* input_screen_bg.hpp: the name entry screen's background. */
#ifndef IOH_INPUT_SCREEN_BG_HPP
#define IOH_INPUT_SCREEN_BG_HPP

#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/sprite_types.hpp"

/* The name entry screen's background (input_screen_bg.cpp), built by the InputScreen constructor;
 * the characters on it are the keyboard's. */
struct InputScreenBg {
    InputScreenBg(int depth, XbbTable *gfx_table,
                  int with_background); /* InputScreen's constructor */
    virtual ~InputScreenBg();
    void render(); /* InputScreen::render */

    CellSprite *console_background; /* console_bg_sprite_create's picture */
    CellSprite *sprite;             /* the screen's own picture */
};

IOH_CHECK_OFFSET(InputScreenBg, console_background, 0x04);
IOH_CHECK_OFFSET(InputScreenBg, sprite, 0x08);
IOH_CHECK_SIZE(InputScreenBg, 0x0C);

#endif
