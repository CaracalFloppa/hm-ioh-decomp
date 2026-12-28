/* shisan_shisan_background.hpp: the background of the assets book's asset list. */
#ifndef IOH_SHISAN_SHISAN_BACKGROUND_HPP
#define IOH_SHISAN_SHISAN_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanShisan;

/* The asset list's background: the picture, the word "Ranch" and the page title, and the ranch
 * name. Created by the page constructor (ShisanShisan::background) and drawn by the page's draw. */
struct ShisanShisanBackground {
    ShisanShisanBackground(ShisanShisan *page);
    virtual ~ShisanShisanBackground();
    void draw();
    void build_name();   /* the ranch name from the game state */
    void build_sprite(); /* the background */
    void build_labels(); /* the word "Ranch" and the page title */

    ShisanShisan *page;      /* the asset list */
    CellSprite *background;  /* the picture */
    u8 unk_0C[0x2F4 - 0x0C]; /* never read or written */
};
IOH_CHECK_OFFSET(ShisanShisanBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanShisanBackground, background, 0x08);
IOH_CHECK_SIZE(ShisanShisanBackground, 0x2F4);

#endif
