/* diary_message_row.hpp: the Save/Load screen's message row. */
#ifndef IOH_DIARY_MESSAGE_ROW_HPP
#define IOH_DIARY_MESSAGE_ROW_HPP

#include "common/message_ids.hpp"
#include "common/types.h"

struct Cell;
struct FontNode;
struct DiaryScreen;

/* The message row of the Save/Load screen: a picture with the mode's message on it
 * (MSG_DIARY_WHICH_FILE for a new game's file, else MSG_DIARY_SELECT_GAME_TO_LOAD). */
struct DiaryMessageRow {
    DiaryMessageRow(DiaryScreen *owner);
    virtual ~DiaryMessageRow();
    bool update();                             /* the cell into WidgetList; returns 1 */
    static char *text_load(DiaryMessageId id); /* copied to the heap */
    static u8 text_x(const char *text);        /* the x that centers `text` on the screen */

    DiaryScreen *owner;
    FontNode *text;
    Cell *cell; /* the row's picture (diary_messe) */
};

IOH_CHECK_OFFSET(DiaryMessageRow, owner, 0x04);
IOH_CHECK_OFFSET(DiaryMessageRow, text, 0x08);
IOH_CHECK_OFFSET(DiaryMessageRow, cell, 0x0C);
IOH_CHECK_SIZE(DiaryMessageRow, 0x10);

#endif
