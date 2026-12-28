/* ShisanAnimalList.hpp: the animals page's list. The rows are in
 * ui/assets_book/ShisanAnimalLabel.hpp, the tab menu in ui/assets_book/ShisanAnimalMenu.hpp. */
#ifndef IOH_SHISANANIMALLIST_HPP
#define IOH_SHISANANIMALLIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

/* The animal page's tabs (ShisanAnimalList::tab: the animal types each lists). */
enum ShisanAnimalTab {
    SHISAN_TAB_CHICKENS,
    SHISAN_TAB_COWS,
    SHISAN_TAB_SHEEP,
    SHISAN_TAB_PETS, /* the dog and the horse */
    SHISAN_TAB_COUNT,
};

struct FontManager;
struct ShisanAnimalLabel;
struct ShisanAnimalMenu;
struct ShisanCursor;
struct SubAnimal;
struct TouchManager;

/* The animal list's ring of rows, ANIMAL_LIST_VISIBLE of them shown; the spare one slides in on a
 * scroll. */
#define ANIMAL_LIST_ROWS 4
#define ANIMAL_LIST_VISIBLE 3

/* The animals page's list: the animals of the selected tab's category, three rows shown,
 * scrolled one row per step. */
struct ShisanAnimalList : ShisanListBase {
    ShisanAnimalList(ShisanAnimalMenu *menu, int new_tab);
    virtual ~ShisanAnimalList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the rows, then the arrows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the visible rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot);                /* a row finished sliding */
    void select_row(ShisanAnimalLabel *row); /* the cursor goes to `row` */
    void cursor_clear();
    void build_animal_indices(); /* the category's animal records */
    bool type_in_category(int type);
    u8 category_count(); /* the animals of the tab's category */
    ShisanAnimalMenu *menu_get();
    unsigned int row_count_get(); /* the number of rows */
    FontManager *fonts_get();     /* the assets book's fonts */

    bool sliding;       /* a scroll is running */
    u8 tab;             /* the tab, a ShisanAnimalTab */
    u8 spare;           /* ring slot of the hidden row, 0xFF when every animal has a row */
    u8 count;           /* animals in the category */
    u8 row_count;       /* rows made: count, at most ANIMAL_LIST_ROWS */
    u8 first;           /* first visible animal */
    u8 *animal_indices; /* the category's GameState::animals indices */
    SubAnimal *panel;   /* the page's animal panel */
    ShisanAnimalMenu *menu;
    ShisanAnimalLabel *rows; /* the ring of rows */
    ShisanAnimalLabel *cursor_row;
    ShisanCursor *cursor; /* the cursor */
};

IOH_CHECK_OFFSET(ShisanAnimalList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanAnimalList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanAnimalList, tab, 0x09);
IOH_CHECK_OFFSET(ShisanAnimalList, spare, 0x0A);
IOH_CHECK_OFFSET(ShisanAnimalList, count, 0x0B);
IOH_CHECK_OFFSET(ShisanAnimalList, row_count, 0x0C);
IOH_CHECK_OFFSET(ShisanAnimalList, first, 0x0D);
IOH_CHECK_OFFSET(ShisanAnimalList, animal_indices, 0x10);
IOH_CHECK_OFFSET(ShisanAnimalList, panel, 0x14);
IOH_CHECK_OFFSET(ShisanAnimalList, menu, 0x18);
IOH_CHECK_OFFSET(ShisanAnimalList, rows, 0x1C);
IOH_CHECK_OFFSET(ShisanAnimalList, cursor_row, 0x20);
IOH_CHECK_OFFSET(ShisanAnimalList, cursor, 0x24);
IOH_CHECK_SIZE(ShisanAnimalList, 0x28);

#endif
