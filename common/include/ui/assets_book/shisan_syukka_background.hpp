/* shisan_syukka_background.hpp: the shipping page's background. */
#ifndef IOH_SHISAN_SYUKKA_BACKGROUND_HPP
#define IOH_SHISAN_SYUKKA_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanSyukka;

/* The shipping page's background: the console background and the page background (syukka_00).
 * Created by the page constructor (stored at ShisanSyukka::background) and drawn by the page's
 * draw. */
struct ShisanSyukkaBackground {
    ShisanSyukkaBackground(ShisanSyukka *page);
    virtual ~ShisanSyukkaBackground();
    void draw();
    void init(); /* the constructor's sprites */

    ShisanSyukka *page;
    CellSprite *sprites[2]; /* the pattern the consoles share, the page (syukka_00) */
};

IOH_CHECK_OFFSET(ShisanSyukkaBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanSyukkaBackground, sprites, 0x08);
IOH_CHECK_SIZE(ShisanSyukkaBackground, 0x10);

#endif
