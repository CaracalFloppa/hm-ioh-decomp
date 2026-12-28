/* title_fade.cpp: TitleFade, one fade-in of the title's cells and their shadows.
 *
 * The class is in ui/title/title_fade.hpp.
 */
#include "ui/title/title_fade.hpp"

#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Set up one fade: its cell, the cell's shadow and the level it starts from (the level rises by
 * one a frame, so a negative one is a delay). */
void TitleFade::init(Cell *cell, Cell *shadow, s16 start_frame)
{
    done = 0;
    this->cell = cell;
    this->shadow = shadow;
    this->level = start_frame;
    this->shadow->draw_flags_set(CELL_POLYGON_ID_1);
}

/* Fade the cell in with the level (alpha 1..31), done at 31. */
void TitleFade::cell_show()
{
    WidgetList *list;
    u8 alpha;

    if (level <= -1)
        return;
    list = WidgetList::instance();
    if (cell->alpha == CELL_ALPHA_OPAQUE) {
        list->add(cell);
        return;
    }
    alpha = level;
    if (alpha == CELL_ALPHA_OPAQUE)
        done = 1;
    cell->alpha = alpha;
    if (alpha != 0)
        list->add(cell);
}

/* The shadow follows the level up to TITLE_FADE_SHADOW_ALPHA and stays there; it is drawn from
 * level 1 on. */
void TitleFade::shadow_show()
{
    WidgetList *list;
    u8 alpha;

    if (level <= -1)
        return;
    list = WidgetList::instance();
    if (cell->alpha == CELL_ALPHA_OPAQUE) {
        list->add(shadow);
        return;
    }
    alpha = level;
    if (alpha <= TITLE_FADE_SHADOW_ALPHA)
        shadow->alpha = alpha;
    if (alpha != 0)
        list->add(shadow);
}

/* Jump to the end of the fade. */
void TitleFade::finish()
{
    cell->alpha = CELL_ALPHA_OPAQUE;
    shadow->alpha = TITLE_FADE_SHADOW_ALPHA;
    level = CELL_ALPHA_OPAQUE;
    done = 1;
}

/* Step the level while the fade runs. */
void TitleFade::level_step()
{
    if (done == 0)
        level++;
}
