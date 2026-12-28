/* TitleBack.hpp: TitleBack (TitleBack.cpp), the title's background, its people and animals, and
 * the menu labels. */
#ifndef IOH_TITLEBACK_HPP
#define IOH_TITLEBACK_HPP

#include "common/types.h"

struct Cell;
struct CellSprite;
struct XbbTable;
struct TitleLabel;
struct TitleMain;
struct TitleFade;

/* The title menu's choices (TitleLabel's index, TitleScene::choice_confirm's selection):
 * TitleScene::update starts a new game, continues (GameState::continued_set) or goes to the Wi-Fi
 * setup; Continue shows only with a save, the Wi-Fi label carries the communication icon. */
enum TitleChoice {
    TITLE_CHOICE_NEW_GAME,
    TITLE_CHOICE_CONTINUE,
    TITLE_CHOICE_WIFI,
    TITLE_CHOICE_COUNT
};

/* TitleBack's pieces: the background sprites, the cells of title_zyunin_01 and title_zyunin_02
 * (zyunin, inhabitants), the title_wifi_rogo cells and the fades that bring the pieces in. */
#define TITLE_BACKGROUND_SPRITES 2
#define TITLE_INHABITANTS_01_CELLS 8
#define TITLE_INHABITANTS_02_CELLS 4
#define TITLE_CELLS 17
#define TITLE_FADES 10

/* The title_zyunin_01 cells (TitleBack::inhabitants_01_cells), one inhabitant each. */
enum TitleInhabitants01Cell {
    TITLE_INHABITANTS_01_ELLIOT,
    TITLE_INHABITANTS_01_JULIA,
    TITLE_INHABITANTS_01_VAUGHN,
    TITLE_INHABITANTS_01_CHEN,
    TITLE_INHABITANTS_01_NATALIE,
    TITLE_INHABITANTS_01_FELICIA,
    TITLE_INHABITANTS_01_CHARLIE,
    TITLE_INHABITANTS_01_TARO,
};

/* The title_zyunin_02 cells (TitleBack::inhabitants_02_cells): Eliza and, though the file is
 * the inhabitants', the two players riding a cow and the fence and the trees behind them all,
 * which show from the start (the other two fade in). */
enum TitleInhabitants02Cell {
    TITLE_INHABITANTS_02_ELIZA,
    TITLE_INHABITANTS_02_PLAYERS,
    TITLE_INHABITANTS_02_FENCE,
    TITLE_INHABITANTS_02_TREES,
};

/* The title_wifi_rogo cells (TitleBack::cells): the "touch the screen" prompt, the menu labels by
 * TitleChoice (normal, then pressed), then the shadows under the pieces that fade in (TitleFade's
 * `shadow`): the two players', the inhabitants' by TitleInhabitants01Cell, Eliza's. */
enum TitleCell {
    TITLE_CELL_TOUCH_PROMPT,
    TITLE_CELL_LABEL,                                                 /* one per TitleChoice */
    TITLE_CELL_LABEL_PRESSED = TITLE_CELL_LABEL + TITLE_CHOICE_COUNT, /* one per TitleChoice */
    TITLE_CELL_SHADOW_PLAYERS = TITLE_CELL_LABEL_PRESSED + TITLE_CHOICE_COUNT,
    TITLE_CELL_SHADOW_INHABITANTS_01, /* one per TitleInhabitants01Cell */
    TITLE_CELL_SHADOW_ELIZA = TITLE_CELL_SHADOW_INHABITANTS_01 + TITLE_INHABITANTS_01_CELLS,
};

/* TitleBack::fades in the order they start: the two players first, then four waves of two or
 * three inhabitants TITLE_FADE_STAGGER frames apart; the last fade done starts the logo's slide
 * (TitleMain::logo_intro_start). */
enum TitleFadeId {
    TITLE_FADE_PLAYERS,
    TITLE_FADE_CHEN,
    TITLE_FADE_VAUGHN,
    TITLE_FADE_NATALIE,
    TITLE_FADE_JULIA,
    TITLE_FADE_ELLIOT,
    TITLE_FADE_FELICIA,
    TITLE_FADE_CHARLIE,
    TITLE_FADE_ELIZA,
    TITLE_FADE_TARO,
};

#define TITLE_LOGO_WAIT_FRAMES 120 /* after the last fade, before TitleMain waits for a touch */
#define TITLE_BLINK_SHOWN_FRAMES                                                                   \
    30 /* the prompt is drawn while the counter is below this (29 frames) ... */
#define TITLE_BLINK_LAST_FRAME                                                                     \
    60 /* ... and the counter wraps to 0 once past this (a 61-frame blink) */

/* The title's background, its people and animals, and the menu. */
struct TitleBack {
    TitleBack(TitleMain *main);
    virtual ~TitleBack();
    bool update();
    void render();
    void labels_pressed_clear();
    void labels_submit(bool input_enabled);
    void prompt_blink();
    void intro_skip();
    void fades_update();
    bool has_save_get();
    TitleMain *main_get();
    XbbTable *gfx_table_get();
    Cell *label_cell_get(int choice, int pressed);

    u8 intro_frame; /* 0 fading in, then the frames after, TITLE_LOGO_WAIT_FRAMES done */
    u8 blink;       /* "touch the screen" blink counter */
    TitleMain *main;
    TitleLabel *labels;                                       /* new[] TITLE_CHOICE_COUNT */
    CellSprite *background_sprites[TITLE_BACKGROUND_SPRITES]; /* the grass and the sky */
    Cell *inhabitants_01_cells[TITLE_INHABITANTS_01_CELLS];
    Cell *inhabitants_02_cells[TITLE_INHABITANTS_02_CELLS];
    Cell *cells[TITLE_CELLS]; /* TitleCell */
    TitleFade *fades;         /* TITLE_FADES of them, new[] */
};
IOH_CHECK_OFFSET(TitleBack, intro_frame, 0x04);
IOH_CHECK_OFFSET(TitleBack, blink, 0x05);
IOH_CHECK_OFFSET(TitleBack, main, 0x08);
IOH_CHECK_OFFSET(TitleBack, labels, 0x0C);
IOH_CHECK_OFFSET(TitleBack, background_sprites, 0x10);
IOH_CHECK_OFFSET(TitleBack, inhabitants_01_cells, 0x18);
IOH_CHECK_OFFSET(TitleBack, inhabitants_02_cells, 0x38);
IOH_CHECK_OFFSET(TitleBack, cells, 0x48);
IOH_CHECK_OFFSET(TitleBack, fades, 0x8C);
IOH_CHECK_SIZE(TitleBack, 0x90);

#endif
