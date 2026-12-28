/* shisan_cook_background.hpp: the cooking page's background. */
#ifndef IOH_SHISAN_COOK_BACKGROUND_HPP
#define IOH_SHISAN_COOK_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanCook;

/* The cooking page's background: the console background and the page background (cooking_00).
 * Created by the page constructor (stored at ShisanCook::background) and drawn by the page's
 * draw. */
struct ShisanCookBackground {
    ShisanCookBackground(ShisanCook *page);
    virtual ~ShisanCookBackground();
    void draw();

    ShisanCook *page;
    CellSprite *console_background; /* the pattern the consoles share */
    CellSprite *background;         /* the page (cooking_00) */
};

IOH_CHECK_OFFSET(ShisanCookBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanCookBackground, console_background, 0x08);
IOH_CHECK_OFFSET(ShisanCookBackground, background, 0x0C);
IOH_CHECK_SIZE(ShisanCookBackground, 0x10);

#endif
