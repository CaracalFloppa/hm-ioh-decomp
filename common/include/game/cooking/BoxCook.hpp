/* BoxCook.hpp: the cook console. */
#ifndef IOH_BOX_COOK_HPP
#define IOH_BOX_COOK_HPP

#include "common/types.h"

#include "game/cooking/BoxCookButton.hpp"
#include "game/items/item_stack.hpp"

#include "system/filesystem/xbb_table.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxBase.hpp"

struct Cook;
struct CookIngredient;
struct CookPane;
struct BoxCookChange;
struct ItemCell;
struct SubRecipe;
struct XbbTable;

/* BoxCook::state (state_get: Cook::step_console). */
enum BoxCookState {
    BOX_COOK_IDLE,
    BOX_COOK_ASKING,    /* MSG_FIELD_COOK_CONFIRM's choice is up */
    BOX_COOK_CONFIRMED, /* Cook opens the make-count window */
    BOX_COOK_LEFT,
};

/* BoxCook::choose's buttons. */
enum BoxCookButtonId { BOX_COOK_BUTTON_COOK, BOX_COOK_BUTTON_LEAVE, BOX_COOK_BUTTON_COUNT };

/* The pages the cook trunk shows (BoxCook::source, its change buttons). */
enum CookSource {
    COOK_SOURCE_RUCKSACK, /* the rucksack pages */
    COOK_SOURCE_STORAGE,  /* the storage pages */
    COOK_SOURCE_COUNT
};

/* The cook console, a BoxBase (CONSOLE_KIND_COOK). Built by the cooking screen (Cook.cpp) on
 * its chosen recipe: the cook trunk (rucksack, equipment and storage pages), the recipe pane,
 * the two cook buttons (cook or leave) and the two change buttons (rucksack or storage pages).
 * It shows a cell's item in the cooking screen's recipe panel. */
struct BoxCook : BoxBase {
    BoxCook(Cook *cook);
    virtual ~BoxCook();
    virtual bool update();
    virtual void render();
    virtual void detail_show(ItemCell *cell);
    virtual void detail_clear();
    virtual bool message_done();

    void source_select(int source); /* a change button */
    void choose(int choice);        /* a cook button */
    void sprites_create();
    CookIngredient *pot_take();
    void source_set(unsigned int source);
    bool resume();
    bool dish_failed();
    /* The accessors. */
    u8 state_get();
    XbbTable *cook_gfx_table_get(); /* the cooking screen's pictures */
    u8 *choice_palette_get();       /* the palette copy */
    short recipe_get();
    CookPane *pane_get();

    u8 state;                      /* BoxCookState */
    u8 source;                     /* a CookSource */
    Cook *cook;                    /* ctor arg: the cooking screen */
    CookPane *pane;                /* the recipe pane */
    BoxCookButton *buttons;        /* by BoxCookButtonId */
    BoxCookChange *change_buttons; /* by CookSource */
    SubRecipe *recipe_panel;       /* the cooking screen's recipe panel */
    CookIngredient *pot;           /* the pot (choose; pot_take) */
    Cell *change_icons;            /* the change buttons' icons */
    CellSprite *check_sprite;      /* never drawn: each marked cell makes its own */
    u8 *choice_palette;            /* a copy of the palette */
    ItemStack dish;                /* the dish the pot makes, or the Failed Dish */
};

IOH_CHECK_OFFSET(BoxCook, state, 0x4C);
IOH_CHECK_OFFSET(BoxCook, source, 0x4D);
IOH_CHECK_OFFSET(BoxCook, cook, 0x50);
IOH_CHECK_OFFSET(BoxCook, pane, 0x54);
IOH_CHECK_OFFSET(BoxCook, buttons, 0x58);
IOH_CHECK_OFFSET(BoxCook, change_buttons, 0x5C);
IOH_CHECK_OFFSET(BoxCook, recipe_panel, 0x60);
IOH_CHECK_OFFSET(BoxCook, pot, 0x64);
IOH_CHECK_OFFSET(BoxCook, change_icons, 0x68);
IOH_CHECK_OFFSET(BoxCook, check_sprite, 0x6C);
IOH_CHECK_OFFSET(BoxCook, choice_palette, 0x70);
IOH_CHECK_OFFSET(BoxCook, dish, 0x74);
IOH_CHECK_SIZE(BoxCook, 0x80);

#endif
