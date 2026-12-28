/* shisan_mineral_background.cpp: ShisanMineralBackground, the minerals page's background: the page
 * background and the title picture.
 *
 * The class is in ui/assets_book/shisan_mineral_background.hpp.
 */
#include "ui/assets_book/shisan_mineral_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanMineral.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The background (z 0) and the title picture (z 3). */
ShisanMineralBackground::ShisanMineralBackground(ShisanMineral *page)
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;

    this->page = page;
    gfx_table = page->gfx_table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("mineral_00.NCBR"));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("mineral_00.NCLR"));
    background = sprite_create_screen_named_sized(tiles, palette, 128, 108, 256, 168,
                                                  "mineral_00.NCBR", "mineral_00.NCLR", 0, 0);
    background->set_depth(0);
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("mineral_title.NCBR"));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("mineral_00.NCLR"));
    title = sprite_create_screen_named(tiles, palette, 128, 40, "mineral_title.NCBR",
                                       "mineral_00.NCLR", 0, 0);
    title->set_depth(3);
}

ShisanMineralBackground::~ShisanMineralBackground()
{
    CellSprite::destroy(background);
    CellSprite::destroy(title);
}

/* Queue the two sprites for drawing. */
void ShisanMineralBackground::draw()
{
    BillboardDrawList::instance()->submit(background);
    BillboardDrawList::instance()->submit(title);
}
