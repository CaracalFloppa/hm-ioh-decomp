/* DiaryLabel.hpp: the save/load screen's slot labels. */
#ifndef IOH_DIARYLABEL_HPP
#define IOH_DIARYLABEL_HPP

#include "common/types.h"

#include "system/save/save_data.hpp"
#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"

struct DiaryScreen;

struct FontNode;
struct TouchManagerRow;

/* DiaryLabel::texts: the record's date (year, season, day), the empty or corrupted slot's message,
 * the names. */
enum DiaryLabelText {
    DIARY_TEXT_YEAR,
    DIARY_TEXT_SEASON,
    DIARY_TEXT_DAY,
    DIARY_TEXT_MESSAGE,
    DIARY_TEXT_PLAYER_NAME,
    DIARY_TEXT_RANCH_NAME,
    DIARY_TEXT_RANCH_SUFFIX,
    DIARY_TEXT_COUNT
};
#define DIARY_DATE_TEXTS (DIARY_TEXT_DAY + 1) /* the date's three texts come first */

/* DiaryLabel::style: the chosen slot's label over the Yes/No buttons, or the pair of slot rows. */
enum DiaryLabelStyle { DIARY_LABEL_SINGLE, DIARY_LABEL_PAIR };

/* One diary slot label: a MenuWidget that shows one save slot's record (its date, the player's
 * and the ranch's names, the player's picture). The pair lists both slots; the single label
 * shows the chosen one. Pressing a pair label takes the screen's cursor cell and shows the
 * slot's summary; pressing it again confirms it (chosen). */
struct DiaryLabel : MenuWidget {
    DiaryLabel(); /* the pair's new[] */
    DiaryLabel(struct DiaryScreen *owner, int index, SaveSlotRecord *record);
    void clear();
    virtual ~DiaryLabel();
    virtual bool update(); /* queue the cells, return true */
    virtual void press();
    void build(struct DiaryScreen *owner, int index, DiaryLabelStyle style, SaveSlotRecord *record);
    void build_record();
    void refresh_date(); /* the live game's date */
    bool chosen_get();
    bool is_saved(); /* the slot holds a game (SAVE_SLOT_SAVED) */
    void clear_cursor();
    static DiaryLabel *array_create(struct DiaryScreen *owner, SaveSlotRecord **records);
    static bool slot_record_is_valid(SaveSlotRecord *record);
    static int row_sequence(int index, bool saved);
    static int cell_y(int index, int style);

    s8 index;    /* row 0 or 1 */
    bool chosen; /* set when a press confirms the slot */
    u8 style;    /* a DiaryLabelStyle */
    struct DiaryScreen *owner;
    SaveSlotRecord *record;
    Cell *row_cell;    /* the row's picture (diary_01) */
    Cell *player_cell; /* the boy or the girl (diary_chara) */
    Cell *cursor_cell; /* DiaryScreen's cursor while this label has it, else 0 */
    FontNode *texts[DIARY_TEXT_COUNT];
    struct TouchManagerRow *touch_row;
};
IOH_CHECK_OFFSET(DiaryLabel, index, 0x0E);
IOH_CHECK_OFFSET(DiaryLabel, chosen, 0x0F);
IOH_CHECK_OFFSET(DiaryLabel, style, 0x10);
IOH_CHECK_OFFSET(DiaryLabel, owner, 0x14);
IOH_CHECK_OFFSET(DiaryLabel, record, 0x18);
IOH_CHECK_OFFSET(DiaryLabel, row_cell, 0x1C);
IOH_CHECK_OFFSET(DiaryLabel, player_cell, 0x20);
IOH_CHECK_OFFSET(DiaryLabel, cursor_cell, 0x24);
IOH_CHECK_OFFSET(DiaryLabel, texts, 0x28);
IOH_CHECK_OFFSET(DiaryLabel, touch_row, 0x44);
IOH_CHECK_SIZE(DiaryLabel, 0x48);

#endif
