/* ShisanFishLabel.hpp: a row of the fish page's fish list. The list is in
 * ui/assets_book/ShisanFishList.hpp. */
#ifndef IOH_SHISANFISHLABEL_HPP
#define IOH_SHISANFISHLABEL_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct CellSprite;
struct FontNode;
struct ShisanCursor;
struct ShisanFishList;
struct SubFishing;
struct TouchManagerRow;
struct XbbArcEntry;

/* A row's y on the page (ShisanFishLabel::row_y): the first row's, and the step to the next. */
#define FISH_LABEL_FIRST_Y 45
#define FISH_LABEL_ROW_HEIGHT 48

/* List row: a touch widget (MenuWidget). Four rows form a ring: three visible plus the one sliding
 * in. */
struct ShisanFishLabel : MenuWidget {
    ShisanFishLabel(); /* array_create's new[] */
    virtual ~ShisanFishLabel();
    virtual bool update(); /* the cursor, then a slide step */
    virtual void render();
    virtual void press(); /* to the list */

    void init(ShisanFishList *list, int slot);
    void set_fish(int fish); /* name, catch count, icon */
    void slide_up_begin();
    void slide_down_begin();
    void y_above_set();
    void y_below_set();
    void cursor_show(ShisanCursor *cursor, SubFishing *panel);
    void cursor_clear();
    void visible_set(u8 visible);

    static short row_y(int index);

    static ShisanFishLabel *array_create(ShisanFishList *list);

    u8 visible;  /* visible_set */
    u8 slot;     /* ring slot 0..3 */
    s8 velocity; /* slide step (-15/+15) */
    s8 accel;    /* +/-2 */
    u8 timer;    /* slide frames (4) */
    s8 fish;     /* fish index, -1 none */
    s16 top_y;   /* row_y */
    ShisanFishList *list;
    ShisanCursor *cursor;       /* the list's cursor while this row has it */
    FontNode *texts[2];         /* the fish's name and its catch count */
    TouchManagerRow *touch_row; /* TouchManager::row_add */
    CellSprite *backgrounds[2]; /* row background, [0] caught, [1] not */
    CellSprite *background;     /* the one shown */
    CellSprite *icon;           /* the fish's item icon (caught fish) */
    XbbArcEntry *icon_parts[2]; /* its tiles and palette */
};

IOH_CHECK_OFFSET(ShisanFishLabel, visible, 0x0E);
IOH_CHECK_OFFSET(ShisanFishLabel, slot, 0x0F);
IOH_CHECK_OFFSET(ShisanFishLabel, velocity, 0x10);
IOH_CHECK_OFFSET(ShisanFishLabel, fish, 0x13);
IOH_CHECK_OFFSET(ShisanFishLabel, top_y, 0x14);
IOH_CHECK_OFFSET(ShisanFishLabel, list, 0x18);
IOH_CHECK_OFFSET(ShisanFishLabel, cursor, 0x1C);
IOH_CHECK_OFFSET(ShisanFishLabel, texts, 0x20);
IOH_CHECK_OFFSET(ShisanFishLabel, touch_row, 0x28);
IOH_CHECK_OFFSET(ShisanFishLabel, backgrounds, 0x2C);
IOH_CHECK_OFFSET(ShisanFishLabel, background, 0x34);
IOH_CHECK_OFFSET(ShisanFishLabel, icon, 0x38);
IOH_CHECK_OFFSET(ShisanFishLabel, icon_parts, 0x3C);
IOH_CHECK_SIZE(ShisanFishLabel, 0x44);

#endif
