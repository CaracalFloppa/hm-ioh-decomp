/* shop_button_widget.hpp: the shop's button ShopButtonWidget. Its sibling is ShopArrowWidget
 * (shop_arrow_widget.hpp). ShopMain::widgets_create builds four: the list's return button, the
 * quantity dialog's Buy and Cancel, and the enlarge rows' cancel button. */
#ifndef IOH_SHOP_BUTTON_WIDGET_HPP
#define IOH_SHOP_BUTTON_WIDGET_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ShopMain;

/* ShopButtonWidget::widget_flags' bits. */
enum ShopButtonState {
    SHOP_BUTTON_BUILT = 0x01,    /* the cell exists (the constructors) */
    SHOP_BUTTON_DISABLED = 0x02, /* enabled_set(0): the touch handlers ignore it */
    /* touched (in the pressed look); a release on it reports it (button_choose) */
    SHOP_BUTTON_PRESSED = 0x08,
};

/* ShopButtonWidget::kind: which button it is (the constructors' int). */
enum ShopButtonKind {
    SHOP_BUTTON_RETURN, /* the list's return button */
    SHOP_BUTTON_BUY,    /* the quantity dialog's Buy */
    SHOP_BUTTON_CANCEL, /* the quantity dialog's Cancel, and the enlarge rows' cancel button */
};

/* A button of the shop with one cell: a press lights it (SHOP_BUTTON_PRESSED), and when the
 * touch ends on it it reports itself to the owner (ShopMain::button_choose). */
struct ShopButtonWidget : MenuWidget {
    ShopButtonWidget(const char *tiles_path, const char *palette_path, const char *cells_path,
                     const char *anims_path, ShopMain *owner, ShopButtonKind kind, s16 x, s16 y,
                     s16 touch_dx, s16 touch_dy, s16 touch_width, s16 touch_height, u8 z);
    ShopButtonWidget(void *tiles, void *palette, void *cells, void *anims, const char *tiles_name,
                     const char *palette_name, const char *cells_name, const char *anims_name,
                     ShopMain *owner, ShopButtonKind kind, s16 x, s16 y, s16 touch_dx, s16 touch_dy,
                     s16 touch_width, s16 touch_height, u8 z);
    virtual ~ShopButtonWidget();
    virtual bool update();       /* draw the cell */
    virtual void render();       /* none */
    virtual void press();        /* the press begins */
    virtual void outside();      /* the press is dropped */
    virtual void not_touching(); /* report a pressed button to the owner */

    void release();                 /* the cell */
    void enabled_set(int enabled);  /* SHOP_BUTTON_DISABLED */
    void pressed_set(bool pressed); /* SHOP_BUTTON_PRESSED and the cell's sequence */

    ShopMain *owner;
    Cell *cell;
    ShopButtonKind kind;
    u8 widget_flags;   /* ShopButtonState bits */
    bool keep_buffers; /* Cell::release's keep_buffers: 0 from files, 1 from data in memory */
};
IOH_CHECK_OFFSET(ShopButtonWidget, owner, 0x10);
IOH_CHECK_OFFSET(ShopButtonWidget, cell, 0x14);
IOH_CHECK_OFFSET(ShopButtonWidget, kind, 0x18);
IOH_CHECK_OFFSET(ShopButtonWidget, widget_flags, 0x1C);
IOH_CHECK_OFFSET(ShopButtonWidget, keep_buffers, 0x1D);
IOH_CHECK_SIZE(ShopButtonWidget, 0x20);

#endif /* IOH_SHOP_BUTTON_WIDGET_HPP */
