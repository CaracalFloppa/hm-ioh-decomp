/* DiaryLabel.cpp: the save/load screen's slot labels. Each label is a DiaryLabel
 * (ui/diary/DiaryLabel.hpp), a MenuWidget. */
#include "ui/diary/DiaryLabel.hpp"

#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/save/save_data.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/text_tables.hpp"

#include "ui/diary/Diary.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor (the pair's new[]). */
DiaryLabel::DiaryLabel()
{
    clear();
}

/* Constructor of the single label: slot `index`'s record; shows the slot's
 * summary when it has one. */
DiaryLabel::DiaryLabel(DiaryScreen *owner, int index, SaveSlotRecord *record)
{
    clear();
    build(owner, index, DIARY_LABEL_SINGLE, record);
    if (is_saved()) {
        this->owner->sub_diary_get()->draw(this->index, &this->record->summary);
    }
}

void DiaryLabel::clear()
{
    int i;

    for (i = 0; i < DIARY_TEXT_COUNT; i++) {
        texts[i] = 0;
    }
    player_cell = 0;
    cursor_cell = 0;
    row_cell = 0;
    chosen = 0;
    record = 0;
}

DiaryLabel::~DiaryLabel()
{
    int i;

    Cell::release(row_cell, 1);
    if (player_cell != 0) {
        Cell::release(player_cell, 1);
    }
    for (i = 0; i < DIARY_TEXT_COUNT; i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
        }
    }
    touch_row->deactivate();
}

/* Queue the cells. */
bool DiaryLabel::update()
{
    WidgetList *list = WidgetList::instance();

    list->add(row_cell);
    if (player_cell != 0) {
        list->add(player_cell);
    }
    if (cursor_cell != 0) {
        list->add(cursor_cell);
    }
    return true;
}

/* Pressed (pair labels only): the first press takes the screen's cursor and shows the slot's
 * summary; a press with the cursor confirms the slot, or gives the warning sound when loading
 * needs a record it does not have. */
void DiaryLabel::press()
{
    if (style == DIARY_LABEL_SINGLE) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    if (cursor_cell == 0) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        cursor_cell = owner->cursor_take(this);
        cursor_cell->set_position(128, cell_y(index, style) + 32);
        SubDiary *sub_diary = owner->sub_diary_get();
        if (is_saved()) {
            sub_diary->draw(index, &record->summary);
            return;
        }
        sub_diary->clear();
        return;
    }
    switch (owner->mode_get()) {
    case DIARY_SAVE_OR_LOAD:
    case DIARY_LOAD:
        if (!is_saved()) {
            sound_play(SEQ_WARNING, SOUND_VOICE_SE);
            return;
        }
        break;
    case DIARY_NEW_GAME_FILE:
    default:
        break;
    }
    sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
    chosen = 1;
}

/* The two slots' labels. */
DiaryLabel *DiaryLabel::array_create(DiaryScreen *owner, SaveSlotRecord **records)
{
    int i;
    DiaryLabel *labels = new ("DiaryLabel.cpp(253)") DiaryLabel[SAVE_SLOT_COUNT];
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        labels[i].build(owner, i, DIARY_LABEL_PAIR, records[i]);
    }
    return labels;
}

/* The row cell's files: tiles, palette, cells, animations. */
static CellFiles s_row_cells = {"diary_01.NCBR", "diary_01.NCLR", "diary_01.NCER", "diary_01.NANR"};

/* Bind the label to the screen as row `index` in layout `style`: its touch row, its row
 * cell, then the record's text (an empty slot's message, or the record). */
