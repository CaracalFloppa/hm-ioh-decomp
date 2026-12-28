/* shisan_syushi_background.hpp: the balance sheet's background. */
#ifndef IOH_SHISAN_SYUSHI_BACKGROUND_HPP
#define IOH_SHISAN_SYUSHI_BACKGROUND_HPP

#include "common/types.h"

struct Cell;
struct CellSprite;
struct XbbTable;

/* The balance sheet's background: the title picture, the page background and the season picture.
 * Created by the ShisanSyushi constructor (stored at ShisanSyushi::background) from the page's gfx
 * table; updated and drawn by the page. */
struct ShisanSyushiBackground {
    ShisanSyushiBackground(XbbTable *gfx_table);
    virtual ~ShisanSyushiBackground();
    bool update();
    void draw();

    CellSprite *sprites[2]; /* the title picture (syushi_title), the page (syushi_00) */
    Cell *season;           /* the season's picture, one sequence per season (syushi_season) */
};

IOH_CHECK_OFFSET(ShisanSyushiBackground, sprites, 0x04);
IOH_CHECK_OFFSET(ShisanSyushiBackground, season, 0x0C);
IOH_CHECK_SIZE(ShisanSyushiBackground, 0x10);

#endif
