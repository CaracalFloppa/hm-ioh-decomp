/* TitleLabel.cpp: the title's three menu labels, New Game, Continue and Wi-Fi.
 */
#include "ui/title/TitleLabel.hpp"

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

#include "ui/title/TitleBack.hpp"
#include "ui/title/TitleMain.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor (the label array's element constructor). */
TitleLabel::TitleLabel()
{
    pressed = 0;
    icon = 0;
}

TitleLabel::~TitleLabel()
{
    if (icon != 0)
        Cell::release(icon, 1);
}

/* Pressed, with SEQ_TOUCH. */
void TitleLabel::press()
{
    if (!press_gate())
        return;
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    pressed = true;
}

/* The touch moved off the label. */
void TitleLabel::outside()
{
    pressed = false;
}

/* Released on the label: choose it. */
void TitleLabel::not_touching()
{
    if (!pressed)
        return;
    pressed = false;
    back->main_get()->choice_confirm(choice);
}

/* Draw the label (normal or pressed) and the Wi-Fi icon; `input_enabled` also runs the touch
 * handling. Continue draws nothing without a save. */
bool TitleLabel::submit(int input_enabled)
{
    WidgetList *list;

    if (!has_save && choice == TITLE_CHOICE_CONTINUE)
        return true;
    if (input_enabled != 0)
        MenuWidget::update();
    list = WidgetList::instance();
    list->add(!pressed ? cells[0] : cells[1]);
    if (icon != 0)
        list->add(icon);
    return true;
}

/* The three labels (TitleBack's constructor). */
TitleLabel *TitleLabel::array_create(TitleBack *back)
{
    bool has_save;
    u8 i;
    TitleLabel *labels = new ("TitleLabel.cpp(174)") TitleLabel[TITLE_CHOICE_COUNT];

    has_save = back->has_save_get();
    for (i = 0; i < TITLE_CHOICE_COUNT; i++)
        labels[i].init(back, i, has_save);
    return labels;
}

/* Set up `choice`'s label: its cells from TitleBack, the Wi-Fi icon, and the touch
 * rectangle; without a save New Game and Wi-Fi close up over Continue. */
void TitleLabel::init(TitleBack *back, u8 choice, bool has_save)
{
    static CellFiles icon_files = {
        "communication_icon.NCBR",
        "communication_icon.NCLR",
        "communication_icon.NCER",
        "communication_icon.NANR",
    };
    u8 i;
    int j;
    XbbTable *gfx_table;

    this->back = back;
    this->choice = choice;
    this->has_save = has_save;
    if (!this->has_save && this->choice == TITLE_CHOICE_CONTINUE)
        return;
    for (i = 0; i < ARRAY_COUNT(cells); i++) {
        cells[i] = this->back->label_cell_get(this->choice, i);
        cells[i]->alpha = TITLE_LABEL_ALPHA;
    }
    if (choice == TITLE_CHOICE_WIFI) {
        gfx_table = this->back->gfx_table_get();
        icon = cell_create_data_animated(
            gfx_table->data_by_name(icon_files.tiles), gfx_table->data_by_name(icon_files.palette),
            gfx_table->data_by_name(icon_files.cells), gfx_table->data_by_name(icon_files.anims),
            icon_files.tiles, icon_files.palette, icon_files.cells, icon_files.anims, 128, 96);
        icon->set_depth(25);
        icon->sequence_set(1);
    }
    if (!this->has_save) {
        switch (this->choice) {
        case TITLE_CHOICE_NEW_GAME:
            for (j = 0; j < ARRAY_COUNT(cells); j++)
                cells[j]->y = ((cells[j]->y >> FX32_SHIFT) + 20) << FX32_SHIFT;
            rect_set(4, 52, 248, 32);
            break;
        case TITLE_CHOICE_WIFI:
            icon->set_position(228, 116);
            for (j = 0; j < ARRAY_COUNT(cells); j++)
                cells[j]->y = ((cells[j]->y >> FX32_SHIFT) - 20) << FX32_SHIFT;
            rect_set(4, this->choice * 48 + 12, 248, 32);
            break;
        }
    } else {
        rect_set(4, this->choice * 48 + 32, 248, 32);
        if (icon != 0)
            icon->set_position(228, 136);
    }
}

/* No longer pressed (TitleBack, when the menu times out). */
void TitleLabel::pressed_clear()
{
    pressed = false;
}
