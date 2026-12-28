/* ShisanCookMenu.hpp: the cooking page's course menu. The tabs are in
 * ui/assets_book/ShisanCookMenuTab.hpp, the list in ui/assets_book/ShisanCookList.hpp. */
#ifndef IOH_SHISANCOOKMENU_HPP
#define IOH_SHISANCOOKMENU_HPP

#include "common/types.h"

struct FontManager;
struct ShisanCook;
struct ShisanCookList;
struct ShisanCookMenuTab;
struct SubRecipe;
struct XbbTable;
struct TouchManager;
struct XbbArcManager;

/* The recipe courses (ShisanCookMenu::course; their files rom/shisan/cook<course>.bin and
 * cooking_<course>*, the appetizers' cookhorsdoeuvre.bin and cooking_title_hors_o_oeuvres). */
enum ShisanCookCourse {
    SHISAN_COOK_SALAD,
    SHISAN_COOK_SOUP,
    SHISAN_COOK_APPETIZER,
    SHISAN_COOK_MAIN,
    SHISAN_COOK_DESSERT,
    SHISAN_COOK_OTHER,
    SHISAN_COOK_COURSE_COUNT,
};

/* The cooking page's course menu: six course tabs and the list of the selected course. */
struct ShisanCookMenu {
    ShisanCookMenu(ShisanCook *page);
    virtual ~ShisanCookMenu();
    bool update();                              /* the item pictures, then the list */
    void draw();                                /* the tabs, then the list */
    void select_course(int index);              /* a tab was pressed */
    bool course_known_recipe_check(int course); /* any recipe of the course known */
    int page_arg_make();                        /* the page argument that reopens it here */
    void cursor_clear();
    ShisanCook *page_get();
    TouchManager *touch_get();      /* the page's touch rows */
    XbbTable *gfx_table_get();      /* the page's gfx table */
    FontManager *fonts_get();       /* the assets book's fonts */
    XbbArcManager *item_bank_get(); /* rom/pics/item/item.bin */
    SubRecipe *panel_get();         /* the page's recipe panel */
    const char *course_path_get();  /* the selected course's .bin path */

    u8 course; /* the selected tab, a ShisanCookCourse */
    ShisanCook *page;
    ShisanCookMenuTab *tabs;  /* the six tabs (new[]) */
    ShisanCookList *list;     /* the selected course's list */
    XbbArcManager *item_bank; /* rom/pics/item/item.bin */
};

IOH_CHECK_OFFSET(ShisanCookMenu, course, 0x04);
IOH_CHECK_OFFSET(ShisanCookMenu, page, 0x08);
IOH_CHECK_OFFSET(ShisanCookMenu, tabs, 0x0C);
IOH_CHECK_OFFSET(ShisanCookMenu, list, 0x10);
IOH_CHECK_OFFSET(ShisanCookMenu, item_bank, 0x14);
IOH_CHECK_SIZE(ShisanCookMenu, 0x18);

#endif
