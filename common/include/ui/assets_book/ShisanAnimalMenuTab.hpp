/* ShisanAnimalMenuTab.hpp: the animals page's category tab. */
#ifndef IOH_SHISANANIMALMENUTAB_HPP
#define IOH_SHISANANIMALMENUTAB_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/menu_widget.hpp"

/* A tab's body tiles (init's s_body_files): selected, not selected, and the empty tab's; and its
 * palettes: while the category has animals, and empty. */
enum ShisanAnimalTabBody {
    SHISAN_ANIMAL_BODY_SELECTED,
    SHISAN_ANIMAL_BODY_UNSELECTED,
    SHISAN_ANIMAL_BODY_EMPTY,
    SHISAN_ANIMAL_BODY_FILES,
};
enum ShisanAnimalTabPalette {
    SHISAN_ANIMAL_PALETTE_FILLED,
    SHISAN_ANIMAL_PALETTE_EMPTY,
    SHISAN_ANIMAL_PALETTES,
};

struct ShisanAnimalMenu;

/* The tabs' y (ShisanAnimalMenuTab::tab_y): the first tab's, and the step to the next. */
#define ANIMAL_MENU_TAB_FIRST_Y 32
#define ANIMAL_MENU_TAB_SPACING 24

/* Category tab: a touch widget (MenuWidget, ui/menu_widget.hpp). A menu has four: hen, cow, sheep,
 * pet. */
struct ShisanAnimalMenuTab : MenuWidget {
    ShisanAnimalMenuTab(); /* the tab array's new[] */
    virtual ~ShisanAnimalMenuTab();
    virtual void render();
    virtual void press();

    static u8 tab_y(int index); /* the tab's y */
    void init(ShisanAnimalMenu *menu, int index);
    bool category_has_animals();
    bool has_content_get();
    void selected_set(int selected);

    static ShisanAnimalMenuTab *array_create(ShisanAnimalMenu *menu);

    u8 selected;      /* the active tab */
    bool has_content; /* the category has animals */
    u8 index;         /* a ShisanAnimalTab */
    ShisanAnimalMenu *menu;
    CellSprite *body[2]; /* the tab body sprite, [0] selected, [1] not */
    CellSprite *title;   /* animal_title_* title sprite, drawn when selected */
};

IOH_CHECK_OFFSET(ShisanAnimalMenuTab, selected, 0x0E);
IOH_CHECK_OFFSET(ShisanAnimalMenuTab, has_content, 0x0F);
IOH_CHECK_OFFSET(ShisanAnimalMenuTab, index, 0x10);
IOH_CHECK_OFFSET(ShisanAnimalMenuTab, menu, 0x14);
IOH_CHECK_OFFSET(ShisanAnimalMenuTab, body, 0x18);
IOH_CHECK_OFFSET(ShisanAnimalMenuTab, title, 0x20);
IOH_CHECK_SIZE(ShisanAnimalMenuTab, 0x24);

#endif
