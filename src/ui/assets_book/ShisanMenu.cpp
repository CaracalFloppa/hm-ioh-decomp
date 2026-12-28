/* ShisanMenu.cpp: the assets book's page menu: the frame and the nine page icons along the top of
 * the screen, with the pictures of rom/console/ShisanMenu.bin.
 *
 * The class is in ui/assets_book/ShisanMenu.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/ShisanMenu.hpp"

#include "common/heap.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/ShisanMenuIcon.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The menu's gfx table from rom/console/ShisanMenu.bin, the frame and the nine icons;
 * active, nothing selected. */
ShisanMenu::ShisanMenu(ShisanMain *screen)
{
    this->screen = screen;
    selected_page = -1;
    active = 1;
    {
        const char *path = "rom/console/ShisanMenu.bin";
        File file;
        file.open(path);
        gfx = new ("ShisanMenu.cpp(29)") u8[file.length()];
        file.read(file.length(), gfx);
        gfx_table = new ("ShisanMenu.cpp(31)") XbbTable(gfx);
    }
    bar_build();
    icons = ShisanMenuIcon::array_create(this);
}

ShisanMenu::~ShisanMenu()
{
    delete[] icons;
    CellSprite::destroy(bar);
    delete gfx_table;
    delete[] gfx;
}

/* Update the nine icons while the menu is active and no fade runs. */
bool ShisanMenu::update()
{
    int i;
    if (active != 0) {
        if (!brightness_fade_active(1) && !brightness_fade_active(0)) {
            for (i = 0; i < SHISAN_PAGE_COUNT; i++) {
                icons[i].update();
            }
        }
    }
    return true;
}

/* Render the frame and the nine icons. */
void ShisanMenu::render()
{
    int i;
    BillboardDrawList::instance()->submit(bar);
    for (i = 0; i < SHISAN_PAGE_COUNT; i++) {
        icons[i].render();
    }
}

/* The frame's tiles and palette. */
static TileFiles s_bar_files = {"menu_i_bar.NCBR", "menu_i_bar.NCLR"};

/* Build the frame sprite from the menu's gfx table. */
void ShisanMenu::bar_build()
{
    const char *palette = s_bar_files.palette;
    bar = sprite_create_screen_named_sized(gfx_table->data_by_name(s_bar_files.tiles),
                                           gfx_table->data_by_name(palette), 128, 12, 256, 24,
                                           s_bar_files.tiles, palette, 0, 0);
    bar->set_depth(32);
}

/* Select page icon `page`. */
void ShisanMenu::page_select(int page)
{
    if (selected_page != -1) {
        icons[selected_page].selected_set(0);
    }
    selected_page = page;
    icons[page].selected_set(1);
}

/* Request page `page` from the assets book. */
bool ShisanMenu::request_page(int page)
{
    screen->request_page(page, 0);
    return true;
}

/* Whether page `page` has content. */
bool ShisanMenu::page_has_content(u8 page)
{
    return screen->has_content(page);
}

/* Let the icons take touches or not. */
void ShisanMenu::active_set(bool active)
{
    this->active = active;
}

XbbTable *ShisanMenu::gfx_table_get()
{
    return gfx_table;
}
