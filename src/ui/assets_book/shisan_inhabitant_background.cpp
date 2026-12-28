/* shisan_inhabitant_background.cpp: ShisanInhabitantBackground, the inhabitant page's background:
 * the page background, the title picture and the list's background.
 *
 * The class is in ui/assets_book/shisan_inhabitant_background.hpp.
 */
#include "ui/assets_book/shisan_inhabitant_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanInhabitant.hpp"

// --------------------
// DATA
// --------------------

/* The page's palette, the background's and the title's tiles, the list background's tiles and
 * palette. */
static const char *s_palette = "inhabitant_00.NCLR";
static const char *s_background = "inhabitant_00.NCBR";
static const char *s_title = "inhabitant_title.NCBR";
static TileFiles s_list_background = {"inhabitant_bg.NCBR", "inhabitant_bg.NCLR"};

// --------------------
// FUNCTIONS
// --------------------

/* The background (z 0), the title (z 7) and the list's background (z 1). */
ShisanInhabitantBackground::ShisanInhabitantBackground(ShisanInhabitant *page)
{
    XbbTable *gfx_table;

    this->page = page;
    gfx_table = page->gfx_table_get();
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_background));
        sprites[INHABITANT_BACKGROUND_PAGE] =
            sprite_create_screen_named_sized(tiles, gfx_table->data_by_name(palette), 128, 108, 256,
                                             168, s_background, palette, 0, 0);
        sprites[INHABITANT_BACKGROUND_PAGE]->set_depth(0);
    }
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_title));
        sprites[INHABITANT_BACKGROUND_TITLE] = sprite_create_screen_named(
            tiles, gfx_table->data_by_name(palette), 128, 40, s_title, palette, 0, 0);
        sprites[INHABITANT_BACKGROUND_TITLE]->set_depth(7);
    }
    {
        const char *palette = s_list_background.palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_list_background.tiles));
        sprites[INHABITANT_BACKGROUND_LIST] =
            sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 176, 160,
                                       s_list_background.tiles, palette, 0, 0);
        sprites[INHABITANT_BACKGROUND_LIST]->set_depth(1);
    }
}

ShisanInhabitantBackground::~ShisanInhabitantBackground()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        CellSprite::destroy(sprites[i]);
    }
}

/* Queue the three sprites for drawing. */
void ShisanInhabitantBackground::draw()
{
    BillboardDrawList &draw_list = *BillboardDrawList::instance();
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        draw_list.submit(sprites[i]);
    }
}
