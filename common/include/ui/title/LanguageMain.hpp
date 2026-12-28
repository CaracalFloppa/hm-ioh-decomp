/* LanguageMain.hpp: LanguageMain (LanguageMain.cpp), the title's language-select page. */
#ifndef IOH_LANGUAGE_MAIN_HPP
#define IOH_LANGUAGE_MAIN_HPP

#include "common/language.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

struct LanguageWindow;
struct XbbTable;
struct LanguageBack;

/* LanguageMain::state. */
enum LanguageMainState {
    LANGUAGE_MAIN_SELECTING,
    LANGUAGE_MAIN_CLOSING, /* a language was confirmed: the fade out, then the next page */
};

/* The title's language-select page, an ObjectNode that keeps ObjectNode's vblank. Allocated from a
 * title pool by TitlePageLoader::page_build (`new (pool) LanguageMain`). Builds the Title_Lan.bin
 * XBB table, the background and the five LanguageWindows; a label's release opens its window
 * (select), and a yes commits the language and moves to the title's main page. */
struct LanguageMain : ObjectNode {
    LanguageMain();
    virtual ~LanguageMain();
    virtual bool update();
    virtual void render();
    void select(int language); /* open that language's window */
    XbbTable *gfx_table_get();

    u8 state;            /* a LanguageMainState */
    XbbTable *gfx_table; /* Title_Lan.bin */
    u8 *gfx;             /* the file (new[] of its length) */
    LanguageBack *back;
    LanguageWindow *active_window;
    LanguageWindow *windows[LANGUAGE_COUNT];
};

IOH_CHECK_SIZE(LanguageMain, 0x38);
IOH_CHECK_OFFSET(LanguageMain, state, 0x11);
IOH_CHECK_OFFSET(LanguageMain, gfx_table, 0x14);
IOH_CHECK_OFFSET(LanguageMain, gfx, 0x18);
IOH_CHECK_OFFSET(LanguageMain, back, 0x1C);
IOH_CHECK_OFFSET(LanguageMain, active_window, 0x20);
IOH_CHECK_OFFSET(LanguageMain, windows, 0x24);

#endif
