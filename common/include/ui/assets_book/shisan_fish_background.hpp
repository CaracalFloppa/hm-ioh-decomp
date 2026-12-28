/* shisan_fish_background.hpp: the fish page's background. */
#ifndef IOH_SHISAN_FISH_BACKGROUND_HPP
#define IOH_SHISAN_FISH_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanFish;

/* The fish page's background: the page background, the fish drawing and the title picture. Created
 * by the page constructor (stored at ShisanFish::background) and drawn by the page's draw. */
struct ShisanFishBackground {
    ShisanFishBackground(ShisanFish *page);
    virtual ~ShisanFishBackground();
    void draw();

    ShisanFish *page;
    CellSprite *sprites[2]; /* the page (fishing_00) and the fish drawing (fishing_01) */
    CellSprite *title;      /* the title picture (fishing_title) */
};

IOH_CHECK_OFFSET(ShisanFishBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanFishBackground, sprites, 0x08);
IOH_CHECK_OFFSET(ShisanFishBackground, title, 0x10);
IOH_CHECK_SIZE(ShisanFishBackground, 0x14);

#endif
