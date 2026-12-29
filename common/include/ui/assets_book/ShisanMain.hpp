/* ShisanMain.hpp: the assets book (shisan): the object node that holds the current assets book page
 * and its page menu and screen. The assets book, the cooking screen's recipe list (Cook.cpp) and
 * the screens where a script asks for an animal each open one (ShisanMode).
 *
 * The files keep the pages' Japanese names: shisan (assets; the book, and its first page), syushi
 * (income and expenses: the balance sheet), syukka (shipping: the shipped goods) and zouchiku
 * (extending a building: the buildings). */
#ifndef IOH_SHISANMAIN_HPP
#define IOH_SHISANMAIN_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

/* The assets book's pages (next_page_kind: page_build makes each page's class). Named by the US
 * title pictures where a page has one, else by the class. The game's files use two words for some
 * of them: inhabitant and resident (shisan_icon_resident), mineral and ore (menu_i_ore), build and
 * zouchiku (extension), syushi and balance (SubBalance), cook and cooking, fish and fishing. */
enum ShisanPage {
    SHISAN_PAGE_SHISAN, /* the book's first page: the icons (ShisanShisan; no title picture) */
    /* income and expenses (ShisanSyushi; title picture syushi_title.NCBR) */
    SHISAN_PAGE_BALANCE_SHEET,
    SHISAN_PAGE_ANIMAL, /* the animals (its argument a ShisanAnimalArg) */
    SHISAN_PAGE_COOK,
    SHISAN_PAGE_FISH,
    /* the shipped goods (ShisanSyukka; title pictures syukka_title_<tab>.NCBR) */
    SHISAN_PAGE_SHIPPED,
    SHISAN_PAGE_INHABITANT,
    SHISAN_PAGE_MINERAL,
    SHISAN_PAGE_BUILD,
    SHISAN_PAGE_COUNT, /* the page menu's icons (ShisanMenu) */
};

/* SHISAN_PAGE_ANIMAL's argument: the animal tab it opens on (ShisanAnimalMenu), or the first that
 * has animals. */
enum ShisanAnimalArg {
    SHISAN_ANIMAL_ARG_FIRST_FILLED,
    SHISAN_ANIMAL_ARG_CHICKENS,
    SHISAN_ANIMAL_ARG_COWS,
    SHISAN_ANIMAL_ARG_SHEEP,
    SHISAN_ANIMAL_ARG_PETS,
};
/* the item pictures at the head of ShisanAnimal::icons: fodder, bird feed, milk and wool */
#define SHISAN_ANIMAL_ITEM_ICONS 4

/* ShisanMain::mode: what opened the screen (SceneRequest's assets book widgets, the cooking
 * screen). */
enum ShisanMode {
    SHISAN_MODE_BOOK, /* the assets book, with the page menu */
    /* an animal page alone (SHISAN_PAGE_ANIMAL on SHISAN_ANIMAL_ARG_CHICKENS ..) */
    SHISAN_MODE_CHICKENS,
    SHISAN_MODE_COWS,
    SHISAN_MODE_SHEEP,
    SHISAN_MODE_COOK, /* the cooking screen's recipe list (SHISAN_PAGE_COOK) */
};

/* ShisanMain::request, the script's answer (SCRIPT_CMD_ASSETS_BOOK_REQUEST). */
enum ShisanRequest {
    SHISAN_REQUEST_NONE,
    SHISAN_REQUEST_RELEASED,   /* nothing chosen yet: a list screen just opened, or release_page */
    SHISAN_REQUEST_ROW_CHOSEN, /* row_index_set / row_value_set */
    SHISAN_REQUEST_CLOSE,      /* a list screen's back (ShisanAnimal::back, ShisanCook::back) */
};

/* ShisanMain::fade: a page change's steps (update). */
enum ShisanFade {
    SHISAN_FADE_IDLE,
    SHISAN_FADE_BUILD, /* once both screens are black, build the page */
    SHISAN_FADE_IN,
    SHISAN_FADE_WAIT, /* once idle, input again */
};

class FieldScene;
struct FontManager;
struct ShisanBasePart;
struct ShisanMenu;
struct SubRecipe;

/* ShisanMain: an ObjectNode that keeps ObjectNode's vblank. */
struct ShisanMain : ObjectNode {
    ShisanMain(FieldScene *owner, ShisanMode mode, FontManager *fonts, s32 cook_page_arg);
    virtual ~ShisanMain();
    virtual bool update(); /* the page change behind a fade, menu and page */
    virtual void render(); /* the menu, the page and its own fonts */

    void release_page();           /* drop the page's selection */
    void row_index_set(int row);   /* an animal was chosen: its GameState::animals index */
    void row_value_set(int value); /* a recipe was chosen: its item id */
    void page_build();             /* replace the page with next_page_kind */
    void back();                   /* leave the assets book */
    bool has_content(int page);    /* page `page` has anything to show */
    bool has_animals();
    bool has_cooking();
    bool has_shipping();
    bool mining_lesson_given(); /* what the mineral page asks for */
    bool has_fish();
    bool has_buildings();
    void touch_enabled_set(bool enabled); /* the page's touch rows */
    u8 request_get();
    u8 row_index_get();
    s16 row_value_get();
    u8 mode_get();
    FontManager *fonts_get();
    void request_page(int page, s32 page_arg); /* build page `page` behind a fade */
    void request_set(u8 request);
    void panel_set(SubRecipe *panel); /* the cooking page borrows Cook's panel */
    int page_arg_make();              /* the cooking page's menu position */

    u8 mode;         /* a ShisanMode */
    bool owns_fonts; /* the fonts were made here */
    u8 request;      /* a ShisanRequest */
    u8 fade;         /* a ShisanFade */
    union {
        u8 row_index;  /* the chosen animal's GameState::animals index, 0xFF none */
        s16 row_value; /* the chosen recipe's item id */
    };
    s8 page_kind;      /* the page built, -1 none */
    s8 next_page_kind; /* the ShisanPage to build */
    s32 page_arg;
    ShisanBasePart *page;
    ShisanMenu *menu;   /* only in SHISAN_MODE_BOOK */
    FontManager *fonts; /* made here, or the constructor's */
    FieldScene *owner;
};

IOH_CHECK_OFFSET(ShisanMain, mode, 0x11);
IOH_CHECK_OFFSET(ShisanMain, owns_fonts, 0x12);
IOH_CHECK_OFFSET(ShisanMain, request, 0x13);
IOH_CHECK_OFFSET(ShisanMain, fade, 0x14);
IOH_CHECK_OFFSET(ShisanMain, row_index, 0x16);
IOH_CHECK_OFFSET(ShisanMain, page_kind, 0x18);
IOH_CHECK_OFFSET(ShisanMain, next_page_kind, 0x19);
IOH_CHECK_OFFSET(ShisanMain, page_arg, 0x1C);
IOH_CHECK_OFFSET(ShisanMain, page, 0x20);
IOH_CHECK_OFFSET(ShisanMain, menu, 0x24);
IOH_CHECK_OFFSET(ShisanMain, fonts, 0x28);
IOH_CHECK_OFFSET(ShisanMain, owner, 0x2C);
IOH_CHECK_SIZE(ShisanMain, 0x30);

#endif
