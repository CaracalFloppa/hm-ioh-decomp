/* shop_button_widget.cpp: the shop's button ShopButtonWidget
 * (game/shops/shop_button_widget.hpp). */
#include "game/shops/shop_button_widget.hpp"

#include "game/shops/ShopMain.hpp"

#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShopButtonWidget::ShopButtonWidget(const char *tiles_path, const char *palette_path,
                                   const char *cells_path, const char *anims_path, ShopMain *owner,
                                   ShopButtonKind kind, s16 x, s16 y, s16 touch_dx, s16 touch_dy,
                                   s16 touch_width, s16 touch_height, u8 z)
{
    this->owner = owner;
    cell = 0;
    this->kind = kind;
    widget_flags = 0;
    cell = cell_create_files(tiles_path, palette_path, cells_path, anims_path, x, y);
    cell->sequence_set(0);
    cell->set_depth(z);
    this->owner->touch_get()->row_add(this, (short)(x + touch_dx), (short)(y + touch_dy),
                                      touch_width & 0xff, touch_height & 0xff, 1);
    widget_flags |= SHOP_BUTTON_BUILT;
    keep_buffers = 0;
}

ShopButtonWidget::ShopButtonWidget(void *tiles, void *palette, void *cells, void *anims,
                                   const char *tiles_name, const char *palette_name,
                                   const char *cells_name, const char *anims_name, ShopMain *owner,
                                   ShopButtonKind kind, s16 x, s16 y, s16 touch_dx, s16 touch_dy,
                                   s16 touch_width, s16 touch_height, u8 z)
{
    /* widget_flags is not cleared here, unlike in the other constructor: besides
     * SHOP_BUTTON_BUILT it starts with whatever the heap block held. */
    this->owner = owner;
    cell = 0;
    this->kind = kind;
    cell = cell_create_data_animated(tiles, palette, cells, anims, tiles_name, palette_name,
                                     cells_name, anims_name, x, y);
    cell->sequence_set(0);
    cell->set_depth(z);
    this->owner->touch_get()->row_add(this, (short)(x + touch_dx), (short)(y + touch_dy),
                                      touch_width & 0xff, touch_height & 0xff, 1);
    widget_flags |= SHOP_BUTTON_BUILT;
    keep_buffers = 1;
}

ShopButtonWidget::~ShopButtonWidget()
{
    release();
}

void ShopButtonWidget::release()
{
    if (cell == 0)
        return;
    Cell::release(cell, keep_buffers);
    cell = 0;
}

bool ShopButtonWidget::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

void ShopButtonWidget::render()
{
}

void ShopButtonWidget::enabled_set(int enabled)
{
    if (enabled)
        widget_flags &= ~SHOP_BUTTON_DISABLED;
    else
        widget_flags |= SHOP_BUTTON_DISABLED;
}

void ShopButtonWidget::pressed_set(bool pressed)
{
    if (pressed)
        widget_flags |= SHOP_BUTTON_PRESSED;
    else
        widget_flags &= ~SHOP_BUTTON_PRESSED;
    cell->sequence_set(pressed);
}

void ShopButtonWidget::press()
{
    if ((widget_flags & SHOP_BUTTON_DISABLED) != 0)
        return;
    if (!press_gate())
        return;
    if ((widget_flags & SHOP_BUTTON_PRESSED) != 0)
        return;
    widget_flags |= SHOP_BUTTON_PRESSED;
    cell->sequence_set(1);
}

void ShopButtonWidget::outside()
{
    u8 state = widget_flags;

    if ((state & SHOP_BUTTON_DISABLED) != 0)
        return;
    if ((state & SHOP_BUTTON_PRESSED) == 0)
        return;
    widget_flags = state & ~SHOP_BUTTON_PRESSED;
    cell->sequence_set(0);
}

void ShopButtonWidget::not_touching()
{
    if ((widget_flags & SHOP_BUTTON_DISABLED) != 0)
        return;
    cell->sequence_set(0);
    if ((widget_flags & SHOP_BUTTON_PRESSED) == 0)
        return;
    owner->button_choose(this);
}
