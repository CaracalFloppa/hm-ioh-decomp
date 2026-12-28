/* title_fade.hpp: TitleFade, one fade-in of the title's cells. */
#ifndef IOH_TITLE_FADE_HPP
#define IOH_TITLE_FADE_HPP

#include "common/types.h"

struct Cell;

/* the shadow's alpha at the end of the fade (Cell::alpha, 0..31) */
#define TITLE_FADE_SHADOW_ALPHA 12

/* One fade-in of TitleBack (TitleBack makes ten with one new[]): a cell and its shadow (a
 * title_wifi_rogo shadow cell: TitleCell) follow a level that counts up by one a frame from a
 * negative delay to 31. */
struct TitleFade {
    void init(Cell *cell, Cell *shadow, s16 start_frame);
    void cell_show();
    void shadow_show();
    void finish();
    void level_step();

    u8 done; /* 1 once the cell is at full alpha */
    s16 level;
    Cell *cell;
    Cell *shadow; /* alpha up to TITLE_FADE_SHADOW_ALPHA, drawn with CELL_POLYGON_ID_1 */
};
IOH_CHECK_OFFSET(TitleFade, level, 0x02);
IOH_CHECK_OFFSET(TitleFade, cell, 0x04);
IOH_CHECK_OFFSET(TitleFade, shadow, 0x08);
IOH_CHECK_SIZE(TitleFade, 0xC);

#endif
