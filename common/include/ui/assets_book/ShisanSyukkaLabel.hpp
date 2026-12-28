/* ShisanSyukkaLabel.hpp: a row of the shipping page's list. */
#ifndef IOH_SHISANSYUKKALABEL_HPP
#define IOH_SHISANSYUKKALABEL_HPP

#include "common/types.h"

#include "system/input/TouchManager.hpp"
#include "system/objects/ManageList.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/ShisanSyukka.hpp"
#include "ui/menu_widget.hpp"
#include "ui/SubItemDetail.hpp"

/* ShisanSyukkaLabel::texts: the shipped item's name and count (made per item), then the row's fixed
 * text. */
enum ShippedText {
    SHIPPED_TEXT_NAME,
    SHIPPED_TEXT_AMOUNT,  /* the number shipped */
    SHIPPED_TEXT_CAPTION, /* "Shipped:" (s_shipped), shown with an item */
    SHIPPED_TEXT_COUNT
};

struct ShisanSyukkaList; /* shisan_syukka_list.hpp */
struct FontManager;
struct XbbTable;
struct XbbArcEntry;

/* List row: a touch widget (MenuWidget, ui/menu_widget.hpp). Four rows form a ring. */
struct ShisanSyukkaLabel : MenuWidget {
    ShisanSyukkaLabel();
    virtual ~ShisanSyukkaLabel();
    virtual bool update();
    virtual void render();
    virtual void press();

    void init(XbbTable *gfx_table, TouchManager *touch, FontManager *fonts, u8 slot);
    void set_item(s16 item);
    void y_below_set(); /* below the last visible row */
    void y_above_set(); /* above the first visible row */
    void slide_up_begin();
    void slide_down_begin();
    void cursor_clear();
    void cursor_show(ShisanCursor *cursor, SubItemDetail *panel);
    void visible_set(int visible);
    void reset(ShisanSyukkaList *list);
    void icon_release();

    static short row_y(int index);

    static ShisanSyukkaLabel *array_create(XbbTable *gfx_table, TouchManager *touch,
                                           FontManager *fonts);

    u8 visible;  /* visible_set */
    u8 slot;     /* ring slot 0..3 */
    s8 velocity; /* slide step (-15/+15) */
    s8 accel;    /* +/-2 */
    u8 timer;    /* slide frames (4) */
    s16 top_y;   /* row_y */
    s16 item;    /* the shipped item */
    FontNode *texts[SHIPPED_TEXT_COUNT];
    ShisanSyukkaList *list;
    ShisanCursor *cursor; /* the list's cursor while this row has it */
    CellSprite *backgrounds
        [2]; /* [0] a shipped item's (two looks, by slot parity), [1] an item's never shipped */
    CellSprite *background; /* the one shown */
    CellSprite *icon;       /* item icon */
    XbbArcEntry *icon_parts[2];
};

IOH_CHECK_OFFSET(ShisanSyukkaLabel, visible, 0x0E);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, velocity, 0x10);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, top_y, 0x14);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, item, 0x16);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, texts, 0x18);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, list, 0x24);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, cursor, 0x28);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, backgrounds, 0x2C);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, background, 0x34);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, icon, 0x38);
IOH_CHECK_OFFSET(ShisanSyukkaLabel, icon_parts, 0x3C);
IOH_CHECK_SIZE(ShisanSyukkaLabel, 0x44);

#endif
