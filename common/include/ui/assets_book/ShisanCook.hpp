/* ShisanCook.hpp: the cooking page of the assets book. */
#ifndef IOH_SHISAN_COOK_HPP
#define IOH_SHISAN_COOK_HPP

#include "common/types.h"

#include "game/cooking/SubRecipe.hpp"

#include "ui/assets_book/ShisanBasePart.hpp"

struct ShisanCookBackground;
struct ShisanCookMenu;
struct SubRecipe;
struct XbbArcManager;

/* ShisanCook: the cooking page, a ShisanBasePart: SHISAN_PAGE_COOK of the assets book. It shows
 * the recipes of one course in its menu; in the assets book it owns the SubRecipe panel the list
 * drives, otherwise the screen lends it one (panel_set). */
struct ShisanCook : ShisanBasePart {
    ShisanCook(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanCook();
    virtual bool update();
    virtual void draw();
    virtual void back();
    void recipe_choose(int recipe); /* the list's known recipe, pressed twice */

    void release_selection();
    int page_arg_make();
    u8 screen_mode_get();
    SubRecipe *panel_get();
    void panel_set(SubRecipe *lent_panel);

    u8 screen_mode; /* a ShisanMode */
    ShisanCookBackground *background;
    ShisanCookMenu *menu;
    SubRecipe *panel;         /* its own in SHISAN_MODE_BOOK, else lent by panel_set */
    XbbArcManager *item_bank; /* opened and never read: the menu opens its own */
};

IOH_CHECK_OFFSET(ShisanCook, screen_mode, 0x1C);
IOH_CHECK_OFFSET(ShisanCook, background, 0x20);
IOH_CHECK_OFFSET(ShisanCook, menu, 0x24);
IOH_CHECK_OFFSET(ShisanCook, panel, 0x28);
IOH_CHECK_OFFSET(ShisanCook, item_bank, 0x2C);
IOH_CHECK_SIZE(ShisanCook, 0x30);

#endif
