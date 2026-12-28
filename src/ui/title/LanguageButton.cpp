/* LanguageButton.cpp: the yes/no buttons of the title's language confirmation window. Each button
 * is a LanguageButton, a MenuWidget.
 */
#include "ui/title/LanguageButton.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

#include "ui/title/LanguageWindow.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The yes and no buttons' x, by answer: LANGUAGE_BUTTON_LEFT, then LANGUAGE_BUTTON_PITCH apart. */
#define LANGUAGE_BUTTON_LEFT 40
#define LANGUAGE_BUTTON_PITCH 120

// --------------------
// FUNCTIONS
// --------------------

LanguageButton::LanguageButton()
{
    int i;

    pressed = 0;
    for (i = 0; i < ARRAY_COUNT(cell_files); i++) {
        cell_files[i] = 0;
    }
}

/* Destructor: the cell and the tile copies. */
LanguageButton::~LanguageButton()
{
    int i;

    Cell::release(cell, 0);
    for (i = 0; i < ARRAY_COUNT(cell_files); i++) {
        if (cell_files[i] != 0) {
            delete[] cell_files[i];
        }
        cell_files[i] = 0;
    }
}

/* Pressed: the pressed sequence (the five languages' normal ones come first, then their pressed
 * ones). */
void LanguageButton::press()
{
    if (!press_gate()) {
        return;
    }
    pressed = true;
    cell->sequence_set((u16)(language + LANGUAGE_COUNT));
}

/* Moved outside: back to the normal frame. */
void LanguageButton::outside()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    cell->sequence_set(language);
}

/* Released inside: back to the normal frame, tell the window which button was
 * chosen. */
void LanguageButton::not_touching()
{
    if (!pressed) {
        return;
    }
    pressed = false;
    cell->sequence_set(language);
    window->choose(answer);
}

/* Queue the cell. */
bool LanguageButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* The window's two buttons (yes, no). */
LanguageButton *LanguageButton::array_create(LanguageWindow *window)
{
    int i;
    LanguageButton *buttons = new ("LanguageButton.cpp(96)") LanguageButton[LANGUAGE_ANSWER_COUNT];

    for (i = 0; i < LANGUAGE_ANSWER_COUNT; i++) {
        buttons[i].init(window, i);
    }
    return buttons;
}

/* Bind the button to the window as button `answer`: copy its tiles, build its cell (the window's
 * palette) and register its touch row. */
void LanguageButton::init(LanguageWindow *window, int answer)
{
    /* The buttons' picture files (tiles, cells, animations) by answer. */
    static const char *s_cell_files[][CELL_TILE_FILE_KIND_COUNT] = {
        {"title_bottom_yes.NCBR", "title_bottom_yes.NCER", "title_bottom_yes.NANR"},
        {"title_bottom_no.NCBR", "title_bottom_no.NCER", "title_bottom_no.NANR"},
    };
    XbbTable *gfx_table;
    const char *name;
    int size;
    int i;

    this->window = window;
    this->answer = answer;
    language = this->window->language;
    gfx_table = this->window->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(s_cell_files[this->answer]); i++) {
        name = s_cell_files[this->answer][i];
        size = gfx_table->size_by_name(name);
        cell_files[i] = new ("LanguageButton.cpp(124)") u8[size];
        MI_CpuCopy8(gfx_table->data_by_name(name), cell_files[i], size);
    }
    cell = cell_create_data_animated(
        cell_files[CELL_TILE_FILE_TILES], this->window->palette_get(),
        cell_files[CELL_TILE_FILE_CELLS], cell_files[CELL_TILE_FILE_ANIMS],
        s_cell_files[this->answer][CELL_TILE_FILE_TILES], "title_bottom_win.NCLR",
        s_cell_files[this->answer][CELL_TILE_FILE_CELLS],
        s_cell_files[this->answer][CELL_TILE_FILE_ANIMS], language_button_x_get(this->answer) + 28,
        148);
    cell->set_depth(3);
    cell->sequence_set(language);
    this->window->touch_get()->row_add(this, language_button_x_get(this->answer), 140, 56, 16, 1);
}

unsigned char language_button_x_get(int answer)
{
    return answer * LANGUAGE_BUTTON_PITCH + LANGUAGE_BUTTON_LEFT;
}
