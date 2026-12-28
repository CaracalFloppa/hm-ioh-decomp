/* ShisanBuild.cpp: the building (zouchiku) page of the assets book: the background, the seven
 * building cards, the cursor and the extension panel.
 *
 * The class is in ui/assets_book/ShisanBuild.hpp.
 */
#include "ui/assets_book/ShisanBuild.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "game/development/SubExtension.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/assets_book/shisan_build_background.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanBuildCard.hpp"

// --------------------
// DATA
// --------------------

/* The page's graphics file (a .bin of sprite files), by language (only the first is loaded). */
static const char *const s_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/ShisanZouchiku_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/ShisanZouchiku_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/ShisanZouchiku_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/ShisanZouchiku_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/ShisanZouchiku_Spa.bin",
};

/* The cursor's resources in the gfx table: tiles, palette, cells, animations. */
static CellFiles s_cursor = {
    "zouchiku_cursor.NCBR",
    "zouchiku_00.NCLR",
    "zouchiku_cursor.NCER",
    "zouchiku_cursor.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* The background, the seven cards, the return button, the cursor and the extension panel, with
 * the cursor on the first card. */
ShisanBuild::ShisanBuild(ShisanMain *screen, s32 page_arg)
    : ShisanBasePart(screen, page_arg, s_gfx_paths[LANGUAGE_ENGLISH])
{
    XbbTable *gfx_table;
    const char *anims;

    cursor_card = 0;
    background = new ("ShisanBuild.cpp(48)") ShisanBuildBackground(this);
    cards = ShisanBuildCard::array_create(this);
    return_button_create(9);
    gfx_table = gfx_table_get();
    anims = s_cursor.anims;
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.tiles));
    NNSG2dBinaryFileHeader *pltt =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.palette));
    NNSG2dBinaryFileHeader *cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_cursor.cells));
    cursor =
        cell_create_data_animated(tiles, pltt, cells, gfx_table->data_by_name(anims),
                                  s_cursor.tiles, s_cursor.palette, s_cursor.cells, anims, 128, 96);
    cursor->set_depth(5);
    panel = new (g_object_manager.pool[POOL_SUB_EXTENSION]) SubExtension;
    cursor_move(cards);
}

ShisanBuild::~ShisanBuild()
{
    Cell::release(cursor, 1);
    delete background;
    delete[] cards;
    delete panel;
}

/* The touch rows and the return button, then the seven cards. */
bool ShisanBuild::update()
{
    int i;

    ShisanBasePart::update();
    for (i = 0; i < SHISAN_BUILD_COUNT; i++)
        cards[i].update();
    return true;
}

/* The seven cards, then the background. */
void ShisanBuild::draw()
{
    int i;

    for (i = 0; i < SHISAN_BUILD_COUNT; i++)
        cards[i].render();
    background->draw();
}

/* Move the cursor onto `card` (taking it off the old one) and open the card's
 * kind on the panel. */
void ShisanBuild::cursor_move(ShisanBuildCard *card)
{
    if (cursor_card != 0)
        cursor_card->cursor_clear();
    cursor_card = card;
    card->cursor_show(cursor, panel);
}

/* How complete the ranch's buildings are, in percent: the cards' average (at least 1 once any
 * figure is not 0). */
int ShisanBuild::level_average()
{
    int total = 0;
    int i;

    for (i = 0; i < SHISAN_BUILD_COUNT; i++)
        total += ShisanBuildCard::building_level(i);
    if (total >= 1 && total < SHISAN_BUILD_COUNT)
        total = SHISAN_BUILD_COUNT;
    return total / SHISAN_BUILD_COUNT;
}
