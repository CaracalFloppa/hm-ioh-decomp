/* BoxCookButton.cpp: the cook console's (BoxCook) two buttons, cook and leave.
 *
 * The class is in game/cooking/BoxCookButton.hpp.
 */
#include "game/cooking/BoxCookButton.hpp"

#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/types.h"

#include "game/cooking/BoxCook.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxCookButton::BoxCookButton()
{
    pressed = 0;
}

BoxCookButton::~BoxCookButton()
{
    int i;

    Cell::release(cell, 0);
    for (i = 0; i < ARRAY_COUNT(files); i++)
        delete[] files[i];
}

/* On a press, light the button. */
void BoxCookButton::press()
{
    if (!press_gate())
        return;
    pressed = 1;
    cell->sequence_set(1);
}

/* Moved off while pressed: let go without acting. */
void BoxCookButton::outside()
{
    if (pressed == 0)
        return;
    pressed = 0;
    cell->sequence_set(0);
}

/* Released while pressed: act on choice `index`. */
void BoxCookButton::not_touching()
{
    if (pressed == 0)
        return;
    pressed = 0;
    cell->sequence_set(0);
    console->choose(index);
}

/* Queue the cell on the widget list. */
bool BoxCookButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* The two buttons. */
BoxCookButton *BoxCookButton::array_create(BoxCook *console)
{
    int i;
    BoxCookButton *pair = new ("BoxCookButton.cpp(139)") BoxCookButton[BOX_COOK_BUTTON_COUNT];

    for (i = 0; i < BOX_COOK_BUTTON_COUNT; i++) {
        pair[i].init(console, i);
    }
    return pair;
}

/* Button `index` of `console`: heap copies of its three files from the cooking screen's pictures,
 * the cell under the console's choice palette and its touch row. */
void BoxCookButton::init(BoxCook *console, int index)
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

    this->console = console;
    this->index = index;
    gfx_table = this->console->cook_gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(files); i++) {
        name = file_names[this->index][i];
        size = gfx_table->size_by_name(name);
        files[i] = new ("BoxCookButton.cpp(225)") u8[size];
        MI_CpuCopy8(gfx_table->data_by_name(name), files[i], size);
    }
    u8 button = this->index;
    cell = cell_create_data_animated(
        files[CELL_TILE_FILE_TILES], this->console->choice_palette_get(),
        files[CELL_TILE_FILE_CELLS], files[CELL_TILE_FILE_ANIMS],
        file_names[button][CELL_TILE_FILE_TILES], "cook01_choice.NCLR",
        file_names[button][CELL_TILE_FILE_CELLS], file_names[button][CELL_TILE_FILE_ANIMS],
        (short)(button_x(button) + 28), 164);
    cell->set_depth(5);
    cell->sequence_set(0);
    this->console->touch_get()->row_add(this, button_x(this->index), 156, 56, 16,
                                        CONSOLE_TOUCH_KEY_FRONT);
}

/* The x of button `index`. */
u8 BoxCookButton::button_x(int index)
{
    return index * BOX_COOK_BUTTON_SPACING + BOX_COOK_BUTTON_FIRST_X;
}
