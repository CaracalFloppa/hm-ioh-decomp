/* suteki_background.cpp: SutekiBackground, the background of the Wonderful console's tool view: the
 * title picture and the tool's background.
 *
 * The class is in ui/rucksack/suteki_background.hpp. */
#include "ui/rucksack/suteki_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/language.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// DATA
// --------------------

/* The title picture's tiles by language (only the first is used). */
static const char *const s_titles[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/under_title06_Eng.NCBR",
    /* LANGUAGE_FRENCH */ "rom/pics/console/bin/under_title06_Fre.NCBR",
    /* LANGUAGE_GERMAN */ "rom/pics/console/bin/under_title06_Ger.NCBR",
    /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/under_title06_Ita.NCBR",
    /* LANGUAGE_SPANISH */ "rom/pics/console/bin/under_title06_Spa.NCBR",
};

/* The background's tiles and palette. */
static TileFiles s_background = {"suteki_board.NCBR", "suteki_board.NCLR"};

// --------------------
// FUNCTIONS
// --------------------

/* The title picture (z 2) and the background from `gfx_table` (z 1). */
SutekiBackground::SutekiBackground(XbbTable *gfx_table)
{
    sprites[0] = sprite_create_screen(s_titles[LANGUAGE_ENGLISH],
                                      "rom/pics/console/bin/under_title00.NCLR", 64, 176, 0);
    sprites[0]->set_depth(2);
    {
        const char *palette = s_background.palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_background.tiles));
        sprites[1] = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 224, 152,
                                                s_background.tiles, palette, 0, 0);
        sprites[1]->set_depth(1);
    }
}

SutekiBackground::~SutekiBackground()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++)
        CellSprite::destroy(sprites[i]);
}

/* Queue the two sprites for drawing. */
void SutekiBackground::submit()
{
    BillboardDrawList &list = *BillboardDrawList::instance();
    int i;
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        list.submit(sprites[i]);
    }
}
