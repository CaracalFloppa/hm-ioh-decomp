/* RuckButton.cpp: the rucksack console's two side buttons: touched, they show it, and a cell
 * dropped on one is eaten or thrown away.
 *
 * The class is in ui/rucksack/RuckButton.hpp. */
#include "ui/rucksack/RuckButton.hpp"

#include "common/heap.h"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/ruck.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The y of button `index` (the buttons stand in a column at x 4). */
u8 RuckButton::button_y(u8 index)
{
    return index * RUCK_BUTTON_SPACING + RUCK_BUTTON_FIRST_Y;
}

/* Constructor: enabled, not touched or held. */
RuckButton::RuckButton()
{
    touched = 0;
    enabled = 1;
    pressed = 0;
}

RuckButton::~RuckButton()
{
    Cell::release(cell, 0);
}

/* Draw the cell. */
bool RuckButton::update()
{
    touched = 0;
    WidgetList::instance()->add(cell);
    return true;
}

/* The two buttons of `ruck`. */
RuckButton *RuckButton::array_create(ConsoleBase *ruck)
{
    u8 i;
    RuckButton *buttons = new ("RuckButton.cpp(89)") RuckButton[RUCK_BUTTON_COUNT];

    for (i = 0; i < RUCK_BUTTON_COUNT; i++) {
        buttons[i].init(ruck, i);
    }
    return buttons;
}

/* Button `index` of `ruck`: its cell, idle, and its touch row. */
void RuckButton::init(ConsoleBase *ruck, int index)
{
    /* The files of each button: tiles, cells, animations. */
    static CellTileFiles files[] = {
        /* RUCK_BUTTON_EAT */ {"rom/pics/console/bin/button_eat.NCBR",
                               "rom/pics/console/bin/button_eat.NCER",
                               "rom/pics/console/bin/button_eat.NANR"},
        /* RUCK_BUTTON_DISCARD */
        {"rom/pics/console/bin/button_dustbox.NCBR", "rom/pics/console/bin/button_dustbox.NCER",
         "rom/pics/console/bin/button_dustbox.NANR"},
    };

    this->ruck = ruck;
    this->index = index;
    cell = cell_create_files(files[index & 0xff].tiles, "rom/pics/console/bin/button_eat.NCLR",
                             files[index & 0xff].cells, files[index & 0xff].anims, 4,
                             button_y(index & 0xff));
    cell->sequence_set(RUCK_BUTTON_SEQ_IDLE);
    cell->set_depth(5);
    this->ruck->touch_get()->row_add(this, 4, button_y(this->index), 32, 32,
                                     CONSOLE_TOUCH_KEY_SIDE_BUTTON);
}

/* The pressed look; the console eats or throws away `cell`'s item (true when it did). */
bool RuckButton::drop(ItemCell *cell)
{
    this->cell->sequence_set(RUCK_BUTTON_SEQ_PRESSED);
    return static_cast<Ruck *>(ruck)->button_drop(index, cell);
}

/* Touched by a drag: the pressed look. */
void RuckButton::drag_over()
{
    if (enabled == 0) {
        return;
    }
    touched = 1;
    cell->sequence_set(RUCK_BUTTON_SEQ_PRESSED);
}

/* Pressed; hold it once the press counts. */
void RuckButton::press()
{
    if (enabled == 0) {
        return;
    }
    touched = 1;
    if (press_gate()) {
        pressed = 1;
    }
    if (pressed == 0) {
        return;
    }
    cell->sequence_set(RUCK_BUTTON_SEQ_PRESSED);
}

/* Moved off: let go. */
void RuckButton::outside()
{
    if (enabled == 0) {
        return;
    }
    if (touched) {
        return;
    }
    pressed = 0;
    cell->sequence_set(RUCK_BUTTON_SEQ_IDLE);
}

/* Released: a pressed button eats or throws away the held cell's item. */
void RuckButton::not_touching()
{
    if (enabled == 0) {
        return;
    }
    if (pressed != 0) {
        static_cast<Ruck *>(ruck)->button_drop(index, 0);
        pressed = 0;
        cell->sequence_set(RUCK_BUTTON_SEQ_PRESSED);
    } else {
        cell->sequence_set(RUCK_BUTTON_SEQ_IDLE);
    }
}

/* Enable or disable the button. */
void RuckButton::enabled_set(int enabled)
{
    this->enabled = enabled;
}
