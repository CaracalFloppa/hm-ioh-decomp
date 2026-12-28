/* shisan_build_background.cpp: ShisanBuildBackground, the building page's background: the title
 * picture and the two backgrounds.
 *
 * The class is in ui/assets_book/shisan_build_background.hpp.
 */
#include "ui/assets_book/shisan_build_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/assets_book/ShisanBuild.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The backgrounds (z 0 and 1) and the title (z 7). */
ShisanBuildBackground::ShisanBuildBackground(ShisanBuild *page)
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles;

    this->page = page;
    gfx_table = page->gfx_table_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("zouchiku_00.NCBR"));
    backgrounds[0] = sprite_create_screen_named_sized(
        tiles, gfx_table->data_by_name("zouchiku_00.NCLR"), 128, 108, 256, 168, "zouchiku_00.NCBR",
        "zouchiku_00.NCLR", 0, 0);
    backgrounds[0]->set_depth(0);
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("zouchiku_01.NCBR"));
    backgrounds[1] =
        sprite_create_screen_named(tiles, gfx_table->data_by_name("zouchiku_01.NCLR"), 205, 160,
                                   "zouchiku_01.NCBR", "zouchiku_01.NCLR", 0, 0);
    backgrounds[1]->set_depth(1);
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("zouchiku_title.NCBR"));
    title = sprite_create_screen_named(tiles, gfx_table->data_by_name("zouchiku_00.NCLR"), 128, 40,
                                       "zouchiku_title.NCBR", "zouchiku_00.NCLR", 0, 0);
    title->set_depth(7);
}

ShisanBuildBackground::~ShisanBuildBackground()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        CellSprite::destroy(backgrounds[i]);
    }
    CellSprite::destroy(title);
}

/* Queue the backgrounds and the title for drawing. */
void ShisanBuildBackground::draw()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        BillboardDrawList::instance()->submit(backgrounds[i]);
    }
    BillboardDrawList::instance()->submit(title);
}
