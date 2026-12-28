/* ShisanCookLabel.hpp: a row of the cooking page's recipe list. The list is in
 * ui/assets_book/ShisanCookList.hpp. */
#ifndef IOH_SHISANCOOKLABEL_HPP
#define IOH_SHISANCOOKLABEL_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct CellSprite;
struct FontNode;
struct ShisanCursor;
struct ShisanCookList;
struct SubRecipe;
struct TouchManagerRow;
struct XbbArcEntry;

/* A row's y on the page (ShisanCookLabel::row_y): the first row's, and the step to the next. */
#define COOK_LABEL_FIRST_Y 45
#define COOK_LABEL_ROW_HEIGHT 36

/* List row: a touch widget (MenuWidget). Five rows form a ring: four visible plus the one sliding
 * in. */
struct ShisanCookLabel : MenuWidget {
    ShisanCookLabel(); /* array_create's new[] */
    virtual ~ShisanCookLabel();
    virtual void press();  /* to the list */
    virtual bool update(); /* the cursor, then a slide step */
    virtual void render();

    void init(ShisanCookList *list, int slot);
    void set_recipe(int recipe_id); /* name and icon */
    void y_below_set();
    void y_above_set();
    void slide_up_begin();
    void slide_down_begin();
    void cursor_clear();
    void cursor_show(ShisanCursor *cursor, SubRecipe *panel);
    void visible_set(u8 visible);
    int recipe_get();

    static short row_y(int index);

    static ShisanCookLabel *array_create(ShisanCookList *list);

    u8 visible;                 /* visible_set */
    u8 slot;                    /* ring slot 0..4 */
    s8 velocity;                /* slide step (-12/+12) */
    s8 accel;                   /* +/-2 */
    u8 timer;                   /* slide frames (4) */
    s16 top_y;                  /* row_y */
    s16 recipe;                 /* the recipe's item id */
    TouchManagerRow *touch_row; /* TouchManager::row_add */
    FontNode *name_text;        /* the recipe name */
    ShisanCookList *list;
    ShisanCursor *cursor;       /* the list's cursor while this row has it */
    CellSprite *background;     /* row background */
    CellSprite *icon;           /* item icon (known recipes) */
    XbbArcEntry *icon_parts[2]; /* its tiles and palette */
};

IOH_CHECK_OFFSET(ShisanCookLabel, visible, 0x0E);
IOH_CHECK_OFFSET(ShisanCookLabel, slot, 0x0F);
IOH_CHECK_OFFSET(ShisanCookLabel, velocity, 0x10);
IOH_CHECK_OFFSET(ShisanCookLabel, accel, 0x11);
IOH_CHECK_OFFSET(ShisanCookLabel, timer, 0x12);
IOH_CHECK_OFFSET(ShisanCookLabel, top_y, 0x14);
IOH_CHECK_OFFSET(ShisanCookLabel, recipe, 0x16);
IOH_CHECK_OFFSET(ShisanCookLabel, touch_row, 0x18);
IOH_CHECK_OFFSET(ShisanCookLabel, name_text, 0x1C);
IOH_CHECK_OFFSET(ShisanCookLabel, list, 0x20);
IOH_CHECK_OFFSET(ShisanCookLabel, cursor, 0x24);
IOH_CHECK_OFFSET(ShisanCookLabel, background, 0x28);
IOH_CHECK_OFFSET(ShisanCookLabel, icon, 0x2C);
IOH_CHECK_OFFSET(ShisanCookLabel, icon_parts, 0x30);
IOH_CHECK_SIZE(ShisanCookLabel, 0x38);

#endif
