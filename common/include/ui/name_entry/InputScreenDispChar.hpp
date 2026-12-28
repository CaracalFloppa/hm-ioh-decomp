/* InputScreenDispChar.hpp: one character cell of the name entry screen's display row. */
#ifndef IOH_INPUTSCREENDISPCHAR_HPP
#define IOH_INPUTSCREENDISPCHAR_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/menu_widget.hpp"

struct InputScreenDisp;
struct Cell;

/* InputScreenDispChar::text_state, in order (copy_state copies the states below
 * INPUT_CHAR_GLYPH). */
enum InputCharState {
    INPUT_CHAR_EMPTY,
    INPUT_CHAR_BLANK, /* set_text with a blank character */
    INPUT_CHAR_GLYPH, /* the glyph billboard is built */
};

/* One character/name cell of the InputScreen display row: a MenuWidget whose press() is called
 * every frame the touch is inside. The display row builds `count` of them with new[]
 * (InputScreenDispChar::array_create). */
struct InputScreenDispChar : MenuWidget {
    InputScreenDispChar(); /* the row's new[] */
    virtual ~InputScreenDispChar();
    virtual bool update(); /* put the cursor cell on the widget list */
    virtual void render(); /* submit the glyph billboard */
    virtual void press();  /* select this cell in the row */
    void init(struct InputScreenDisp *display, int index);
    void copy_state(InputScreenDispChar *other);
    void set_selected(int selected);
    void set_text(char *character, int key_mode, int key_index);
    void pos_set(u8 x, u8 y); /* screen_x, screen_y */
    bool is_empty();          /* INPUT_CHAR_EMPTY */
    bool has_text();          /* INPUT_CHAR_GLYPH */
    void clear_if_filled();   /* clear() unless empty */
    void clear();             /* release the glyph, blank */
    char *text_get();         /* text, or null when empty */

    /* The display row's cells (new[] of the row's count). */
    static InputScreenDispChar *array_create(InputScreenDisp *display);

    u8 index;    /* position in the display array */
    u8 screen_x; /* pixel x of the cell and its touch rect */
    u8 screen_y;
    u8 key_mode;                     /* the keyboard mode the character was typed in (0xFF none) */
    u8 key_index;                    /* the key it was typed with, 0..59 (0xFF none) */
    u8 unk_13;                       /* 0 in the ctor */
    u8 selected;                     /* the cursor cell's sequence: 0 normal, 1 selected */
    u8 text_state;                   /* an InputCharState */
    char text[6];                    /* the character, as the font reads it */
    struct InputScreenDisp *display; /* the row it belongs to */
    CellSprite glyph;                /* the character's picture */
    Cell *cursor_cell;               /* the cell's cursor; its sequence is `selected` */
};

IOH_CHECK_OFFSET(InputScreenDispChar, index, 0x0E);
IOH_CHECK_OFFSET(InputScreenDispChar, screen_x, 0x0F);
IOH_CHECK_OFFSET(InputScreenDispChar, selected, 0x14);
IOH_CHECK_OFFSET(InputScreenDispChar, text_state, 0x15);
IOH_CHECK_OFFSET(InputScreenDispChar, text, 0x16);
IOH_CHECK_OFFSET(InputScreenDispChar, display, 0x1C);
IOH_CHECK_OFFSET(InputScreenDispChar, glyph, 0x20);
IOH_CHECK_OFFSET(InputScreenDispChar, cursor_cell, 0xB4);
IOH_CHECK_SIZE(InputScreenDispChar, 0xB8);

#endif
