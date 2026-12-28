/* DiaryButton.cpp: the save/load screen's Yes/No buttons. Each button is a DiaryButton
 * (ui/diary/DiaryButton.hpp), a MenuWidget.
 */
#include "ui/diary/DiaryButton.hpp"

#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/diary/Diary.hpp"

// --------------------
// FUNCTIONS
// --------------------

DiaryButton::DiaryButton()
{
    tapped = 0;
    touch_state = DIARY_BUTTON_IDLE;
    text = 0;
}

DiaryButton::~DiaryButton()
{
    Cell::release(cell, 1);
    if (text != 0) {
        text->deactivate();
    }
    touch_row->deactivate();
}

/* Queue the cell. */
bool DiaryButton::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* Pressed: the pressed text and color. */
void DiaryButton::press()
{
    if (!press_gate()) {
        return;
    }
    touch_state = DIARY_BUTTON_PRESSED;
    build_text(touch_state);
    cell->sequence_set(touch_state);
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
}

/* Moved outside while pressed: back to idle. */
void DiaryButton::outside()
{
    if (touch_state != DIARY_BUTTON_PRESSED) {
        return;
    }
    touch_state = DIARY_BUTTON_IDLE;
    build_text(touch_state);
    cell->sequence_set(touch_state);
}

/* Released inside: tapped. */
void DiaryButton::not_touching()
{
    if (touch_state != DIARY_BUTTON_PRESSED) {
        return;
    }
    tapped = 1;
    touch_state = DIARY_BUTTON_IDLE;
    build_text(touch_state);
    cell->sequence_set(touch_state);
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
}

/* The Yes and No buttons. */
DiaryButton *DiaryButton::array_create(DiaryScreen *owner)
{
    unsigned char i;
    DiaryButton *buttons = new ("DiaryButton.cpp(155)") DiaryButton[DIARY_BUTTON_COUNT];
    for (i = 0; i < DIARY_BUTTON_COUNT; i++) {
        buttons[i].init(owner, i);
    }
    return buttons;
}

/* The button cell's files: tiles, palette, cells, animations. */
static const char *s_cell_files[CELL_FILE_KIND_COUNT] = {
    /* CELL_FILE_TILES */ "diary_messe.NCBR",
    /* CELL_FILE_PALETTE */ "diary_messe.NCLR",
    /* CELL_FILE_CELLS */ "diary_messe.NCER",
    /* CELL_FILE_ANIMS */ "diary_messe.NANR",
};

/* Bind the button to the screen as button `index`, build its text, its cell and
 * its touch row. */
void DiaryButton::init(DiaryScreen *owner, int index)
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles, *palette, *cells, *anims;
    u8 x;
    const char **cell_files = s_cell_files;
    const char *anims_file;

    this->owner = owner;
    this->index = index;
    build_text(touch_state);
    gfx_table = this->owner->gfx_table_get();
    anims_file = cell_files[CELL_FILE_ANIMS];
    tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(cell_files[CELL_FILE_TILES]));
    palette = static_cast<NNSG2dBinaryFileHeader *>(
        gfx_table->data_by_name(cell_files[CELL_FILE_PALETTE]));
    cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(cell_files[CELL_FILE_CELLS]));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims_file));
    x = button_x(this->index);
    cell = cell_create_data_animated(tiles, palette, cells, anims, cell_files[CELL_FILE_TILES],
                                     cell_files[CELL_FILE_PALETTE], cell_files[CELL_FILE_CELLS],
                                     anims_file, x, DIARY_BUTTON_Y);
    cell->set_depth(2);
    cell->sequence_set(DIARY_BUTTON_IDLE);
    TouchManager *touch = this->owner->touch_get();
    x = button_x(this->index);
    touch_row = touch->row_add(this, (short)(x - DIARY_TOUCH_W / 2), DIARY_TOUCH_Y, DIARY_TOUCH_W,
                               DIARY_TOUCH_H, 1);
}

/* The Yes and No texts by language (English, French, German, Italian, Spanish); the buttons
 * show the English ones. */
static const char *const s_yes_no[DIARY_BUTTON_COUNT][LANGUAGE_COUNT] = {
    /* DIARY_BUTTON_YES */ {"Yes", "Oui", "Ja", "S\xaf", "S\xbe"},
    /* DIARY_BUTTON_NO */ {"No", "Non", "Nein", "No", "No"},
};

/* Replace the button's text with the one for touch state `state`. */
void DiaryButton::build_text(int state)
{
    const char *labels[DIARY_BUTTON_COUNT];
    FontManager *manager;
    int index;
    u8 x, y, style;

    if (text != 0) {
        text->deactivate();
    }
    index = this->index;
    labels[DIARY_BUTTON_YES] = s_yes_no[DIARY_BUTTON_YES][LANGUAGE_ENGLISH];
    labels[DIARY_BUTTON_NO] = s_yes_no[DIARY_BUTTON_NO][LANGUAGE_ENGLISH];
    manager = owner->fonts_get();
    x = text_x(index, labels[index]);
    y = text_y(state);
    style = text_style(state);
    text = manager->add_text(labels[this->index], x, y, 4, 1, style);
}

bool DiaryButton::tapped_get()
{
    return tapped;
}

/* The x of button `index`. */
u8 DiaryButton::button_x(int index)
{
    return (index == DIARY_BUTTON_YES) ? DIARY_YES_X : DIARY_NO_X;
}

/* The x of a text centered on button `index`. */
u8 DiaryButton::text_x(u8 index, const char *text)
{
    return (button_x(index) - strlen(text) * (DIARY_CHAR_WIDTH / 2)) & 0xff;
}

/* The text's y, 2 px lower while pressed. */
u8 DiaryButton::text_y(int state)
{
    return (state == DIARY_BUTTON_IDLE) ? DIARY_TEXT_Y : DIARY_TEXT_Y_PRESSED;
}

/* The text's style for touch state `state`. */
u8 DiaryButton::text_style(int state)
{
    return (state == DIARY_BUTTON_IDLE) ? DIARY_TEXT_STYLE_IDLE : DIARY_TEXT_STYLE_PRESSED;
}

/* Unused: no code reads it. */
static const u32 s_unk_020cda80[] = {0x001f1f1f};
