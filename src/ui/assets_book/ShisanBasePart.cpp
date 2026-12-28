/* ShisanBasePart.cpp: the base part of the shisan (assets book) pages.
 *
 * The class is in ui/assets_book/ShisanBasePart.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"

#include "common/heap.h"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"

#include "ui/assets_book/shisan_return_button.hpp"
#include "ui/assets_book/ShisanMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Load the page's .bin whole and open a gfx table over it, and make the touch
 * rows. */
ShisanBasePart::ShisanBasePart(ShisanMain *screen, s32 page_arg, const char *path)
{
    this->screen = screen;
    this->page_arg = page_arg;
    return_button = 0;

    {
        File file;
        file.open(path);
        gfx = new ("ShisanBasePart.cpp(33)") char[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("ShisanBasePart.cpp(35)") XbbTable(gfx);
    }

    touch = new ("ShisanBasePart.cpp(39)") TouchManager;
}

ShisanBasePart::~ShisanBasePart()
{
    delete touch;
    delete gfx_table;
    delete[] gfx;
    delete return_button;
}

/* Update the touch rows and the return button. */
bool ShisanBasePart::update()
{
    touch->update_gated();
    return_button->update();
    return true;
}

/* Back to the assets book's first page. */
void ShisanBasePart::back()
{
    screen->request_page(SHISAN_PAGE_SHISAN, 0);
}

s32 ShisanBasePart::page_arg_get()
{
    return page_arg;
}

ShisanMain *ShisanBasePart::screen_get()
{
    return screen;
}

XbbTable *ShisanBasePart::gfx_table_get()
{
    return gfx_table;
}

TouchManager *ShisanBasePart::touch_get()
{
    return touch;
}

FontManager *ShisanBasePart::fonts_get()
{
    return screen->fonts_get();
}

/* Give the page its return button. */
void ShisanBasePart::return_button_create(int z)
{
    return_button = new ("ShisanBasePart.cpp(129)") ShisanReturnButton(this, z);
}
