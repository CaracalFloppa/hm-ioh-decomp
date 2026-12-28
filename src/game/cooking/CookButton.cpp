/* CookButton.cpp: the make and cancel buttons of the cooking screen's make-count window: pressed by
 * a touch, acting through the window when released on.
 *
 * The class is in game/cooking/CookButton.hpp. */
#include "game/cooking/CookButton.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"

#include "game/cooking/CookWindow.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

CookButton::CookButton()
{
    pressed = 0;
}

CookButton::~CookButton()
{
    int i;

    Cell::release(cell, 0);
    for (i = 0; i < ARRAY_COUNT(files); i++)
        delete[] files[i];
}

/* A press lights the button. */
void CookButton::press()
{
    if (!press_gate())
        return;
    pressed = true;
    cell->sequence_set(1);
}

/* The touch left the button; unlight it. */
void CookButton::outside()
{
    if (!pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
}

/* Released on the button; unlight it and act. */
void CookButton::not_touching()
{
    if (!pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
    window->choose(index);
}

/* Show the button. */
bool CookButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* The two buttons of `window`. */
CookButton *CookButton::array_create(CookWindow *window)
{
    int i;
    CookButton *pair = new ("CookButton.cpp(131)") CookButton[COOK_BUTTONS];

    for (i = 0; i < COOK_BUTTONS; i++) {
        pair[i].init(window, i);
    }
    return pair;
}

/* Button `index` of `window`: heap copies of its three files from the window's pictures, the cell
 * under the window's choice palette and its touch row. */
void CookButton::init(CookWindow *window, int index)
{
    /* The files of each button: tiles, cells, animation. */
    static const char *file_names[][CELL_TILE_FILE_KIND_COUNT] = {
        {"cook01_make.NCBR", "cook01_make.NCER", "cook01_make.NANR"},
        {"cook01_cancel.NCBR", "cook01_cancel.NCER", "cook01_cancel.NANR"},
    };
    XbbTable *gfx_table;
    const char *name;
    int size;
    int i;

    this->window = window;
    this->index = index;
    gfx_table = this->window->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(files); i++) {
        name = file_names[this->index][i];
        size = gfx_table->size_by_name(name);
        files[i] = new ("CookButton.cpp(219)") u8[size];
        MI_CpuCopy8(gfx_table->data_by_name(name), files[i], size);
    }
    u8 button = this->index;
    cell = cell_create_data_animated(
        files[CELL_TILE_FILE_TILES], this->window->choice_palette_get(12),
        files[CELL_TILE_FILE_CELLS], files[CELL_TILE_FILE_ANIMS],
        file_names[button][CELL_TILE_FILE_TILES], "cook01_choice.NCLR",
        file_names[button][CELL_TILE_FILE_CELLS], file_names[button][CELL_TILE_FILE_ANIMS],
        (short)(button_x(button) + 28), 148);
    cell->set_depth(36);
    cell->sequence_set(0);
    this->window->touch_get()->row_add(this, button_x(this->index), 140, 56, 16, 1);
}

/* The x of button `index`. */
u8 CookButton::button_x(int index)
{
    return (index * COOK_BUTTON_SPACING + COOK_BUTTON_FIRST_X) & 0xff;
}
