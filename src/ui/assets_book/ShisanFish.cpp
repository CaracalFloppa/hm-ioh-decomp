/* ShisanFish.cpp: the fish page of the assets book: the item pictures, its background, the fish
 * list and the fishing panel.
 *
 * The class is in ui/assets_book/ShisanFish.hpp.
 */
#include "ui/assets_book/ShisanFish.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/XbbArcManager.hpp"

#include "ui/assets_book/shisan_fish_background.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanFishList.hpp"
#include "ui/assets_book/SubFishing.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanFish_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanFish_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanFish_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanFish_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanFish_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The item pictures, the background, the fishing panel, the list and the return button. */
ShisanFish::ShisanFish(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    item_bank = new ("ShisanFish.cpp(45)") XbbArcManager("rom/pics/item/item.bin");
    background = new ("ShisanFish.cpp(48)") ShisanFishBackground(this);
    panel = new (g_object_manager.pool[POOL_SUB_FISHING]) SubFishing;
    list = new ("ShisanFish.cpp(54)") ShisanFishList(this);
    return_button_create(7);
}

ShisanFish::~ShisanFish()
{
    delete panel;
    delete background;
    delete list;
    delete item_bank;
}

/* Drop the unused pictures, the touch rows and the return button, the list. */
bool ShisanFish::update()
{
    item_bank->remove_inactive();
    ShisanBasePart::update();
    list->update();
    return true;
}

/* The list's rows and the background. */
void ShisanFish::draw()
{
    list->draw();
    background->draw();
}

/* The item pictures (the list's rows take their icons from it). */
XbbArcManager *ShisanFish::item_bank_get()
{
    return item_bank;
}

SubFishing *ShisanFish::panel_get()
{
    return panel;
}
