/* ShisanAnimalMenu.hpp: the animals page's tab menu. The tabs are in
 * ui/assets_book/ShisanAnimalMenuTab.hpp, the list in ui/assets_book/ShisanAnimalList.hpp. */
#ifndef IOH_SHISANANIMALMENU_HPP
#define IOH_SHISANANIMALMENU_HPP

#include "common/types.h"

struct ShisanAnimal;
struct ShisanAnimalList;
struct ShisanAnimalMenuTab;
struct SubAnimal;
struct TouchManager;

/* The animals page's tab menu: the four category tabs and the list of the selected one. */
struct ShisanAnimalMenu {
    ShisanAnimalMenu(ShisanAnimal *page);
    virtual ~ShisanAnimalMenu();
    bool update();              /* the list */
    void draw();                /* the tabs, then the list */
    void select_tab(int index); /* a tab was pressed */
    SubAnimal *panel_get();     /* the page's animal panel */
    ShisanAnimal *page_get();
    ShisanAnimalList *list_get();
    TouchManager *touch_get(); /* the page's touch rows */

    u8 tab; /* the selected tab, a ShisanAnimalTab */
    ShisanAnimal *page;
    ShisanAnimalMenuTab *tabs; /* the four tabs (new[]) */
    ShisanAnimalList *list;
};

IOH_CHECK_OFFSET(ShisanAnimalMenu, tab, 0x04);
IOH_CHECK_OFFSET(ShisanAnimalMenu, page, 0x08);
IOH_CHECK_OFFSET(ShisanAnimalMenu, tabs, 0x0C);
IOH_CHECK_OFFSET(ShisanAnimalMenu, list, 0x10);
IOH_CHECK_SIZE(ShisanAnimalMenu, 0x14);

#endif
