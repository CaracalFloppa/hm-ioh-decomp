/* shisan_cook_background.cpp: ShisanCookBackground, the cooking page's background: the console
 * background and the page background.
 *
 * The class is in ui/assets_book/shisan_cook_background.hpp.
 */
#include "ui/assets_book/shisan_cook_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanCook.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The console background and the background (z 1). */
ShisanCookBackground::ShisanCookBackground(ShisanCook *page)
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;

    this->page = page;
    console_background = console_bg_sprite_create(0, 128, 108, 256, 168);
    gfx_table = this->page->gfx_table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cooking_00.NCBR"));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("cooking_00.NCLR"));
    background = sprite_create_screen_named_sized(tiles, palette, 128, 108, 256, 168,
                                                  "cooking_00.NCBR", "cooking_00.NCLR", 0, 0);
    background->set_depth(1);
}

ShisanCookBackground::~ShisanCookBackground()
{
    CellSprite::destroy(console_background);
    CellSprite::destroy(background);
}

/* Queue the console background and the page's for drawing. */
void ShisanCookBackground::draw()
{
    BillboardDrawList::instance()->submit(console_background);
    BillboardDrawList::instance()->submit(background);
}
