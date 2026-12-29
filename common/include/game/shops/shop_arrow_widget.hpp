/* shop_arrow_widget.hpp: The shop's arrow button ShopArrowWidget. Its sibling is
 * ShopButtonWidget (shop_button_widget.hpp). */
#ifndef IOH_SHOP_ARROW_WIDGET_HPP
#define IOH_SHOP_ARROW_WIDGET_HPP

#include "common/types.h"

#include "ui/menu_widget.hpp"

struct Cell;
struct ShopMain;

/* ShopArrowWidget::kind: which way the arrow points (the constructors' int). */
enum ShopArrowKind {
    SHOP_ARROW_UP,   /* the list one row up, a digit's step up */
    SHOP_ARROW_DOWN, /* the list one row down, a digit's step down */
};
/* A kind's sequences in the cell's animation: plain and pressed, the up arrow's first. */
#define SHOP_ARROW_SEQUENCES 2

/* ShopArrowWidget::widget_flags' bits. */
enum ShopArrowState {
    SHOP_ARROW_BUILT = 0x01,    /* the cells exist (the constructors) */
    SHOP_ARROW_DISABLED = 0x02, /* enabled_set(0): the touch handlers ignore it */
    SHOP_ARROW_HIDDEN = 0x04,   /* visible_set(0): not drawn */
};

/* An arrow button of the shop: the list's up and down arrows, and the four that step the
 * quantity's digits (ShopMain::widgets_create). A touch on it shows its pressed sequence and
 * hands it to ShopMain::arrow_press. */
struct ShopArrowWidget : MenuWidget {
    ShopArrowWidget(const char *tiles_path, const char *palette_path, const char *cells_path,
                    const char *anims_path, ShopMain *owner, ShopArrowKind kind, int x, int y,
                    s16 touch_dx, s16 touch_dy, s16 touch_width, s16 touch_height, u8 z);
    ShopArrowWidget(void *tiles, void *palette, void *cells, void *anims, const char *tiles_name,
                    const char *palette_name, const char *cells_name, const char *anims_name,
                    ShopMain *owner, ShopArrowKind kind, int x, int y, s16 touch_dx, s16 touch_dy,
                    s16 touch_width, s16 touch_height, u8 z);
    virtual ~ShopArrowWidget();
    virtual bool update(); /* draw the cell unless hidden */
    virtual void render(); /* none */
    virtual void press();
    virtual void outside();      /* the plain sequence */
    virtual void not_touching(); /* the plain sequence */

    void release();                /* the cell, once */
    void visible_set(int visible); /* SHOP_ARROW_HIDDEN */
    void enabled_set(int enabled); /* SHOP_ARROW_DISABLED */
    void pressed_set(int pressed);
    ShopArrowKind kind_get();
    bool is_visible();
    void sequence_set(ShopArrowKind kind, int pressed); /* the kind's animation, plain or pressed */

    ShopMain *owner;
    Cell *cell;
    ShopArrowKind kind;
    u32 unk_1C;        /* no code touches it */
    u8 widget_flags;   /* ShopArrowState bits */
    bool keep_buffers; /* Cell::release's keep_buffers: 0 from files, 1 from data in memory */
};
IOH_CHECK_OFFSET(ShopArrowWidget, owner, 0x10);
IOH_CHECK_OFFSET(ShopArrowWidget, cell, 0x14);
IOH_CHECK_OFFSET(ShopArrowWidget, kind, 0x18);
IOH_CHECK_OFFSET(ShopArrowWidget, widget_flags, 0x20);
IOH_CHECK_OFFSET(ShopArrowWidget, keep_buffers, 0x21);
IOH_CHECK_SIZE(ShopArrowWidget, 0x24);

#endif /* IOH_SHOP_ARROW_WIDGET_HPP */
