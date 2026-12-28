/* shisan_inhabitant_background.hpp: the inhabitant page's background. */
#ifndef IOH_SHISAN_INHABITANT_BACKGROUND_HPP
#define IOH_SHISAN_INHABITANT_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanInhabitant;

/* ShisanInhabitantBackground::sprites. */
enum InhabitantBackgroundSprite {
    INHABITANT_BACKGROUND_PAGE,  /* inhabitant_00: the page background */
    INHABITANT_BACKGROUND_TITLE, /* inhabitant_title: the title picture */
    INHABITANT_BACKGROUND_LIST,  /* inhabitant_bg: the list's background */
    INHABITANT_BACKGROUND_SPRITE_COUNT
};

/* The inhabitant page's background: the page background, the title picture and the list's
 * background. Created by the page constructor (stored at ShisanInhabitant::background) and drawn by
 * the page's draw. */
struct ShisanInhabitantBackground {
    ShisanInhabitantBackground(ShisanInhabitant *page);
    virtual ~ShisanInhabitantBackground();
    void draw();

    ShisanInhabitant *page;
    CellSprite *sprites[INHABITANT_BACKGROUND_SPRITE_COUNT];
};

IOH_CHECK_OFFSET(ShisanInhabitantBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanInhabitantBackground, sprites, 0x08);
IOH_CHECK_SIZE(ShisanInhabitantBackground, 0x14);

#endif
