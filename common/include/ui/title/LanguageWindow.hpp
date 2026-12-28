/* LanguageWindow.hpp: LanguageWindow (LanguageWindow.cpp), one language confirmation window. */
#ifndef IOH_LANGUAGE_WINDOW_HPP
#define IOH_LANGUAGE_WINDOW_HPP

#include "common/types.h"

#include "system/sprite/cell_files.hpp"

struct Cell;
struct LanguageButton;
struct XbbTable;
struct TouchManager;

/* LanguageWindow::state: the answer (update and answer_check return it). */
enum LanguageWindowState {
    LANGUAGE_WINDOW_OPEN,
    LANGUAGE_WINDOW_YES,
    LANGUAGE_WINDOW_NO,
};

/* One language confirmation window.
 *
 * A plain heap object (new LanguageWindow(table, language) in LanguageMain's constructor). Copies
 * the per-language title_bottom_win_{Eng,Fre,Ger,Ita,Spa}.{NCBR,NCER,NANR} tiles and the shared
 * title_bottom_win.NCLR palette (new[]), builds its cell and a TouchManager and owns its two
 * LanguageButtons. */
struct LanguageWindow {
    LanguageWindow(XbbTable *gfx_table, int language);
    virtual ~LanguageWindow();
    void release();
    void open();  /* reopen (LANGUAGE_WINDOW_OPEN, rows enabled) */
    int update(); /* -1, or the state (answer_check) */
    int answer_check();
    void choose(int answer); /* a button's answer (a LanguageAnswer) */
    XbbTable *gfx_table_get();
    TouchManager *touch_get();
    u8 *palette_get();

    u8 state;     /* a LanguageWindowState */
    int language; /* a Language */
    XbbTable *gfx_table;
    LanguageButton *buttons; /* the pair, yes and no */
    TouchManager *touch;
    Cell *cell;
    u8 *cell_files[CELL_TILE_FILE_KIND_COUNT]; /* .NCBR, .NCER, .NANR copies */
    u8 *palette;                               /* .NCLR copy */
    u8 unk_2C[0xC];                            /* not written */
    void (LanguageWindow::*callback)();        /* set to null by the constructor, never called */
};

IOH_CHECK_SIZE(LanguageWindow, 0x40);
IOH_CHECK_OFFSET(LanguageWindow, state, 0x04);
IOH_CHECK_OFFSET(LanguageWindow, language, 0x08);
IOH_CHECK_OFFSET(LanguageWindow, gfx_table, 0x0C);
IOH_CHECK_OFFSET(LanguageWindow, buttons, 0x10);
IOH_CHECK_OFFSET(LanguageWindow, touch, 0x14);
IOH_CHECK_OFFSET(LanguageWindow, cell, 0x18);
IOH_CHECK_OFFSET(LanguageWindow, cell_files, 0x1C);
IOH_CHECK_OFFSET(LanguageWindow, palette, 0x28);
IOH_CHECK_OFFSET(LanguageWindow, callback, 0x38);

#endif
