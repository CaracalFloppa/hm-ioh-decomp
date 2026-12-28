/* ConsoleArrow.hpp: a trunk's page-skip arrow. */
#ifndef IOH_CONSOLEARROW_HPP
#define IOH_CONSOLEARROW_HPP

#include "common/types.h"

#include "system/input/TouchManager.hpp"
#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"

struct Cell;
struct TouchManager;
struct TouchManagerRow;

/* ConsoleArrow::direction, and the direction ConsoleTrunk::turn takes. */
enum ConsoleArrowDirection {
    CONSOLE_ARROW_NEXT,     /* to the next page */
    CONSOLE_ARROW_PREVIOUS, /* to the previous one */
    CONSOLE_ARROW_COUNT     /* a trunk's arrows */
};

/* The arrow's animation sequences (page_skip; Cell::sequence_set): the next-page arrow, then the
 * previous-page one, each followed by its pressed look. */
enum ConsoleArrowSequence {
    CONSOLE_ARROW_SEQ_NEXT,
    CONSOLE_ARROW_SEQ_NEXT_PRESSED,
    CONSOLE_ARROW_SEQ_PREVIOUS,
    CONSOLE_ARROW_SEQ_PREVIOUS_PRESSED,
};

/* Where a trunk puts its arrows. */
struct ConsoleArrowPlace {
    s32 z;
    u16 key;
    u8 y;
};
IOH_CHECK_SIZE(ConsoleArrowPlace, 0x08);

/* ConsoleArrow: a trunk's page-skip arrow, a MenuWidget. A trunk owns two (array_create):
 * direction 0 turns to the next page, 1 to the previous one, through the trunk's turn(). */
struct ConsoleArrow : MenuWidget {
    ConsoleArrow();
    virtual ~ConsoleArrow();
    virtual bool update();
    static ConsoleArrow *array_create(ConsoleTrunk *trunk, const ConsoleArrowPlace *place,
                                      TouchManager *touch);
    void init(ConsoleTrunk *trunk, int direction, const ConsoleArrowPlace *place,
              TouchManager *touch);
    virtual void press();
    void hold_turn(); /* DragBlock::arrow_update */
    static int arrow_x(int direction);

    s32 z;   /* set_depth */
    u16 key; /* touch row key */
    u8 y;    /* pixels; the cell sits 8 below */
    u8 unk_17;
    u8 pressed_frames; /* frames of the pressed look left */
    u8 direction;      /* a ConsoleArrowDirection */
    ConsoleTrunk *trunk;
    TouchManagerRow *touch_row; /* TouchManager::row_add */
    Cell *cell;                 /* cell_create_files */
};

IOH_CHECK_OFFSET(ConsoleArrow, z, 0x10);
IOH_CHECK_OFFSET(ConsoleArrow, key, 0x14);
IOH_CHECK_OFFSET(ConsoleArrow, y, 0x16);
IOH_CHECK_OFFSET(ConsoleArrow, pressed_frames, 0x18);
IOH_CHECK_OFFSET(ConsoleArrow, direction, 0x19);
IOH_CHECK_OFFSET(ConsoleArrow, trunk, 0x1C);
IOH_CHECK_OFFSET(ConsoleArrow, touch_row, 0x20);
IOH_CHECK_OFFSET(ConsoleArrow, cell, 0x24);
IOH_CHECK_SIZE(ConsoleArrow, 0x28);

#endif
