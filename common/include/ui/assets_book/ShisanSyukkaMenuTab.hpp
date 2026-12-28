/* ShisanSyukkaMenuTab.hpp: a category tab of the assets book's shipping page. */
#ifndef IOH_SHISANSYUKKAMENUTAB_HPP
#define IOH_SHISANSYUKKAMENUTAB_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanSyukkaLabel.hpp"

struct ShisanSyukkaMenu;

/* A tab's body sprites (body). */
enum ShisanSyukkaTabBody {
    SYUKKA_BODY_UNSELECTED,
    SYUKKA_BODY_SELECTED,
    SYUKKA_BODIES,
};

/* The step between the category tabs (ShisanSyukkaMenuTab::tab_y): the first one is a step down. */
#define SYUKKA_MENU_TAB_SPACING 24

/* A category tab: a touch widget (MenuWidget, ui/menu_widget.hpp). The menu keeps six in an array.
 */
struct ShisanSyukkaMenuTab : MenuWidget {
    ShisanSyukkaMenuTab(); /* the array's new[] */
    virtual ~ShisanSyukkaMenuTab();
    virtual void render();
    virtual void press(); /* select this category */

    void init(ShisanSyukkaMenu *menu, int category);
    void selected_set(int selected);
    void title_release();

    static unsigned char tab_y(int category);

    /* The menu's six tabs (called by the menu's constructor). */
    static ShisanSyukkaMenuTab *array_create(ShisanSyukkaMenu *menu);

    u8 selected; /* selected_set */
    u8 category; /* a ShisanSyukkaCategory */
    ShisanSyukkaMenu *menu;
    CellSprite *body[SYUKKA_BODIES];
    CellSprite *title; /* the selected tab's title */
    u8 *title_tiles;   /* its tiles, copied */
};

IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, selected, 0x0E);
IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, category, 0x0F);
IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, menu, 0x10);
IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, body, 0x14);
IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, title, 0x1C);
IOH_CHECK_OFFSET(ShisanSyukkaMenuTab, title_tiles, 0x20);
IOH_CHECK_SIZE(ShisanSyukkaMenuTab, 0x24);

#endif
