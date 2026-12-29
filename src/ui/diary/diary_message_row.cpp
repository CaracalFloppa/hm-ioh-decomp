/* diary_message_row.cpp: the Save/Load screen's message row, DiaryMessageRow
 * (ui/diary/diary_message_row.hpp).
 */
#include "ui/diary/diary_message_row.hpp"

#include <nitro/gx/gx.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <string.h>

#include "common/message_ids.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"
#include "system/text/MessageManager.hpp"

#include "ui/diary/Diary.hpp"
#include "ui/diary/DiaryButton.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The diary_messe cell, then the label with the mode's message. */
DiaryMessageRow::DiaryMessageRow(DiaryScreen *owner)
{
    static CellFiles names = {"diary_messe.NCBR", "diary_messe.NCLR", "diary_messe.NCER",
                              "diary_messe.NANR"};
    XbbTable *gfx_table;
    const char *anims;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    NNSG2dBinaryFileHeader *cells;
    NNSG2dBinaryFileHeader *anim_data;
    char *message;

    this->owner = owner;
    gfx_table = owner->gfx_table_get();
    anims = names.anims;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.tiles));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.palette));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(names.cells));
    anim_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anims));
    cell = cell_create_data_animated(tiles, palette, cells, anim_data, names.tiles, names.palette,
                                     names.cells, anims, 136, 16);
    cell->set_depth(2);
    cell->sequence_set(0);

    message = 0;
    switch (this->owner->mode_get()) {
    case DIARY_SAVE_OR_LOAD:
    case DIARY_LOAD:
        message = text_load(MSG_DIARY_SELECT_GAME_TO_LOAD);
        break;
    case DIARY_NEW_GAME_FILE:
        message = text_load(MSG_DIARY_WHICH_FILE);
        break;
    }
    text = this->owner->fonts_get()->add_text(message, text_x(message), 7, 4, 1, FONT_WINDOW);
    delete[] message;
}

DiaryMessageRow::~DiaryMessageRow()
{
    Cell::release(cell, 1);
    text->deactivate();
}

bool DiaryMessageRow::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

char *DiaryMessageRow::text_load(DiaryMessageId id)
{
    return MessageManager::instance()->diary_text_load(MSG_BANK_DIARY, id);
}

/* The x that centers `text` on the screen. */
u8 DiaryMessageRow::text_x(const char *text)
{
    return GX_LCD_SIZE_X / 2 - strlen(text) * (DIARY_CHAR_WIDTH / 2);
}
