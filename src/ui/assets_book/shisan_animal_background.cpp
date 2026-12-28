/* shisan_animal_background.cpp: ShisanAnimalBackground, the animals page's background: the console
 * background, the page background and the bottom picture.
 *
 * The class is in ui/assets_book/shisan_animal_background.hpp.
 */
#include "ui/assets_book/shisan_animal_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/rucksack/console_sprites.hpp"

// --------------------
// DATA
// --------------------

/* The background's files, then the bottom picture's tiles (drawn with the background's palette). */
static struct {
    TileFiles background;
    const char *bottom_tiles;
} s_names = {{"animal_00.NCBR", "animal_00.NCLR"}, "animal_03.NCBR"};

// --------------------
// FUNCTIONS
// --------------------

/* The console background, the page's (z 1) and the bottom picture (z 2). */
ShisanAnimalBackground::ShisanAnimalBackground(ShisanAnimal *page)
{
    XbbTable *gfx_table;

    this->page = page;
    console_background = console_bg_sprite_create(0, 128, 108, 256, 168);
    gfx_table = this->page->gfx_table_get();
    {
        const char *palette = s_names.background.palette;
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(s_names.background.tiles));
        sprites[0] =
            sprite_create_screen_named_sized(tiles, gfx_table->data_by_name(palette), 128, 108, 256,
                                             168, s_names.background.tiles, palette, 0, 0);
        sprites[0]->set_depth(1);
    }
    {
        const char *palette = s_names.background.palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_names.bottom_tiles));
        sprites[1] = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 128, 160,
                                                s_names.bottom_tiles, palette, 0, 0);
        sprites[1]->set_depth(2);
    }
}

ShisanAnimalBackground::~ShisanAnimalBackground()
{
    int i;
    CellSprite::destroy(console_background);
    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        CellSprite::destroy(sprites[i]);
}

/* Queue the console background and the two sprites for drawing. */
void ShisanAnimalBackground::draw()
{
    BillboardDrawList &draw_list = *BillboardDrawList::instance();
    int i;
    draw_list.submit(console_background);
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        draw_list.submit(sprites[i]);
    }
}
