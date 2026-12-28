/* ShisanMenuIcon.hpp: a page icon along the top of the assets book. */
#ifndef IOH_SHISANMENUICON_HPP
#define IOH_SHISANMENUICON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct CellSprite;
struct ShisanMenu;

/* The icons' x (ShisanMenuIcon::icon_x): the first page's, and the step to the next. */
#define SHISAN_MENU_ICON_FIRST_X 9
#define SHISAN_MENU_ICON_SPACING 24

/* A page icon: a touch widget (MenuWidget, ui/menu_widget.hpp). The menu keeps nine in an array
 * (ShisanMenuIcon::array_create), one per page. An icon shows a sprite while its page is
 * selected, or, grayed, while its page has no content yet. */
struct ShisanMenuIcon : MenuWidget {
    ShisanMenuIcon(); /* the array's new[] */
    virtual ~ShisanMenuIcon();
    virtual void render();
    virtual void press(); /* request this icon's page */

    void init(ShisanMenu *menu, int page);
    void selected_set(int selected);
    void sprite_release();

    static u8 icon_x(u8 page);

    /* The menu's nine icons (called by the menu's constructor). */
    static ShisanMenuIcon *array_create(ShisanMenu *menu);

    u8 selected;           /* selected_set */
    bool page_has_content; /* the page has content; without it the icon is grayed */
    u8 page;               /* 0..8 */
    ShisanMenu *menu;
    CellSprite *sprite; /* the selected or the grayed icon */
    u8 *sprite_data[2]; /* its tiles and palette, copied */
};

IOH_CHECK_OFFSET(ShisanMenuIcon, selected, 0x0E);
IOH_CHECK_OFFSET(ShisanMenuIcon, page_has_content, 0x0F);
IOH_CHECK_OFFSET(ShisanMenuIcon, page, 0x10);
IOH_CHECK_OFFSET(ShisanMenuIcon, menu, 0x14);
IOH_CHECK_OFFSET(ShisanMenuIcon, sprite, 0x18);
IOH_CHECK_OFFSET(ShisanMenuIcon, sprite_data, 0x1C);
IOH_CHECK_SIZE(ShisanMenuIcon, 0x24);

#endif
