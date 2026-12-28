/* shisan_shisan_background.cpp: ShisanShisanBackground, the background of the assets book's asset
 * list: the picture, then the ranch name, the word "Ranch" (s_ranch_words) and the page title
 * (s_page_titles) across its top.
 *
 * The class is in ui/assets_book/shisan_shisan_background.hpp.
 */
#include "ui/assets_book/shisan_shisan_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <string.h>

#include "common/language.hpp"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"

#include "ui/assets_book/ShisanShisan.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The picture, the word "Ranch" and the title, the ranch name. */
ShisanShisanBackground::ShisanShisanBackground(ShisanShisan *page)
{
    this->page = page;
    build_sprite();
    build_labels();
    build_name();
}

ShisanShisanBackground::~ShisanShisanBackground()
{
    CellSprite::destroy(background);
}

/* The picture. */
void ShisanShisanBackground::draw()
{
    BillboardDrawList::instance()->submit(background);
}

/* The ranch name, ending before the word "Ranch". */
void ShisanShisanBackground::build_name()
{
    char *name = GameState::instance()->ranch_name;
    int len = strlen(name);
    page->fonts_get()->add_text(name, (0x68 - len * 8) & 0xff, 24, 1, 1, FONT_MENU_YELLOW);
}

/* The background's files: its NCBR and NCLR. */
static TileFiles s_board_files = {"menu_shisan00.NCBR", "menu_shisan00.NCLR"};

/* The picture, the whole screen. */
void ShisanShisanBackground::build_sprite()
{
    XbbTable *gfx_table = page->gfx_table_get();
    const char *palette_name = s_board_files.palette;
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_board_files.tiles));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_name));

    background = sprite_create_screen_named_sized(tiles, palette, 128, 96, 256, 192,
                                                  s_board_files.tiles, palette_name, 0, 0);
    background->set_depth(0);
}

/* The word "Ranch" by language (English, French, German, Italian, Spanish); only the first is
 * read. */
static const char *s_ranch_words[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "Ranch",
    /* LANGUAGE_FRENCH */ "Ferme",
    /* LANGUAGE_GERMAN */ "Ranch",
    /* LANGUAGE_ITALIAN */ "Ranch",
    /* LANGUAGE_SPANISH */ "Granja",
};
/* The page title by language, in the same order; only the first is read. */
static const char *const s_page_titles[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "Asset List",
    /* LANGUAGE_FRENCH */ "Liste biens",
    /* LANGUAGE_GERMAN */ "Inventar",
    /* LANGUAGE_ITALIAN */ "Elenco ris.",
    /* LANGUAGE_SPANISH */ "Lista bienes",
};

/* The word "Ranch" and the page title one character after it. */
void ShisanShisanBackground::build_labels()
{
    FontManager *fonts = page->fonts_get();
    const char *ranch = s_ranch_words[LANGUAGE_ENGLISH];
    s8 width = strlen(ranch) + 1;

    fonts->add_text(ranch, 112, 24, 1, 1, FONT_MENU_YELLOW);
    fonts->add_text(s_page_titles[LANGUAGE_ENGLISH], (((s8)(width + 1) << 3) + 104) & 0xff, 24, 1,
                    1, FONT_MENU_YELLOW);
}
