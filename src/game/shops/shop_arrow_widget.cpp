/* shop_arrow_widget.cpp: the shop's arrow button ShopArrowWidget
 * (game/shops/shop_arrow_widget.hpp). */
#include "game/shops/shop_arrow_widget.hpp"

#include "game/shops/ShopMain.hpp"

#include "system/input/input.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShopArrowWidget::ShopArrowWidget(const char *tiles_path, const char *palette_path,
                                 const char *cells_path, const char *anims_path, ShopMain *owner,
                                 ShopArrowKind kind, int x, int y, s16 touch_dx, s16 touch_dy,
                                 s16 touch_width, s16 touch_height, u8 z)
{
    this->owner = owner;
    cell = 0;
    this->kind = kind;
    widget_flags = 0;
    cell = cell_create_files(tiles_path, palette_path, cells_path, anims_path, (short)x, (short)y);
    cell->set_depth(z);
    sequence_set(this->kind, 0);
    this->owner->touch_get()->row_add(this, (short)(x + touch_dx), (short)(y + touch_dy),
                                      touch_width & 0xff, touch_height & 0xff, 1);
    widget_flags = SHOP_ARROW_BUILT;
    keep_buffers = 0;
}

ShopArrowWidget::ShopArrowWidget(void *tiles, void *palette, void *cells, void *anims,
                                 const char *tiles_name, const char *palette_name,
                                 const char *cells_name, const char *anims_name, ShopMain *owner,
                                 ShopArrowKind kind, int x, int y, s16 touch_dx, s16 touch_dy,
                                 s16 touch_width, s16 touch_height, u8 z)
{
    this->owner = owner;
    cell = 0;
    this->kind = kind;
    widget_flags = 0;
    cell = cell_create_data_animated(tiles, palette, cells, anims, tiles_name, palette_name,
                                     cells_name, anims_name, (short)x, (short)y);
    cell->set_depth(z);
    sequence_set(this->kind, 0);
    this->owner->touch_get()->row_add(this, (short)(x + touch_dx), (short)(y + touch_dy),
                                      touch_width & 0xff, touch_height & 0xff, 1);
    widget_flags = SHOP_ARROW_BUILT;
    keep_buffers = 1;
}

ShopArrowWidget::~ShopArrowWidget()
{
    release();
}

void ShopArrowWidget::release()
{
    if (widget_flags == 0)
        return;
    Cell::release(cell, keep_buffers);
    cell = 0;
    widget_flags = 0;
}

bool ShopArrowWidget::update()
{
    if ((widget_flags & SHOP_ARROW_HIDDEN) != 0)
        return true;
    WidgetList::instance()->add(cell);
    return true;
}

void ShopArrowWidget::render()
{
    if ((widget_flags & SHOP_ARROW_HIDDEN) != 0)
        return;
}

void ShopArrowWidget::visible_set(int visible)
{
    if (visible)
        widget_flags &= ~SHOP_ARROW_HIDDEN;
    else
        widget_flags |= SHOP_ARROW_HIDDEN;
}

void ShopArrowWidget::enabled_set(int enabled)
{
    if (enabled)
        widget_flags &= ~SHOP_ARROW_DISABLED;
    else
        widget_flags |= SHOP_ARROW_DISABLED;
}

void ShopArrowWidget::pressed_set(int pressed)
{
    sequence_set(kind, pressed);
}

ShopArrowKind ShopArrowWidget::kind_get()
{
    return kind;
}

bool ShopArrowWidget::is_visible()
{
    return !(widget_flags & SHOP_ARROW_HIDDEN);
}

void ShopArrowWidget::press()
{
    if ((widget_flags & SHOP_ARROW_DISABLED) != 0)
        return;
    sequence_set(kind, 1);
    if ((g_touch_flags & TOUCH_PRESSED) != 0 || (g_touch_flags & TOUCH_REPEAT) != 0)
        owner->arrow_press(this);
}

void ShopArrowWidget::outside()
{
    sequence_set(kind, 0);
}

void ShopArrowWidget::not_touching()
{
    sequence_set(kind, 0);
}

void ShopArrowWidget::sequence_set(ShopArrowKind kind, int pressed)
{
    if (kind == SHOP_ARROW_UP)
        cell->sequence_set((unsigned short)pressed);
    else
        cell->sequence_set((unsigned short)(pressed + SHOP_ARROW_SEQUENCES));
}
