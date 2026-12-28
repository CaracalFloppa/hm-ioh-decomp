/* shisan_cursor.hpp: the cursor of the assets book lists. */
#ifndef IOH_SHISAN_CURSOR_HPP
#define IOH_SHISAN_CURSOR_HPP

#include "common/types.h"

struct Cell;
struct XbbTable;

/* Which assets book list a cursor is for (ShisanCursor's constructor: its cell's files). */
enum ShisanCursorKind {
    SHISAN_CURSOR_ANIMALS,
    SHISAN_CURSOR_COOKING,
    SHISAN_CURSOR_FISH,
    SHISAN_CURSOR_INHABITANTS,
    SHISAN_CURSOR_SHIPPING,
};

/* The assets book lists' cursor: the animated cell drawn over the selected row. Each list (for
 * shipping, its menu) makes one for its kind and hands it to the row under the cursor, which moves
 * it to its own y and draws it. The game's files call these pictures both *_choice and *_cursor
 * (zouchiku_cursor). */
struct ShisanCursor {
    ShisanCursor(int kind, XbbTable *gfx_table); /* a ShisanCursorKind */
    virtual ~ShisanCursor();
    bool draw();                     /* queue the cell on the widget list */
    void y_set(short y);             /* the row's y plus the kind's offset */
    void sequence_set(u16 sequence); /* the cell's animation sequence */

    u8 y_offset; /* the cell's y within the row */
    Cell *cell;  /* the frame around the row */
};

IOH_CHECK_OFFSET(ShisanCursor, y_offset, 0x04);
IOH_CHECK_OFFSET(ShisanCursor, cell, 0x08);
IOH_CHECK_SIZE(ShisanCursor, 0x0C);

#endif
