/* ShisanInhabitant.cpp: the inhabitants page of the assets book: the background, the inhabitant
 * panel and the inhabitant list.
 *
 * The class is in ui/assets_book/ShisanInhabitant.hpp.
 */
#include "ui/assets_book/ShisanInhabitant.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/assets_book/shisan_inhabitant_background.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanInhabitantList.hpp"
#include "ui/assets_book/SubInhabitant.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanInhabitant_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanInhabitant_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanInhabitant_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanInhabitant_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanInhabitant_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The hearts and the NEW icon, the background, the panel, the inhabitant list and the return
 * button. */
ShisanInhabitant::ShisanInhabitant(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    build_sprites();
    background = new ("ShisanInhabitant.cpp(51)") ShisanInhabitantBackground(this);
    panel = new (g_object_manager.pool[POOL_SUB_INHABITANT]) SubInhabitant;
    list = new ("ShisanInhabitant.cpp(59)") ShisanInhabitantList(this);
    return_button_create(9);
}

ShisanInhabitant::~ShisanInhabitant()
{
    int i;

    delete background;
    delete list;
    delete panel;
    for (i = 0; i < ARRAY_COUNT(hearts); i++)
        CellSprite::destroy(hearts[i]);
    Cell::release(new_icon, 1);
}

/* The touch rows and the return button, then the list. */
bool ShisanInhabitant::update()
{
    ShisanBasePart::update();
    list->update();
    return true;
}

/* The list, then the background. */
void ShisanInhabitant::draw()
{
    list->draw();
    background->draw();
}

/* The two hearts' tiles, in the gfx table. */
static const char *s_heart_tiles[] = {
    "inhabitant_heart01.NCBR",
    "inhabitant_heart02.NCBR",
};

/* The hearts' palette, then the NEW icon's files. */
static struct {
    const char *heart_palette;
    CellFiles cell;
} s_new_icon = {
    "inhabitant_00.NCLR",
    {"inhabitant_new_icon.NCBR", "inhabitant_01.NCLR", "inhabitant_new_icon.NCER",
     "inhabitant_new_icon.NANR"},
};

/* The two heart sprites and the NEW icon. Nothing draws them: each row builds its own. */
void ShisanInhabitant::build_sprites()
{
    XbbTable *gfx_table;
    const char *file_name;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    NNSG2dBinaryFileHeader *cells;
    NNSG2dBinaryFileHeader *anims;

    gfx_table = gfx_table_get();
    file_name = s_new_icon.heart_palette;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_heart_tiles[0]));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(file_name));
    hearts[0] = sprite_create_screen_named(tiles, palette, 0, 0, s_heart_tiles[0], file_name, 0, 0);

    file_name = s_new_icon.heart_palette;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_heart_tiles[1]));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(file_name));
    hearts[1] = sprite_create_screen_named(tiles, palette, 0, 0, s_heart_tiles[1], file_name, 0, 0);

    file_name = s_new_icon.cell.anims;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_new_icon.cell.tiles));
    palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_new_icon.cell.palette));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_new_icon.cell.cells));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(file_name));
    new_icon =
        cell_create_data_animated(tiles, palette, cells, anims, s_new_icon.cell.tiles,
                                  s_new_icon.cell.palette, s_new_icon.cell.cells, file_name, 0, 0);
}

/* The inhabitant panel (the rows show their messages on it). */
SubInhabitant *ShisanInhabitant::panel_get()
{
    return panel;
}
