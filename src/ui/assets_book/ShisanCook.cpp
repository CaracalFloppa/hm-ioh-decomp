/* ShisanCook.cpp: the cooking page of the assets book: the course menu with its recipe list, the
 * page background, the recipe panel and the item pictures.
 *
 * The class is in ui/assets_book/ShisanCook.hpp.
 */
#include "ui/assets_book/ShisanCook.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"

#include "game/cooking/SubRecipe.hpp"

#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_cook_background.hpp"
#include "ui/assets_book/ShisanCookMenu.hpp"
#include "ui/assets_book/ShisanMain.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanCook_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanCook_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanCook_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanCook_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanCook_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: the item pictures, the background, the recipe panel
 * (SHISAN_MODE_BOOK only), the menu and the return button. */
ShisanCook::ShisanCook(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    screen_mode = screen->mode_get();
    item_bank = new ("ShisanCook.cpp(46)") XbbArcManager("rom/pics/item/item.bin");
    background = new ("ShisanCook.cpp(49)") ShisanCookBackground(this);
    if (screen_mode == SHISAN_MODE_BOOK) {
        panel = new (g_object_manager.pool[POOL_SUB_RECIPE]) SubRecipe;
    } else {
        panel = 0;
    }
    /* In the cooking mode panel is 0 until Cook lends its panel (ShisanMain::panel_set, right
     * after the screen is built): nothing built here may show a recipe. */
    menu = new ("ShisanCook.cpp(60)") ShisanCookMenu(this);
    return_button_create(8);
}

/* Destructor; the recipe panel is deleted only when the page built it
 * (SHISAN_MODE_BOOK). */
ShisanCook::~ShisanCook()
{
    delete menu;
    delete background;
    delete item_bank;
    if (screen_mode == SHISAN_MODE_BOOK) {
        delete panel;
    } else {
        panel = 0;
    }
}

/* The touch rows and the return button, then the menu. */
bool ShisanCook::update()
{
    ShisanBasePart::update();
    menu->update();
    return true;
}

/* The background and the menu. */
void ShisanCook::draw()
{
    background->draw();
    menu->draw();
}

/* A known recipe was chosen: the touch rows off, and `recipe` handed to the cooking screen
 * (Cook reads ShisanMain::row_value_get). */
void ShisanCook::recipe_choose(int recipe)
{
    touch_get()->enabled_set(0);
    screen_get()->row_value_set(recipe);
}

/* Back. In SHISAN_MODE_BOOK the assets book goes to its first page; otherwise the touch rows
 * go off and the screen leaves (SHISAN_REQUEST_CLOSE). */
void ShisanCook::back()
{
    if (screen_mode == SHISAN_MODE_BOOK) {
        ShisanBasePart::back();
        return;
    }
    touch_get()->enabled_set(0);
    screen_get()->request_set(SHISAN_REQUEST_CLOSE);
}

/* The touch rows back on, and the cursor off its row. */
void ShisanCook::release_selection()
{
    touch_get()->enabled_set(1);
    menu->cursor_clear();
}

int ShisanCook::page_arg_make()
{
    return menu->page_arg_make();
}

u8 ShisanCook::screen_mode_get()
{
    return screen_mode;
}

SubRecipe *ShisanCook::panel_get()
{
    return panel;
}

void ShisanCook::panel_set(SubRecipe *lent_panel)
{
    panel = lent_panel;
}
