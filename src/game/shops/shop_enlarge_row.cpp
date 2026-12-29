/* shop_enlarge_row.cpp: one row of the shop's enlarge list, ShopEnlargeRow
 * (game/shops/shop_enlarge_row.hpp). */
#include "game/shops/shop_enlarge_row.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "game/shops/ShopMain.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/touch_manager_row.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// DATA
// --------------------

/* The cell's and the text's offsets from the row position. */
static const s16 cell_text_offsets[] = {0, 0, -100, -8};

// --------------------
// FUNCTIONS
// --------------------

ShopEnlargeRow::ShopEnlargeRow(ShopMain *owner, XbbTable *gfx_table, ShopEnlargeEntry index,
                               ShopEnlargeRecord record, int x, int y, u8 z)
{
    this->owner = owner;
    this->gfx_table = gfx_table;
    cell = 0;
    text = 0;
    this->index = index;
    this->record = record;
    this->z = z;
    widget_flags = 0;
    touch_row = 0;
    this->x = x;
    this->y = y;
    look_set(0);
    touch_row =
        this->owner->touch_get()->row_add(this, (short)(x - 0x6f), (short)(y - 8), 223, 16, 1);
    widget_flags |= SHOP_ENLARGE_ROW_BUILT;
}

ShopEnlargeRow::~ShopEnlargeRow()
{
    release();
}

void ShopEnlargeRow::release()
{
    if (widget_flags == 0)
        return;
    Cell::release(cell, 1);
    text->release = 1;
    touch_row->deactivate();
    widget_flags = 0;
}

bool ShopEnlargeRow::update()
{
    return true;
}

void ShopEnlargeRow::render()
{
    if ((widget_flags & SHOP_ENLARGE_ROW_HIDDEN) != 0)
        return;
    WidgetList::instance()->add(cell);
}

void ShopEnlargeRow::visible_set(int visible)
{
    text->set_visible(visible);
    if (visible)
        widget_flags &= ~SHOP_ENLARGE_ROW_HIDDEN;
    else
        widget_flags |= SHOP_ENLARGE_ROW_HIDDEN;
}

void ShopEnlargeRow::focus_set(int focused)
{
    if (focused) {
        look_set(1);
        widget_flags |= (SHOP_ENLARGE_ROW_FOCUSED | SHOP_ENLARGE_ROW_CONFIRMED);
    } else {
        look_set(0);
        widget_flags &= ~(SHOP_ENLARGE_ROW_FOCUSED | SHOP_ENLARGE_ROW_CONFIRMED);
    }
}

int ShopEnlargeRow::index_get()
{
    return index;
}

int ShopEnlargeRow::material_count_get()
{
    return record.material_count;
}

int ShopEnlargeRow::column_get(ShopEnlargeColumn column)
{
    int result = 0;

    switch (column) {
    case SHOP_ENLARGE_PRICE_LUMBER:
        result = record.prices[SHOP_ENLARGE_PRICE_LUMBER];
        break;
    case SHOP_ENLARGE_PRICE_MATERIAL_STONE:
        result = record.prices[SHOP_ENLARGE_PRICE_MATERIAL_STONE];
        break;
    case SHOP_ENLARGE_PRICE_GOLD_LUMBER:
        result = record.prices[SHOP_ENLARGE_PRICE_GOLD_LUMBER];
        break;
    case SHOP_ENLARGE_PRICE_MYTHIC_STONE:
        result = record.prices[SHOP_ENLARGE_PRICE_MYTHIC_STONE];
        break;
    case SHOP_ENLARGE_PRICE_OWN_MATERIAL:
        result = record.prices[SHOP_ENLARGE_PRICE_OWN_MATERIAL];
        break;
    }
    return result;
}

void ShopEnlargeRow::enabled_set(int enabled)
{
    if (enabled)
        widget_flags &= ~SHOP_ENLARGE_ROW_DISABLED;
    else
        widget_flags |= SHOP_ENLARGE_ROW_DISABLED;
}

bool ShopEnlargeRow::is_focused()
{
    return (widget_flags & (SHOP_ENLARGE_ROW_FOCUSED | SHOP_ENLARGE_ROW_CONFIRMED)) != 0;
}

void ShopEnlargeRow::press()
{
    u8 state;

    if ((widget_flags & SHOP_ENLARGE_ROW_DISABLED) != 0)
        return;
    if (!press_gate())
        return;
    state = widget_flags;
    if ((state & SHOP_ENLARGE_ROW_FOCUSED) == 0) {
        look_set(1);
        owner->enlarge_row_choose(this);
        widget_flags |= SHOP_ENLARGE_ROW_FOCUSED;
    } else if ((state & SHOP_ENLARGE_ROW_CONFIRMED) == 0) {
        widget_flags = state | SHOP_ENLARGE_ROW_CONFIRMED;
    }
}

void ShopEnlargeRow::outside()
{
    if ((widget_flags & SHOP_ENLARGE_ROW_DISABLED) != 0)
        return;
    if ((widget_flags & SHOP_ENLARGE_ROW_FOCUSED) == 0)
        return;
    look_set(0);
    widget_flags &= ~(SHOP_ENLARGE_ROW_FOCUSED | SHOP_ENLARGE_ROW_CONFIRMED);
}

void ShopEnlargeRow::not_touching()
{
    if ((widget_flags & SHOP_ENLARGE_ROW_DISABLED) != 0)
        return;
    if ((widget_flags & SHOP_ENLARGE_ROW_CONFIRMED) == 0)
        return;
    owner->enlarge_row_choose(this);
}

void ShopEnlargeRow::look_set(u16 look)
{
    u8 color;

    if (cell == 0) {
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu06.NCBR"));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu05.NCLR"));
        NNSG2dBinaryFileHeader *cells =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu06.NCER"));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu06.NANR"));

        cell = cell_create_data_animated(tiles, palette, cells, anims, "shop_menu06.NCBR",
                                         "shop_menu05.NCLR", "shop_menu06.NCER", "shop_menu06.NANR",
                                         (short)(x + cell_text_offsets[0]),
                                         (short)(y + cell_text_offsets[1]));
        cell->set_depth(z);
    }
    cell->set_position((short)(x + cell_text_offsets[0]), (short)(y + cell_text_offsets[1]));
    cell->sequence_set(look);
    if (text != 0)
        text->release = 1;
    color = (look != 0) ? FONT_RED : FONT_MENU_YELLOW;
    text = MessageManager::instance()->create_text(record.label, x + cell_text_offsets[2],
                                                   y + cell_text_offsets[3], MSG_MODE_INSTANT,
                                                   color, 1);
    text->set_depth(z);
}
