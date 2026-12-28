/* ShisanSyukka.cpp: the shipping page of the assets book: its background and its category menu.
 *
 * The class is in ui/assets_book/ShisanSyukka.hpp.
 */
#include "ui/assets_book/ShisanSyukka.hpp"

#include "common/heap.h"
#include "common/language.hpp"

#include "ui/assets_book/shisan_syukka_background.hpp"
#include "ui/assets_book/ShisanSyukkaLabel.hpp"
#include "ui/assets_book/ShisanSyukkaMenu.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanSyukka_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanSyukka_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanSyukka_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanSyukka_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanSyukka_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The background, the category menu and the return button. */
ShisanSyukka::ShisanSyukka(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    background = new ("ShisanSyukka.cpp(39)") ShisanSyukkaBackground(this);
    menu = new ("ShisanSyukka.cpp(42)") ShisanSyukkaMenu(this);
    return_button_create(8);
}

ShisanSyukka::~ShisanSyukka()
{
    delete menu;
    delete background;
}

/* The touch rows and the return button, then the menu. */
bool ShisanSyukka::update()
{
    ShisanBasePart::update();
    menu->update();
    return true;
}

/* The menu (its tabs and the list's rows) and the background. */
void ShisanSyukka::draw()
{
    menu->draw();
    background->draw();
}
