/* shisan_fish_background.cpp: ShisanFishBackground, the fish page's background: the page
 * background, the fish drawing and the title picture.
 *
 * The class is in ui/assets_book/shisan_fish_background.hpp.
 */
#include "ui/assets_book/shisan_fish_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanFish.hpp"

// --------------------
// DATA
// --------------------

/* The page's palette and the background's, the fish drawing's and the title's tiles. */
static const char *s_palette = "fishing_00.NCLR";
static const char *s_background = "fishing_00.NCBR";
static TileFiles s_fish_drawing = {"fishing_01.NCBR", "fishing_01.NCLR"};
static const char *s_title = "fishing_title.NCBR";

// --------------------
// FUNCTIONS
// --------------------

/* The background (z 0), the fish drawing (z 1) and the title (z 5). */
ShisanFishBackground::ShisanFishBackground(ShisanFish *page)
{
    XbbTable *gfx_table;

    this->page = page;
    gfx_table = page->gfx_table_get();
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_background));
        sprites[0] = sprite_create_screen_named_sized(tiles, gfx_table->data_by_name(palette), 128,
                                                      108, 256, 168, s_background, palette, 0, 0);
        sprites[0]->set_depth(0);
    }
    {
        const char *palette = s_fish_drawing.palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_fish_drawing.tiles));
        sprites[1] = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 128, 128,
                                                s_fish_drawing.tiles, palette, 0, 0);
        sprites[1]->set_depth(1);
    }
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_title));
        title = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 128, 40,
                                           s_title, palette, 0, 0);
        title->set_depth(5);
    }
}

ShisanFishBackground::~ShisanFishBackground()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        CellSprite::destroy(sprites[i]);
    CellSprite::destroy(title);
}

/* Queue the background, the fish drawing and the title for drawing. */
void ShisanFishBackground::draw()
{
    BillboardDrawList &draw_list = *BillboardDrawList::instance();
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        draw_list.submit(sprites[i]);
    }
    draw_list.submit(title);
}
