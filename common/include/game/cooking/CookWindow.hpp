/* CookWindow.hpp: the cooking screen's make-count window (Cook.cpp, game/cooking/Cook.hpp,
 * builds it). */
#ifndef IOH_COOKWINDOW_HPP
#define IOH_COOKWINDOW_HPP

#include "common/message_ids.hpp"
#include "common/types.h"

#include "system/sprite/cell_files.hpp"
#include "system/text/MsgTalk.hpp"

struct Cell;
struct CookArrow;      /* game/cooking/CookArrow.hpp */
struct CookButton;     /* game/cooking/CookButton.hpp */
struct CookIngredient; /* game/cooking/CookUtil.hpp */
struct FontManager;
struct FontNode;

struct SubRecipe;

struct XbbTable;
struct TouchManager;
struct CookWindow;

/* A step of the window's message sequence, run while its text box waits. */
typedef bool (CookWindow::*CookStep)();

/* CookWindow::state (state_update). */
enum CookWindowState {
    COOK_WINDOW_COUNT,    /* choosing the count */
    COOK_WINDOW_FADE_OUT, /* make: wait for the fades to black */
    COOK_WINDOW_COOK,     /* the jingle, release the count UI, make the dish */
    COOK_WINDOW_WAIT,     /* two seconds, then fade back in */
    COOK_WINDOW_MADE,     /* "made <count> <recipe>" */
    COOK_WINDOW_MESSAGES, /* run the steps as the text box finishes each message */
    COOK_WINDOW_DONE,     /* the dish is made */
    COOK_WINDOW_CANCELLED,
};

/* CookWindow::count_step's arrows (CookArrow's index: bit 0 down, bit 1 the tens column). */
enum CookArrowId {
    COOK_ARROW_UP,
    COOK_ARROW_DOWN,
    COOK_ARROW_UP_10,
    COOK_ARROW_DOWN_10,
    COOK_ARROWS,
    COOK_ARROWS_ONES = COOK_ARROW_UP_10, /* the arrows of a count below COOK_COUNT_TENS */
};
#define COOK_COUNT_TENS 10 /* a count step of the tens arrows, and the count that shows them */

/* CookWindow::choose's buttons (CookButton::array_create's pair). */
enum CookButtonId {
    COOK_BUTTON_MAKE,
    COOK_BUTTON_CANCEL,
    COOK_BUTTONS,
};

/* CookWindow::texts. */
enum CookWindowText {
    COOK_TEXT_TITLE,
    COOK_TEXT_ONES,
    COOK_TEXT_TENS,
    COOK_TEXT_RECIPE,
    COOK_TEXTS,
};

/* The cell files (window_files, files): the bitmap, palette, cells and animations. */
#define COOK_WINDOW_FILES CELL_FILE_KIND_COUNT

/* The make-count window, built by Cook.cpp for one recipe: choose how many to make with the
 * arrows (CookArrow) and the make/cancel buttons (CookButton), then the result messages, one
 * step member function per message. */
struct CookWindow {
    CookWindow(CookIngredient *pot, int recipe, XbbTable *gfx_table, FontManager *fonts,
               MsgTalk *text_box, int from_console, SubRecipe *recipe_panel);
    virtual ~CookWindow();
    void release();
    bool update();
    void state_update();
    void dish_make_and_show();
    /* The message steps (`step`), each run as the message before it finishes; true closes the text
     * box. */
    bool dish_result_apply();
    bool offer_overwrite();
    bool overwrite_choice();
    bool steps_end();
    void count_step(int arrow); /* CookArrow's press */
    void choose(int button);    /* CookButton's release */
    XbbTable *gfx_table_get();
    TouchManager *touch_get();
    u8 *choice_palette_get(int unused); /* the argument is not used */
    u8 state_get();                     /* a CookWindowState */

    static int name_x(const char *name);
    static void message_show(MsgTalk *box, FieldMessageId message);

    /* Stamina, Fullness: -1 when the dish restores more than the written-down recipe, 0 the same, 1
     * less */
    s8 restore_compare[2];
    /* 1: the console's pot; compared and offered to the journal (dish_make_and_show) */
    u8 from_console;
    u8 arrow_count;      /* 0, 2 or 4 by the most that can be made */
    u8 state;            /* CookWindowState */
    s16 recipe;          /* item id; ITEM_FAILED_DISH a failure */
    u16 count;           /* how many to make, 1..max_count */
    u16 max_count;       /* CookIngredient::pot_max_make_count */
    s32 timer;           /* COOK_WINDOW_WAIT's updates left */
    XbbTable *gfx_table; /* the screen's table of pictures */
    CookButton *buttons; /* two */
    CookArrow *arrows;   /* arrow_count */
    CookIngredient *pot; /* the screen's pot items (six) */
    SubRecipe *recipe_panel;
    MsgTalk *text_box;
    FontManager *fonts; /* the labels */
    TouchManager *touch;
    Cell *cell;   /* the window */
    u8 unk_38[8]; /* nothing reads it */
    FontNode *texts[COOK_TEXTS];
    u8 *files[COOK_WINDOW_FILES]; /* heap copies of the window cell's files */
    u8 *choice_palette;           /* heap copy of the choice palette */
    CookStep step;
};
IOH_CHECK_OFFSET(CookWindow, restore_compare, 0x04);
IOH_CHECK_OFFSET(CookWindow, arrow_count, 0x07);
IOH_CHECK_OFFSET(CookWindow, state, 0x08);
IOH_CHECK_OFFSET(CookWindow, recipe, 0x0A);
IOH_CHECK_OFFSET(CookWindow, count, 0x0C);
IOH_CHECK_OFFSET(CookWindow, timer, 0x10);
IOH_CHECK_OFFSET(CookWindow, buttons, 0x18);
IOH_CHECK_OFFSET(CookWindow, pot, 0x20);
IOH_CHECK_OFFSET(CookWindow, text_box, 0x28);
IOH_CHECK_OFFSET(CookWindow, touch, 0x30);
IOH_CHECK_OFFSET(CookWindow, texts, 0x40);
IOH_CHECK_OFFSET(CookWindow, files, 0x50);
IOH_CHECK_OFFSET(CookWindow, choice_palette, 0x60);
IOH_CHECK_OFFSET(CookWindow, step, 0x64);
IOH_CHECK_SIZE(CookWindow, 0x6C);

#endif
