/* shisan_syukka_background.cpp: ShisanSyukkaBackground, the shipping page's background: the console
 * background and the page background.
 */
#include "ui/assets_book/shisan_syukka_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanSyukka.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanSyukkaBackground::ShisanSyukkaBackground(ShisanSyukka *page)
{
    this->page = page;
    init();
}

ShisanSyukkaBackground::~ShisanSyukkaBackground()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        CellSprite::destroy(sprites[i]);
}

/* Queue the console background and the page's for drawing. */
void ShisanSyukkaBackground::draw()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        BillboardDrawList::instance()->submit(sprites[i]);
}

/* The console background and the background (z 1). */
void ShisanSyukkaBackground::init()
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;

    sprites[0] = console_bg_sprite_create(0, 128, 108, 256, 168);
    gfx_table = page->gfx_table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("syukka_00.NCBR"));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("syukka_00.NCLR"));
    sprites[1] = sprite_create_screen_named_sized(tiles, palette, 128, 108, 256, 168,
                                                  "syukka_00.NCBR", "syukka_00.NCLR", 0, 0);
    sprites[1]->set_depth(1);
}
