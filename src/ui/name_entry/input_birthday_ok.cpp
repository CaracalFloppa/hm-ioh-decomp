/* input_birthday_ok.cpp: the birthday entry screen's OK button: the birthday01 picture, which
 * confirms the chosen date when released.
 *
 * The class is in ui/name_entry/input_birthday_ok.hpp. */
#include "ui/name_entry/input_birthday_ok.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

#include "ui/name_entry/InputBirthday.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Enabled, not pressed; the button's cell and the touch rectangle around it. */
InputBirthdayOk::InputBirthdayOk(InputBirthday *screen)
{
    static CellFiles names = {"birthday01.NCBR", "birthday01.NCLR", "birthday01.NCER",
                              "birthday01.NANR"};
    XbbTable *gfx_table;
    const char *anim_name;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    NNSG2dBinaryFileHeader *cells;
    NNSG2dBinaryFileHeader *anims;

    this->screen = screen;
    enabled = 1;
    pressed = 0;
    gfx_table = this->screen->gfx_table_get();
    anim_name = names.anims;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.palette));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.cells));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anim_name));
    cell = cell_create_data_animated(tiles, palette, cells, anims, names.tiles, names.palette,
                                     names.cells, anim_name, 212, 166);
    cell->sequence_set(0);
    cell->set_depth(2);
    rect_set(192, 156, 40, 20);
}

/* Destructor; releases the cell. */
InputBirthdayOk::~InputBirthdayOk()
{
    Cell::release(cell, 1);
}

/* Draw the cell, then the widget's update. */
bool InputBirthdayOk::update()
{
    WidgetList::instance()->add(cell);
    MenuWidget::update();
    return true;
}

/* On a press of the enabled button, the click and the pressed frame. */
void InputBirthdayOk::press()
{
    if (enabled == 0)
        return;
    if (!press_gate())
        return;
    pressed = true;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    cell->sequence_set(1);
}

/* The touch left the pressed button: back to the normal frame. */
void InputBirthdayOk::outside()
{
    if (enabled == 0 || !pressed)
        return;
    pressed = false;
    cell->sequence_set(0);
}

/* Released on the pressed button: the normal frame, then the screen's confirm. */
void InputBirthdayOk::not_touching()
{
    if (enabled == 0 || !pressed)
        return;
    cell->sequence_set(0);
    screen->confirm();
    pressed = false;
}

/* Enable or disable the button. */
void InputBirthdayOk::set_enabled(int value)
{
    enabled = value;
}
