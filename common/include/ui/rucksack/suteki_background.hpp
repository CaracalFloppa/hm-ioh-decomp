/* suteki_background.hpp: the background of the Wonderful console's tool view. */
#ifndef IOH_SUTEKI_BACKGROUND_HPP
#define IOH_SUTEKI_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct XbbTable;

/* The pictures of the Wonderful console's tool view: the title picture and the background. Created
 * by the BoxSutekiWeapon constructor and drawn by its render. */
struct SutekiBackground {
    SutekiBackground(XbbTable *gfx_table);
    virtual ~SutekiBackground();
    void submit();

    CellSprite *sprites[2]; /* the title picture, then the background */
};

IOH_CHECK_OFFSET(SutekiBackground, sprites, 0x04);
IOH_CHECK_SIZE(SutekiBackground, 0x0C);

#endif
