/* shisan_build_background.hpp: the building page's background. */
#ifndef IOH_SHISAN_BUILD_BACKGROUND_HPP
#define IOH_SHISAN_BUILD_BACKGROUND_HPP

#include "common/types.h"

struct CellSprite;
struct ShisanBuild;

/* The building page's background: the title picture and the two backgrounds. Created by the page
 * constructor (stored at ShisanBuild::background) and drawn by the page's draw. */
struct ShisanBuildBackground {
    ShisanBuildBackground(ShisanBuild *page);
    virtual ~ShisanBuildBackground();
    void draw();

    ShisanBuild *page;
    CellSprite *title; /* zouchiku_title */
    CellSprite *backgrounds
        [2]; /* the page (zouchiku_00) and the picture at its lower right (zouchiku_01) */
};

IOH_CHECK_OFFSET(ShisanBuildBackground, page, 0x04);
IOH_CHECK_OFFSET(ShisanBuildBackground, title, 0x08);
IOH_CHECK_OFFSET(ShisanBuildBackground, backgrounds, 0x0C);
IOH_CHECK_SIZE(ShisanBuildBackground, 0x14);

#endif
