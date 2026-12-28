/* TitleMain.hpp: the title screen's main page. */
#ifndef IOH_TITLEMAIN_HPP
#define IOH_TITLEMAIN_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct XbbTable;
struct TitleBack;
struct TitleLogo;
struct TitleScene;

/* TitleMain::state: a touch during the intro skips it to the menu; once the intro is done
 * (prompt_start), "touch the screen" blinks until a touch shows the menu; the menu goes back to
 * it after TITLE_MENU_FRAMES, touched or not; a chosen entry ends it. */
enum TitleMainState {
    TITLE_MAIN_INTRO,          /* a touch press skips the intro */
    TITLE_MAIN_INTRO_TOUCHED,  /* on its release */
    TITLE_MAIN_PROMPT,         /* "touch the screen" */
    TITLE_MAIN_PROMPT_TOUCHED, /* on the release, the menu */
    TITLE_MAIN_MENU,           /* counting its updates up to TITLE_MENU_FRAMES */
    TITLE_MAIN_CHOSEN,
};
#define TITLE_MENU_FRAMES 900 /* 30 seconds */

/* The title's main page, TITLE_PAGE_TITLE_MAIN. It owns the background with its people and menu
 * labels (TitleBack) and the logo over the scrolling sky (TitleLogo), the language's
 * Title_<lang>.bin table, and runs "touch the screen", the menu and its timeout. */
struct TitleMain : ObjectNode {
    TitleMain(TitleScene *scene);
    virtual ~TitleMain();
    virtual bool update();
    virtual void render(); /* the background */

    void logo_intro_start(); /* TitleBack's intro is done */
    void prompt_start();
    void choice_confirm(u8 choice); /* released on a TitleLabel */
    XbbTable *gfx_table_get();
    bool has_save_get();

    bool has_save;     /* title_main_save_probe: a save slot checks out */
    u8 state;          /* a TitleMainState */
    u16 menu_frames;   /* frames in TITLE_MAIN_MENU */
    TitleScene *scene; /* the title page's owner */
    TitleBack *back;
    TitleLogo *logo;
    XbbTable *gfx_table; /* over gfx */
    u8 *gfx;             /* rom/console/Title_<lang>.bin */
};
IOH_CHECK_OFFSET(TitleMain, has_save, 0x11);
IOH_CHECK_OFFSET(TitleMain, state, 0x12);
IOH_CHECK_OFFSET(TitleMain, menu_frames, 0x14);
IOH_CHECK_OFFSET(TitleMain, scene, 0x18);
IOH_CHECK_OFFSET(TitleMain, back, 0x1C);
IOH_CHECK_OFFSET(TitleMain, logo, 0x20);
IOH_CHECK_OFFSET(TitleMain, gfx_table, 0x24);
IOH_CHECK_OFFSET(TitleMain, gfx, 0x28);
IOH_CHECK_SIZE(TitleMain, 0x2C);

bool title_main_save_probe(void);

#endif
