/* ShisanInhabitantLabel.hpp: a row of the assets book's inhabitant list. */
#ifndef IOH_SHISANINHABITANTLABEL_HPP
#define IOH_SHISANINHABITANTLABEL_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/ShisanInhabitantList.hpp"
#include "ui/menu_widget.hpp"

struct TouchManagerRow;
struct ShisanCursor; /* ui/assets_book/shisan_cursor.hpp */
struct ShisanInhabitantList;

/* The inhabitant list's ring of rows (array_create), INHABITANT_LIST_VISIBLE of them shown; the
 * spare one slides in on a scroll. Row `n` sits at INHABITANT_LABEL_FIRST_Y + n *
 * INHABITANT_LABEL_ROW_HEIGHT (row_y). */
#define INHABITANT_LIST_ROWS 5
#define INHABITANT_LIST_VISIBLE 4
/* An inhabitant's NEW icon goes off for good on this day on the island, seen or not
 * (ShisanInhabitantLabel::new_icon_create). */
#define INHABITANT_NEW_ICON_DAYS 16
#define INHABITANT_LABEL_FIRST_Y 44
#define INHABITANT_LABEL_ROW_HEIGHT 36

/* A row's sprites (ShisanInhabitantLabel::sprites): the state frames are one each for the
 * InhabitantState shown. */
enum InhabitantSprite {
    INHABITANT_SPRITE_ICON,
    INHABITANT_SPRITE_ICON_FRAME,
    INHABITANT_SPRITE_HEARTS,
    INHABITANT_SPRITE_FRAME_NOT_COME, /* INHABITANT_NOT_COME */
    INHABITANT_SPRITE_FRAME_PRESENT,  /* INHABITANT_PRESENT */
    INHABITANT_SPRITE_FRAME_AWAY,     /* INHABITANT_AWAY */
    INHABITANT_SPRITE_COUNT
};
#define INHABITANT_STATE_FRAMES 3 /* the INHABITANT_SPRITE_FRAME_* sprites */
#define INHABITANT_HEART_STYLES 2 /* heart_build's hearts: a marriage candidate's, anyone else's */
#define HEX_DIGITS 16             /* icon_build's file-name digits */

/* A row of the inhabitant list, a touch widget (MenuWidget, ui/menu_widget.hpp).
 * INHABITANT_LIST_ROWS rows make the list's row array. */
struct ShisanInhabitantLabel : MenuWidget {
    ShisanInhabitantLabel(); /* the array's new[] */
    virtual ~ShisanInhabitantLabel();
    virtual bool update(); /* the slide */
    virtual void render();
    virtual void press(); /* select this row */

    void init(ShisanInhabitantList *list, u8 slot);
    void set_inhabitant(int npc);
    Cell *new_icon_create();
    void heart_build();
    void name_build();
    void icon_build();
    void slide_up_begin();
    void slide_down_begin();
    void y_above_set();
    void y_below_set();
    void cursor_show(ShisanCursor *list_cursor);
    void cursor_clear();
    void visible_set(u8 visible);

    static int inhabitant_resolve(int npc);
    static short row_y(int index);

    /* The list's five rows (called by the list's constructor). */
    static ShisanInhabitantLabel *array_create(ShisanInhabitantList *list);

    u8 visible;
    u8 slot;     /* in the list's ring */
    s8 velocity; /* slide step per frame */
    s8 accel;
    u8 timer;      /* slide frames left */
    u8 inhabitant; /* an NpcId, NPC_NONE at first */
    s16 top_y;     /* row_y */
    ShisanInhabitantList *list;
    ShisanCursor *cursor; /* the list's cursor (ShisanInhabitantList::cursor) */
    FontNode *name_text;  /* name_build */
    TouchManagerRow *touch_row;
    CellSprite *sprites[INHABITANT_SPRITE_COUNT]; /* by InhabitantSprite, null when not shown */
    CellSprite *state_frame;                      /* one of the INHABITANT_SPRITE_FRAME_* */
    Cell *new_icon;                               /* the "new" mark */
    u8 *icon_buffers[2];                          /* the icon's tiles and palette (icon_build) */
};

IOH_CHECK_OFFSET(ShisanInhabitantLabel, visible, 0x0E);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, velocity, 0x10);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, inhabitant, 0x13);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, top_y, 0x14);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, list, 0x18);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, cursor, 0x1C);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, name_text, 0x20);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, touch_row, 0x24);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, sprites, 0x28);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, state_frame, 0x40);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, new_icon, 0x44);
IOH_CHECK_OFFSET(ShisanInhabitantLabel, icon_buffers, 0x48);
IOH_CHECK_SIZE(ShisanInhabitantLabel, 0x50);

#endif