void DiaryLabel::build(DiaryScreen *owner, int index, DiaryLabelStyle style, SaveSlotRecord *record)
{
    char text[24];

    this->index = index;
    this->style = style;
    this->owner = owner;
    SaveSlotRecord *slot = this->record = record;
    short y = cell_y(this->index, this->style);
    touch_row = this->owner->touch_get()->row_add(this, 24, y, 208, 64, 1);
    XbbTable *gfx_table = this->owner->gfx_table_get();
    const char *anim_name = s_row_cells.anims;
    NNSG2dBinaryFileHeader *chr_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_row_cells.tiles));
    NNSG2dBinaryFileHeader *pltt_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_row_cells.palette));
    NNSG2dBinaryFileHeader *cell_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_row_cells.cells));
    NNSG2dBinaryFileHeader *anim_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(anim_name));
    row_cell =
        cell_create_data_animated(chr_data, pltt_data, cell_data, anim_data, s_row_cells.tiles,
                                  s_row_cells.palette, s_row_cells.cells, anim_name, 24, y);
    row_cell->set_depth(2);
    row_cell->sequence_set((u16)row_sequence(index, is_saved()));
    switch (slot->status) {
    case SAVE_SLOT_EMPTY:
        MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_NO_SAVED_DATA, text,
                                              sizeof(text));
        texts[DIARY_TEXT_MESSAGE] =
            this->owner->fonts_get()->add_text(text, 66, y + 22, 4, 1, FONT_MENU_YELLOW);
        break;
    case SAVE_SLOT_CORRUPTED:
        /* BUG: diary_text_load returns a copy that its caller has to delete, and add_text makes one
         * of its own. The first is never freed: each time a damaged file's row is built, a few
         * bytes of heap are gone until the game restarts. */
        texts[DIARY_TEXT_MESSAGE] = this->owner->fonts_get()->add_text(
            MessageManager::instance()->diary_text_load(MSG_BANK_LABELS, MSG_LABEL_DATA_CORRUPTED),
            66, y + 22, 4, 1, FONT_MENU_YELLOW);
        break;
    case SAVE_SLOT_SAVED:
        build_record();
        break;
    }
}

/* The record's texts (player and ranch names, the ranch suffix, the date) and the player cell (the
 * boy or the girl, by player_is_girl). */
void DiaryLabel::build_record()
{
    /* The ranch-name suffix by language (English, French, German, Italian, Spanish); the labels
     * show the English one. */
    static const char *s_ranch_suffix[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ " Ranch",
        /* LANGUAGE_FRENCH */ "Ferme ",
        /* LANGUAGE_GERMAN */ " Ranch",
        /* LANGUAGE_ITALIAN */ "Ranch ",
        /* LANGUAGE_SPANISH */ "Granja ",
    };

    SaveSlotRecord *record = this->record;
    FontManager *fonts = owner->fonts_get();
    int y = cell_y(index, style);
    int len;

    texts[DIARY_TEXT_PLAYER_NAME] =
        fonts->add_text(record->player_name, 72, y + 24, 4, 1, FONT_MENU_YELLOW);
    texts[DIARY_TEXT_RANCH_NAME] =
        fonts->add_text(record->ranch_name, 72, (y + 40) & 0xff, 4, 1, FONT_MENU_YELLOW);
    len = strlen(record->ranch_name);
    texts[DIARY_TEXT_RANCH_SUFFIX] =
        fonts->add_text(s_ranch_suffix[LANGUAGE_ENGLISH], (len * 8 + 72) & 0xff, (y + 40) & 0xff, 4,
                        1, FONT_MENU_YELLOW);
    {
        unsigned int count = record->year + 1;

        if (count >= 255) {
            count = 255;
        }
        texts[DIARY_TEXT_YEAR] = fonts->add_number(count, 112, y + 8, 4, 1, FONT_MENU_YELLOW);
    }
    /* The day stands two letters after the season's name, which starts at x 128. */
    s8 day_x = 8;
    texts[DIARY_TEXT_SEASON] =
        fonts->add_text(season_name_table[record->season], 128, y + 8, 4, 1, FONT_MENU_YELLOW);
    len = strlen(season_name_table[record->season]);
    day_x += (len + 2) * 8;
    texts[DIARY_TEXT_DAY] =
        fonts->add_number(record->day + 1, (day_x + 120) & 0xff, y + 8, 4, 1, FONT_MENU_YELLOW);
    {
        /* The player cell's files: tiles, palette, cells, animations. */
        static CellFiles s_chara_cells = {"diary_chara.NCBR", "diary_chara.NCLR",
                                          "diary_chara.NCER", "diary_chara.NANR"};
        XbbTable *gfx_table = owner->gfx_table_get();
        const char *anims_name = s_chara_cells.anims;

        player_cell = cell_create_data_animated(
            gfx_table->data_by_name(s_chara_cells.tiles),
            gfx_table->data_by_name(s_chara_cells.palette),
            gfx_table->data_by_name(s_chara_cells.cells), gfx_table->data_by_name(anims_name),
            s_chara_cells.tiles, s_chara_cells.palette, s_chara_cells.cells, anims_name, 48,
            (short)(y + 36));
        player_cell->set_depth(4);
        player_cell->sequence_set(record->player_is_girl);
    }
}

