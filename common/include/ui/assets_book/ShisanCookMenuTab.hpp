/* ShisanCookMenuTab.hpp: the cooking page's course tab. */
#ifndef IOH_SHISANCOOKMENUTAB_HPP
#define IOH_SHISANCOOKMENUTAB_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/menu_widget.hpp"

/* A tab's body tiles (init's s_body_files): selected, not selected, and the empty tab's; and its
 * palettes: while the player knows a recipe of the course, and empty. */
enum ShisanCookTabBody {
    SHISAN_COOK_BODY_SELECTED,
    SHISAN_COOK_BODY_UNSELECTED,
    SHISAN_COOK_BODY_EMPTY,
    SHISAN_COOK_BODY_FILES,
};
enum ShisanCookTabPalette {
    SHISAN_COOK_PALETTE_FILLED,
    SHISAN_COOK_PALETTE_EMPTY,
    SHISAN_COOK_PALETTES,
};

struct ShisanCookMenu;

/* The tabs' y step (tab_y): tab `index` at (index + 1) steps. */
#define COOK_MENU_TAB_SPACING 24

/* Course tab: a touch widget (MenuWidget, ui/menu_widget.hpp) shaped like ShisanAnimalMenuTab. A
 * menu has six. */
struct ShisanCookMenuTab : MenuWidget {
    ShisanCookMenuTab();
    virtual ~ShisanCookMenuTab();
    virtual void render();
    virtual void press();

    static u8 tab_y(int index); /* the tab's y, COOK_MENU_TAB_SPACING apart */
    void init(ShisanCookMenu *menu, int index);
    bool has_content_get();
    void selected_set(int selected);

    static ShisanCookMenuTab *array_create(ShisanCookMenu *menu);

    u8 selected;      /* 1 = the shown course */
    bool has_content; /* 1 = the course can be selected */
    u8 index;         /* 0..5 */
    ShisanCookMenu *menu;
    CellSprite *body[2]; /* the tab body sprite, [0] selected, [1] not */
    CellSprite *title;   /* the course title sprite, drawn when selected */
};

IOH_CHECK_OFFSET(ShisanCookMenuTab, selected, 0x0E);
IOH_CHECK_OFFSET(ShisanCookMenuTab, has_content, 0x0F);
IOH_CHECK_OFFSET(ShisanCookMenuTab, index, 0x10);
IOH_CHECK_OFFSET(ShisanCookMenuTab, menu, 0x14);
IOH_CHECK_OFFSET(ShisanCookMenuTab, body, 0x18);
IOH_CHECK_OFFSET(ShisanCookMenuTab, title, 0x20);
IOH_CHECK_SIZE(ShisanCookMenuTab, 0x24);

#endif
