/* ShisanFishList.hpp: the fish page's list. The rows are in ui/assets_book/ShisanFishLabel.hpp, the
 * page in ui/assets_book/ShisanFish.hpp. */
#ifndef IOH_SHISANFISHLIST_HPP
#define IOH_SHISANFISHLIST_HPP

#include "common/types.h"

#include "ui/assets_book/shisan_list_base.hpp"

struct FontManager;
struct ShisanCursor;
struct ShisanFish;
struct ShisanFishLabel;
struct SubFishing;
struct XbbTable;
struct TouchManager;
struct XbbArcManager;

/* The fish list's ring of rows (ShisanFishLabel::array_create), FISH_LIST_VISIBLE of them shown;
 * the spare one slides in on a scroll. */
#define FISH_LIST_ROWS 4
#define FISH_LIST_VISIBLE 3

/* The fish page's list: the 58 catches (FISH_SPECIES_COUNT: 51 fish and 7 junk items) on a ring of
 * four rows, three visible, scrolled one row per step. */
struct ShisanFishList : ShisanListBase {
    ShisanFishList(ShisanFish *page);
    virtual ~ShisanFishList();
    virtual void scroll(int direction); /* a ShisanArrowDirection */
    virtual bool update();              /* the arrows, then the rows */
    virtual TouchManager *touch_get();  /* the page's touch rows */
    void draw();                        /* the four rows */
    void scroll_back();
    void scroll_forward();
    void slide_end(int slot);              /* a row finished sliding */
    void select_row(ShisanFishLabel *row); /* the cursor goes to `row` */
    void cursor_clear();                   /* the cursor only */
    XbbArcManager *item_bank_get();        /* the page's item bank */
    XbbTable *gfx_table_get();             /* the page's gfx table */
    FontManager *fonts_get();              /* the assets book's fonts */
    static int first_caught();             /* the first fish caught, or 0 */

    bool sliding; /* a scroll is running */
    u8 first;     /* first visible fish */
    u8 spare;     /* ring slot of the hidden row */
    ShisanFish *page;
    ShisanFishLabel *rows; /* the ring of rows */
    ShisanFishLabel *cursor_row;
    ShisanCursor *cursor; /* the cursor */
    SubFishing *panel;    /* the page's fishing panel */
};

IOH_CHECK_OFFSET(ShisanFishList, arrows, 0x04);
IOH_CHECK_OFFSET(ShisanFishList, sliding, 0x08);
IOH_CHECK_OFFSET(ShisanFishList, first, 0x09);
IOH_CHECK_OFFSET(ShisanFishList, spare, 0x0A);
IOH_CHECK_OFFSET(ShisanFishList, page, 0x0C);
IOH_CHECK_OFFSET(ShisanFishList, rows, 0x10);
IOH_CHECK_OFFSET(ShisanFishList, cursor_row, 0x14);
IOH_CHECK_OFFSET(ShisanFishList, cursor, 0x18);
IOH_CHECK_OFFSET(ShisanFishList, panel, 0x1C);
IOH_CHECK_SIZE(ShisanFishList, 0x20);

#endif
