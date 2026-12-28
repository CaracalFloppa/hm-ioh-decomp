/* InputScreenDisp.hpp: the name entry screen's display row. */
#ifndef IOH_INPUTSCREENDISP_HPP
#define IOH_INPUTSCREENDISP_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

struct InputScreen;
struct InputScreenDispChar; /* ui/name_entry/InputScreenDispChar.hpp */

/* The caption lines' y (InputScreenDisp::char_y): the first line's, and the step to the next. */
#define INPUT_DISP_FIRST_Y 10
#define INPUT_DISP_LINE_HEIGHT 18
/* The row's cells are centered in this many char_x columns (InputScreenDispChar::array_create). */
#define INPUT_DISP_ROW_COLUMNS 16

/* The InputScreen's display row (InputScreenDisp.cpp): the caption above the row, built as one
 * glyph sprite per character, and the row of `char_count` InputScreenDispChar cells with the
 * selection. */
struct InputScreenDisp {
    InputScreenDisp(InputScreen *screen); /* InputScreen's constructor */
    virtual ~InputScreenDisp();
    bool update(); /* every cell's update() */
    void render(); /* the caption's glyphs and every cell */
    bool char_insert(char *character, int key_mode,
                     int key_index); /* type into the selected cell */
    void caption_create(char *text); /* the caption's glyphs */
    void select(u8 index);
    bool delete_char();
    bool backspace();
    bool has_cell_from(u8 index);
    bool has_text_from(u8 index);
    bool confirm();
    void name_build(int count);    /* the row's name */
    int name_length();             /* up to the last non-empty cell */
    char *name_get();              /* the built name */
    void name_release();           /* free the built name */
    u8 char_x(unsigned int index); /* caption glyph x */
    u8 char_y(unsigned int row);   /* line y */
    InputScreen *screen_get();
    u8 count_get(); /* char_count */

    u8 mode;                    /* the screen's InputScreenMode */
    u8 caption_length;          /* characters of the caption */
    u8 char_count;              /* cells in the row: 6, or 14 in INPUT_MODE_TEST */
    u8 selected;                /* the selected cell */
    InputScreen *screen;        /* the owner */
    InputScreenDispChar *chars; /* InputScreenDispChar::array_create's array */
    CellSprite *caption_glyphs; /* the caption's glyphs (new[] of caption_length) */
    char *name;                 /* the row's text, built by name_build */
};

IOH_CHECK_OFFSET(InputScreenDisp, mode, 0x04);
IOH_CHECK_OFFSET(InputScreenDisp, caption_length, 0x05);
IOH_CHECK_OFFSET(InputScreenDisp, char_count, 0x06);
IOH_CHECK_OFFSET(InputScreenDisp, selected, 0x07);
IOH_CHECK_OFFSET(InputScreenDisp, screen, 0x08);
IOH_CHECK_OFFSET(InputScreenDisp, chars, 0x0C);
IOH_CHECK_OFFSET(InputScreenDisp, caption_glyphs, 0x10);
IOH_CHECK_OFFSET(InputScreenDisp, name, 0x14);
IOH_CHECK_SIZE(InputScreenDisp, 0x18);

#endif
