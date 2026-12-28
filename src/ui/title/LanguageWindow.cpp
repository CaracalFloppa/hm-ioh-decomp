/* LanguageWindow.cpp: the title's language confirmation window: the yes/no window LanguageMain
 * opens over the selected language (LanguageWindow).
 */
#include "ui/title/LanguageWindow.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

#include "ui/title/LanguageButton.hpp"

// --------------------
// DATA
// --------------------

/* The windows' picture files (tiles, cells, animations) by language. */
static const char *s_cell_files[LANGUAGE_COUNT][CELL_TILE_FILE_KIND_COUNT] = {
    /* LANGUAGE_ENGLISH */ {"title_bottom_win_Eng.NCBR", "title_bottom_win_Eng.NCER",
                            "title_bottom_win_Eng.NANR"},
    /* LANGUAGE_FRENCH */
    {"title_bottom_win_Fre.NCBR", "title_bottom_win_Fre.NCER", "title_bottom_win_Fre.NANR"},
    /* LANGUAGE_GERMAN */
    {"title_bottom_win_Ger.NCBR", "title_bottom_win_Ger.NCER", "title_bottom_win_Ger.NANR"},
    /* LANGUAGE_ITALIAN */
    {"title_bottom_win_Ita.NCBR", "title_bottom_win_Ita.NCER", "title_bottom_win_Ita.NANR"},
    /* LANGUAGE_SPANISH */
    {"title_bottom_win_Spa.NCBR", "title_bottom_win_Spa.NCER", "title_bottom_win_Spa.NANR"},
};

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: copy the language's tiles and the palette, build the cell, the
 * touch manager and the two buttons. */
LanguageWindow::LanguageWindow(XbbTable *gfx_table, int language)
{
    int i;
    int size;

    this->gfx_table = gfx_table;
    this->language = language;
    state = LANGUAGE_WINDOW_OPEN;
    callback = 0;
    for (i = 0; i < ARRAY_COUNT(s_cell_files[language]); i++) {
        size = this->gfx_table->size_by_name(s_cell_files[language][i]);
        cell_files[i] = new ("LanguageWindow.cpp(48)") u8[size];
        MI_CpuCopy8(gfx_table->data_by_name(s_cell_files[language][i]), cell_files[i], size);
    }
    size = gfx_table->size_by_name("title_bottom_win.NCLR");
    palette = new ("LanguageWindow.cpp(53)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name("title_bottom_win.NCLR"), palette, size);
    cell = cell_create_data_animated(
        cell_files[CELL_TILE_FILE_TILES], palette, cell_files[CELL_TILE_FILE_CELLS],
        cell_files[CELL_TILE_FILE_ANIMS], s_cell_files[language][CELL_TILE_FILE_TILES],
        "title_bottom_win.NCLR", s_cell_files[language][CELL_TILE_FILE_CELLS],
        s_cell_files[language][CELL_TILE_FILE_ANIMS], 128, 96);
    cell->set_depth(2);
    cell->sequence_set(0);
    touch = new ("LanguageWindow.cpp(64)") TouchManager;
    buttons = LanguageButton::array_create(this);
}

LanguageWindow::~LanguageWindow()
{
    release();
}

/* Destroy the buttons and the touch manager, free the cell and the copies. */
void LanguageWindow::release()
{
    int i;

    if (buttons != 0) {
        delete[] buttons;
        buttons = 0;
    }
    if (touch != 0) {
        delete touch;
        touch = 0;
    }
    if (palette != 0) {
        delete[] palette;
        palette = 0;
    }
    if (cell != 0) {
        Cell::release(cell, 0);
        cell = 0;
    }
    for (i = 0; i < ARRAY_COUNT(cell_files); i++) {
        if (cell_files[i] != 0) {
            delete[] cell_files[i];
            cell_files[i] = 0;
        }
    }
}

/* Reopen the window: idle again, its touch rows enabled (LanguageMain::select). */
void LanguageWindow::open()
{
    state = LANGUAGE_WINDOW_OPEN;
    touch->enabled_set(1);
}

/* One frame; -1 without a touch manager, else the answer (answer_check). */
int LanguageWindow::update()
{
    int i;

    if (touch == 0) {
        return -1;
    }
    touch->update();
    WidgetList::instance()->add(cell);
    for (i = 0; i < LANGUAGE_ANSWER_COUNT; i++) {
        buttons[i].update();
    }
    return answer_check();
}

/* The state; on yes also store the language in the game state and put the island's name back to
 * its default. */
int LanguageWindow::answer_check()
{
    switch (state) {
    case LANGUAGE_WINDOW_OPEN:
        break;
    case LANGUAGE_WINDOW_YES:
        GameState::instance()->language = language;
        GameState::instance()->island_name_reset();
        break;
    case LANGUAGE_WINDOW_NO:
        break;
    }
    return state;
}

/* A button was chosen (a LanguageAnswer): disable the rows, play its sound. */
void LanguageWindow::choose(int answer)
{
    touch->enabled_set(0);
    switch (answer) {
    case LANGUAGE_ANSWER_YES:
        sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
        state = LANGUAGE_WINDOW_YES;
        break;
    case LANGUAGE_ANSWER_NO:
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        state = LANGUAGE_WINDOW_NO;
        break;
    }
}

/* The buttons' accessors. */
XbbTable *LanguageWindow::gfx_table_get()
{
    return gfx_table;
}

TouchManager *LanguageWindow::touch_get()
{
    return touch;
}

u8 *LanguageWindow::palette_get()
{
    return palette;
}
