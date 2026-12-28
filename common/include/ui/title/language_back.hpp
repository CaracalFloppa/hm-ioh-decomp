/* language_back.hpp: the language page's background: the sky, two sprites and the labels' cells. */
#ifndef IOH_LANGUAGE_BACK_HPP
#define IOH_LANGUAGE_BACK_HPP

#include "common/language.hpp"
#include "common/types.h"

#include "system/sprite/cell.hpp"

struct CellSprite;
struct LanguageLabel;
struct LanguageMain;

/* The language page's background. The sub screen's BG0 shows the sky (title_up_sky's screen, in
 * title_up_rogo's tiles and palette); the main screen has the two sprites title_bottom_lan and
 * title_bottom_sky and the five language labels, whose title_lan_select cells it holds. */
struct LanguageBack {
    LanguageBack(LanguageMain *owner);
    virtual ~LanguageBack();

    void labels_submit(int input_enabled);
    LanguageMain *owner_get();
    Cell *label_cell_get(int language, int pressed);

    /* Queue the two sprites (BillboardDrawList::submit) and step the sub screen's BG0 horizontal
     * scroll. */
    void render();

    LanguageMain *owner;
    LanguageLabel *labels;             /* one per Language */
    CellSprite *background_sprites[2]; /* title_bottom_lan over title_bottom_sky */
    Cell *cells[2 * LANGUAGE_COUNT]; /* each language's normal cell, then each one's pressed cell */
};

IOH_CHECK_SIZE(LanguageBack, 0x3C);
IOH_CHECK_OFFSET(LanguageBack, owner, 0x04);
IOH_CHECK_OFFSET(LanguageBack, labels, 0x08);
IOH_CHECK_OFFSET(LanguageBack, background_sprites, 0x0C);
IOH_CHECK_OFFSET(LanguageBack, cells, 0x14);

#endif
