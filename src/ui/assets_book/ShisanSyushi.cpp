/* ShisanSyushi.cpp: the balance sheet (syushi) page of the assets book: its background, the day
 * list and the balance panel.
 *
 * The class is in ui/assets_book/ShisanSyushi.hpp, its background in
 * ui/assets_book/shisan_syushi_background.hpp.
 */
#include "ui/assets_book/ShisanSyushi.hpp"

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "ui/assets_book/shisan_syushi_background.hpp"
#include "ui/assets_book/shisan_syushi_list.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/SubBalance.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanSyushi_US.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanSyushi_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanSyushi_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanSyushi_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanSyushi_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The background, the day list, the return button and the balance panel. */
ShisanSyushi::ShisanSyushi(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    background = new ("ShisanSyushi.cpp(51)") ShisanSyushiBackground(gfx_table_get());
    list = new ("ShisanSyushi.cpp(54)") ShisanSyushiList(this);
    return_button_create(9);
    panel = new (g_object_manager.pool[POOL_SUB_BALANCE]) SubBalance;
}

ShisanSyushi::~ShisanSyushi()
{
    delete background;
    delete list;
    delete panel;
}

/* The touch rows and the return button, the list, the season picture. */
bool ShisanSyushi::update()
{
    ShisanBasePart::update();
    list->update();
    background->update();
    return true;
}

/* The list's rows and the background. */
void ShisanSyushi::draw()
{
    list->draw();
    background->draw();
}
