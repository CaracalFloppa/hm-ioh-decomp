/* shisan_mineral_background.hpp: the minerals page's background. */
#ifndef IOH_SHISAN_MINERAL_BACKGROUND_HPP
#define IOH_SHISAN_MINERAL_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanMineral;

/* The minerals page's background: the page background and the title picture. Created by the page
 * constructor (stored at ShisanMineral::background) and drawn by the page's draw. */
struct ShisanMineralBackground {
    ShisanMineralBackground(ShisanMineral *page);
    virtual ~ShisanMineralBackground();
    void draw();

    ShisanMineral *page;
    CellSprite *background; /* the page (mineral_00) */
    CellSprite *title;      /* the title picture (mineral_title) */
};

IOH_CHECK_OFFSET(ShisanMineralBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanMineralBackground, background, 0x08);
IOH_CHECK_OFFSET(ShisanMineralBackground, title, 0x0C);
IOH_CHECK_SIZE(ShisanMineralBackground, 0x10);

#endif
