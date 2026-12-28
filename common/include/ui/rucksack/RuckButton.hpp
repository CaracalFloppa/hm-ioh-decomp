/* RuckButton.hpp: RuckButton, one of the rucksack console's two side buttons. */
#ifndef IOH_RUCKBUTTON_HPP
#define IOH_RUCKBUTTON_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ConsoleBase;
struct ItemCell;

/* RuckButton::index: the buttons from the top (Ruck::button_drop's `button`). */
enum RuckButtonKind {
    RUCK_BUTTON_EAT,     /* button_eat: eat or drink (Ruck::eat_drop) */
    RUCK_BUTTON_DISCARD, /* button_dustbox: throw away (Ruck::discard_drop) */
    RUCK_BUTTON_COUNT,
};

/* RuckButton's cell's animation sequences (Cell::sequence_set). */
enum RuckButtonSequence {
    RUCK_BUTTON_SEQ_IDLE,
    RUCK_BUTTON_SEQ_PRESSED, /* pressed, or a dragged item over it */
};

/* The column's y (RuckButton::button_y): the first button's, and the step to the next. */
#define RUCK_BUTTON_FIRST_Y 106
#define RUCK_BUTTON_SPACING 33

/* A side button: a touch widget (MenuWidget, ui/menu_widget.hpp). The console builds both with
 * array_create() and frees them with `delete[]`. */
struct RuckButton : MenuWidget {
    RuckButton();
    virtual ~RuckButton();
    virtual bool update(); /* draw the cell */
    virtual void press();
    virtual void outside();
    virtual void not_touching();

    static u8 button_y(u8 index);
    static RuckButton *array_create(ConsoleBase *ruck); /* both buttons */
    void init(ConsoleBase *ruck, int index);
    bool drop(ItemCell *cell); /* a cell dropped on the button */
    void drag_over();          /* a drag over the button */
    void enabled_set(int enabled);

    bool touched;      /* pressed this frame (cleared by update) */
    u8 enabled;        /* enabled_set */
    u8 pressed;        /* pressed and not yet released */
    u8 index;          /* a RuckButtonKind */
    ConsoleBase *ruck; /* the rucksack console */
    Cell *cell;
};
IOH_CHECK_OFFSET(RuckButton, touched, 0x0E);
IOH_CHECK_OFFSET(RuckButton, enabled, 0x0F);
IOH_CHECK_OFFSET(RuckButton, pressed, 0x10);
IOH_CHECK_OFFSET(RuckButton, index, 0x11);
IOH_CHECK_OFFSET(RuckButton, ruck, 0x14);
IOH_CHECK_OFFSET(RuckButton, cell, 0x18);
IOH_CHECK_SIZE(RuckButton, 0x1C);

#endif
