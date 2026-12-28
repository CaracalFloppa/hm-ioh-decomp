/* ShisanMineralLabel.hpp: a row of the mineral page's mineral list. The list is in
 * ui/assets_book/shisan_mineral_list.hpp. */
#ifndef IOH_SHISANMINERALLABEL_HPP
#define IOH_SHISANMINERALLABEL_HPP

#include "common/types.h"

struct CellSprite;
struct FontNode;
struct ShisanMineralList;

/* A row's y on the page (ShisanMineralLabel::row_y): the first row's, and the step to the next. */
#define MINERAL_LABEL_FIRST_Y 45
#define MINERAL_LABEL_ROW_HEIGHT 48

/* List row. Four rows form a ring: three visible plus the one sliding in. */
struct ShisanMineralLabel {
    ShisanMineralLabel(); /* array_create's new[] */
    virtual ~ShisanMineralLabel();

    bool update(); /* a slide step */
    void render();
    void init(ShisanMineralList *list, int slot);
    void set_mineral(short mineral); /* name, count, icon */
    void slide_up_begin();
    void slide_down_begin();
    void y_above_set();
    void y_below_set();
    void visible_set(u8 visible);

    static short row_y(int index);

    static ShisanMineralLabel *array_create(ShisanMineralList *list);

    u8 visible;  /* visible_set */
    u8 slot;     /* ring slot 0..3 */
    s8 velocity; /* slide step (-15/+15) */
    s8 accel;    /* +/-2 */
    u8 timer;    /* slide frames (4) */
    s16 top_y;   /* row_y */
    s16 mineral; /* item id */
    ShisanMineralList *list;
    FontNode *texts[2];         /* the mineral's name and its count */
    CellSprite *backgrounds[2]; /* row background, [0] collected, [1] not */
    CellSprite *background;     /* the one shown */
    CellSprite *icon;           /* the page's item icon (ShisanMineral::item_sprite) */
};

IOH_CHECK_OFFSET(ShisanMineralLabel, visible, 0x04);
IOH_CHECK_OFFSET(ShisanMineralLabel, slot, 0x05);
IOH_CHECK_OFFSET(ShisanMineralLabel, velocity, 0x06);
IOH_CHECK_OFFSET(ShisanMineralLabel, timer, 0x08);
IOH_CHECK_OFFSET(ShisanMineralLabel, top_y, 0x0A);
IOH_CHECK_OFFSET(ShisanMineralLabel, mineral, 0x0C);
IOH_CHECK_OFFSET(ShisanMineralLabel, list, 0x10);
IOH_CHECK_OFFSET(ShisanMineralLabel, texts, 0x14);
IOH_CHECK_OFFSET(ShisanMineralLabel, backgrounds, 0x1C);
IOH_CHECK_OFFSET(ShisanMineralLabel, background, 0x24);
IOH_CHECK_OFFSET(ShisanMineralLabel, icon, 0x28);
IOH_CHECK_SIZE(ShisanMineralLabel, 0x2C);

#endif
