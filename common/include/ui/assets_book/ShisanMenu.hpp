/* ShisanMenu.hpp: the assets book's page menu. Its page icons are ShisanMenuIcon
 * (ui/assets_book/ShisanMenuIcon.hpp).
 *
 * ShisanMain (ShisanMain.cpp) creates the menu in SHISAN_MODE_BOOK: nine ShisanMenuIcon touch
 * widgets along the top of the screen, one per page, over the frame sprite of
 * rom/console/ShisanMenu.bin.
 */
#ifndef IOH_SHISANMENU_HPP
#define IOH_SHISANMENU_HPP

#include "common/types.h"

#include "system/filesystem/xbb_table.hpp"
#include "system/sprite/sprite_types.hpp"

struct ShisanMain;
struct ShisanMenuIcon; /* ui/assets_book/ShisanMenuIcon.hpp */

/* ShisanMenu: the assets book's page menu, the row of page icons. */
struct ShisanMenu {
    ShisanMenu(ShisanMain *screen);
    virtual ~ShisanMenu();

    bool update(); /* the icons, while active and no fade runs */
    void render(); /* the frame and the icons */
    void bar_build();
    void page_select(int page);  /* ShisanMain */
    bool request_page(int page); /* request page `page` from the assets book */
    bool page_has_content(u8 page);
    void active_set(bool active); /* ShisanMain */
    XbbTable *gfx_table_get();

    u8 active;             /* icons take touches */
    s32 selected_page;     /* the page whose icon is selected, -1 none */
    ShisanMain *screen;    /* the assets book */
    ShisanMenuIcon *icons; /* SHISAN_PAGE_COUNT of them */
    CellSprite *bar;       /* the menu frame sprite */
    XbbTable *gfx_table;   /* the pictures in gfx, by name */
    u8 *gfx;               /* rom/console/ShisanMenu.bin */
};

IOH_CHECK_OFFSET(ShisanMenu, active, 0x04);
IOH_CHECK_OFFSET(ShisanMenu, selected_page, 0x08);
IOH_CHECK_OFFSET(ShisanMenu, screen, 0x0C);
IOH_CHECK_OFFSET(ShisanMenu, icons, 0x10);
IOH_CHECK_OFFSET(ShisanMenu, bar, 0x14);
IOH_CHECK_OFFSET(ShisanMenu, gfx_table, 0x18);
IOH_CHECK_OFFSET(ShisanMenu, gfx, 0x1C);
IOH_CHECK_SIZE(ShisanMenu, 0x20);

#endif
