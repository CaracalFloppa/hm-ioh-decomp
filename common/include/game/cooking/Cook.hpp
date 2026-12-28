/* Cook.hpp: the cooking screen. */
#ifndef IOH_COOK_HPP
#define IOH_COOK_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

struct BoxCook;
struct CookIngredient;
struct CookWindow;
struct FieldScene;
struct FontManager;
struct MsgTalk;
struct ShisanMain;
struct SubRecipe;
struct XbbTable;
struct CellSprite;

/* Cook::fade_step: a change between the recipe list and the console (step_console_to_list,
 * step_list_to_console). */
enum CookFadeStep {
    COOK_FADE_NONE,
    COOK_FADE_BUILD, /* once faded out: drop one screen, build the other */
    COOK_FADE_IN,
    COOK_FADE_WAIT_IN, /* once faded in: enable it */
};

/* Cook: the cooking screen, an ObjectNode. First the recipe list (the assets book's cooking
 * list), then the ingredient console (BoxCook) and the make-count window (CookWindow), driven by
 * two member pointers: `step` runs each frame, `text_step` as each message of the text box
 * finishes. */
struct Cook : ObjectNode {
    Cook(FieldScene *owner);
    virtual ~Cook();
    virtual bool update(); /* the step */
    virtual void render();

    void step_list();           /* wait on the recipe list */
    void step_window();         /* the window of a recorded recipe */
    void step_console_window(); /* the window of the console's pot */
    void step_console();        /* wait on the console */
    void step_exit();           /* leave the screen */
    void step_console_to_list();
    void step_list_to_console();
    void text_update();
    /* The text steps: true closes the text box, false leaves it to the next step. */
    bool text_list(); /* back to the list */
    bool text_make_choice();
    bool text_missing(); /* after "the ingredients are missing" */
    bool text_pot_choice();
    void window_cancel();
    void step_text();               /* run the text box */
    void title_background_create(); /* the band behind the title */

    XbbTable *gfx_table_get();
    s16 recipe_get();
    FieldScene *owner_get();
    SubRecipe *recipe_panel_get();
    static void title_create(FontManager *fonts);

    u8 fade_step;    /* CookFadeStep: a screen change's sub-state */
    u8 pot_choice;   /* CookPotChoice (CookIngredient::pot_items_build) */
    u8 make_choice;  /* CookMakeChoice */
    u8 unk_14[2];    /* nothing reads it */
    s16 recipe;      /* the chosen dish's item id (what `recipe` is everywhere in game/cooking) */
    int list_scroll; /* the recipe list's scroll, kept across the console */
    CookWindow *window;
    ShisanMain *recipe_list; /* SHISAN_MODE_COOK */
    BoxCook *console;
    SubRecipe *recipe_panel;
    u8 *gfx;             /* the .bin of pictures (always the English one) */
    XbbTable *gfx_table; /* over `gfx` */
    MsgTalk *text_box;
    FontManager *fonts;           /* the title's text */
    FieldScene *owner;            /* the scene request's owner */
    CellSprite *title_background; /* the band behind the title (title_background_create) */
    u8 *files[2];                 /* heap copies of the sprite's files */
    void (Cook::*step)();
    bool (Cook::*text_step)();
    CookIngredient *pot; /* the pot: six ingredients */
};

IOH_CHECK_OFFSET(Cook, fade_step, 0x11);
IOH_CHECK_OFFSET(Cook, pot_choice, 0x12);
IOH_CHECK_OFFSET(Cook, make_choice, 0x13);
IOH_CHECK_OFFSET(Cook, recipe, 0x16);
IOH_CHECK_OFFSET(Cook, list_scroll, 0x18);
IOH_CHECK_OFFSET(Cook, window, 0x1C);
IOH_CHECK_OFFSET(Cook, recipe_list, 0x20);
IOH_CHECK_OFFSET(Cook, console, 0x24);
IOH_CHECK_OFFSET(Cook, recipe_panel, 0x28);
IOH_CHECK_OFFSET(Cook, gfx, 0x2C);
IOH_CHECK_OFFSET(Cook, gfx_table, 0x30);
IOH_CHECK_OFFSET(Cook, text_box, 0x34);
IOH_CHECK_OFFSET(Cook, fonts, 0x38);
IOH_CHECK_OFFSET(Cook, owner, 0x3C);
IOH_CHECK_OFFSET(Cook, title_background, 0x40);
IOH_CHECK_OFFSET(Cook, files, 0x44);
IOH_CHECK_OFFSET(Cook, step, 0x4C);
IOH_CHECK_OFFSET(Cook, text_step, 0x54);
IOH_CHECK_OFFSET(Cook, pot, 0x5C);
IOH_CHECK_SIZE(Cook, 0x60);

#endif
