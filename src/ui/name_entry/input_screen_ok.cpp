/* input_screen_ok.cpp: the name entry screen's OK button.
 *
 * The class is in ui/name_entry/input_screen_ok.hpp.
 */
#include "ui/name_entry/input_screen_ok.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

#include "ui/name_entry/InputScreen.hpp"

// --------------------
// DATA
// --------------------

/* The button frame's resources: characters, palette, cells, animation. */
static CellFiles s_frame_names = {
    "name_decision.NCBR",
    "name_decision.NCLR",
    "name_decision.NCER",
    "name_decision.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* The button's cell and its touch row. */
InputScreenOk::InputScreenOk(InputScreen *screen) : screen(screen)
{
    XbbTable *gfx_table;
    const char *anims_name;
    NNSG2dBinaryFileHeader *tiles, *palette, *cells, *anims;

    pressed = 0;
    gfx_table = this->screen->gfx_table_get();
    anims_name = s_frame_names.anims;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_frame_names.tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_frame_names.palette));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_frame_names.cells));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims_name));
    cell =
        cell_create_data_animated(tiles, palette, cells, anims, s_frame_names.tiles,
                                  s_frame_names.palette, s_frame_names.cells, anims_name, 232, 136);
    cell->sequence_set(0);
    cell->set_depth(2);
    this->screen->touch_get()->row_add(this, 212, 124, 40, 24, 1);
}

InputScreenOk::~InputScreenOk()
{
    Cell::release(cell, 1);
}

/* Put the frame on the widget list. */
bool InputScreenOk::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* Pressed: the frame's pressed look. */
void InputScreenOk::press()
{
    if (!press_gate())
        return;
    pressed = 1;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    cell->sequence_set(1);
}

/* The touch left the button. */
void InputScreenOk::outside()
{
    if (pressed == 0)
        return;
    pressed = 0;
    cell->sequence_set(0);
}

/* Released on the button: confirm the entry. */
void InputScreenOk::not_touching()
{
    if (pressed == 0)
        return;
    cell->sequence_set(0);
    screen->confirm();
    pressed = 0;
}