/* After a save: show the live game's date on the label, and its summary. */
void DiaryLabel::refresh_date()
{
    GameDate today;
    GameDate date;
    FontManager *fonts;
    int y;
    unsigned int year;
    int len;
    int i;

    for (i = 0; i < DIARY_DATE_TEXTS; i++) {
        texts[i]->deactivate();
    }
    game_date_get(&date);
    today = date;
    fonts = owner->fonts_get();
    y = cell_y(index, style);
    year = today.year + 1;
    if (year >= 255) {
        year = 255;
    }
    texts[DIARY_TEXT_YEAR] = fonts->add_number(year, 112, y + 8, 4, 1, FONT_MENU_YELLOW);
    s8 day_x = 8;
    texts[DIARY_TEXT_SEASON] =
        fonts->add_text(season_name_table[today.season], 128, y + 8, 4, 1, FONT_MENU_YELLOW);
    len = strlen(season_name_table[today.season]);
    day_x += (len + 2) * 8;
    texts[DIARY_TEXT_DAY] =
        fonts->add_number(today.day + 1, (day_x + 120) & 0xff, y + 8, 4, 1, FONT_MENU_YELLOW);
    owner->sub_diary_get()->draw_live_save();
}

/* Whether a slot record is sane: status 0 or 1, names of at most 12 characters,
 * season 0..3, day 0..29. */
bool DiaryLabel::slot_record_is_valid(SaveSlotRecord *record)
{
    if (record->status > SAVE_SLOT_SAVED) {
        return false;
    }
    if (strlen(record->player_name) > SAVE_NAME_SIZE - 1) {
        return false;
    }
    if (strlen(record->ranch_name) > SAVE_NAME_SIZE - 1) {
        return false;
    }
    if (record->season < 0 || record->season > SEASON_WINTER) {
        return false;
    }
    if (record->day < 0 || record->day >= SEASON_DAY_COUNT) {
        return false;
    }
    return true;
}

bool DiaryLabel::chosen_get()
{
    return chosen;
}

bool DiaryLabel::is_saved()
{
    return record->status == SAVE_SLOT_SAVED;
}

void DiaryLabel::clear_cursor()
{
    cursor_cell = 0;
}

/* The row cell's sequences: two per row, the second for a record (row_sequence). */
#define DIARY_ROW_COLORS 2

/* The row cell's sequence: DIARY_ROW_COLORS per row, the second for a record. */
int DiaryLabel::row_sequence(int index, bool saved)
{
    index = index * DIARY_ROW_COLORS;
    if (saved) {
        index = index + 1;
    }
    return index;
}

/* The row's y: in the middle for the single label, one above the other for the pair. */
int DiaryLabel::cell_y(int index, int style)
{
    if (style == DIARY_LABEL_SINGLE) {
        return 72;
    }
    return index == 0 ? 36 : 104;
}
