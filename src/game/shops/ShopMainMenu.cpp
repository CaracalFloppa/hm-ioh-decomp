/* ShopMainMenu.cpp: one row of the shop's item menu, ShopMainMenu (game/shops/ShopMainMenu.hpp):
 * its construction from a stock line, the layout and looks, the getters the shop screen reads and
 * the touch handlers. */
#include "game/shops/ShopMainMenu.hpp"

#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <extras.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/shops/ShopMain.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The daily grade of the food and goods rows (the constructor): each of quality, size and freshness
 * is SHOP_DAILY_GRADE_MIN plus (seed * its multiplier) % SHOP_DAILY_GRADE_SPAN, 150..180 (rank B to
 * A). The seed is (line + 1) * (day + 1) * (weather + 1); `line` is the row's place in the shop's
 * list. For a line + 1 that is a multiple of the span (Chocolate, Fried Noodle and Vegetable Juice)
 * line + SHOP_DAILY_SEED_RESCUE is used. */
#define SHOP_DAILY_GRADE_MIN 150
#define SHOP_DAILY_GRADE_SPAN 31
#define SHOP_DAILY_SEED_RESCUE 7
#define SHOP_DAILY_QUALITY_MULTIPLIER 17
#define SHOP_DAILY_SIZE_MULTIPLIER 29
#define SHOP_DAILY_FRESHNESS_MULTIPLIER 37

// --------------------
// TYPES
// --------------------

/* A look's frame animation and font color. */
struct ShopRowColors {
    u8 frame_sequence;
    u8 text_color;
};
/* An offset from the row's position. */
struct ShopRowOffset {
    s16 x, y;
};
/* A row's parts, by shop_row_offsets. */
enum ShopRowPart {
    SHOP_ROW_FRAME,
    SHOP_ROW_NAME,
    SHOP_ROW_ICON,
    SHOP_ROW_PRICE,
    SHOP_ROW_EXTRA,
    SHOP_ROW_CURSOR,
    SHOP_ROW_PARTS
};

// --------------------
// DATA
// --------------------

/* The looks' frame animations and font colors. */
static const ShopRowColors shop_row_looks[SHOP_ROW_LOOKS] = {
    /* SHOP_ROW_LOOK_IDLE */ {0, FONT_MENU_YELLOW},
    /* SHOP_ROW_LOOK_BUILDING */ {1, FONT_BLUE02},
    /* SHOP_ROW_LOOK_ROAD_OR_FURNITURE */ {2, FONT_GREEN},
    /* SHOP_ROW_LOOK_FOCUSED */ {3, FONT_RED},
};
/* Where each part lies from the row's x and y. */
static const ShopRowOffset shop_row_offsets[SHOP_ROW_PARTS] = {
    /* SHOP_ROW_FRAME */ {0, 0},
    /* SHOP_ROW_NAME */ {-100, -8},
    /* SHOP_ROW_ICON */ {-112, 0},
    /* SHOP_ROW_PRICE */ {96, -8},
    /* SHOP_ROW_EXTRA */ {104, -8},
    /* SHOP_ROW_CURSOR */ {0, 0},
};

// --------------------
// FUNCTIONS
// --------------------

/* Build a row for one stock line: the price (times the Wonderful slots for a tool's row), the
 * cursor cell, the item icon, the touch rectangle and the row's grades. */
ShopMainMenu::ShopMainMenu(ShopMain *owner, XbbTable *gfx_table, ShopStockIndex index, int item_id,
                           ShopStockEntry stock_entry, int x, int y, u8 z)
{
    int icon_item_id;
    int grade_seed;

    this->owner = owner;
    this->gfx_table = gfx_table;
    name_text = 0;
    price_text = 0;
    extra_text = 0;
    frame = 0;
    cursor = 0;
    item_gfx = 0;
    icon = 0;
    price = 0;
    this->index = index;
    this->item_id = item_id;
    this->stock_entry = stock_entry;
    this->z = z;
    widget_flags = 0;
    this->x = x;
    this->y = y;

    switch (this->stock_entry.category) {
    case SHOP_CATEGORY_BUILDING:
        this->idle_look = SHOP_ROW_LOOK_BUILDING;
        break;
    case SHOP_CATEGORY_ROAD:
    case SHOP_CATEGORY_FURNITURE:
        this->idle_look = SHOP_ROW_LOOK_ROAD_OR_FURNITURE;
        break;
    default:
        this->idle_look = SHOP_ROW_LOOK_IDLE;
        break;
    }

    switch (this->index) {
    case SHOP_STOCK_SICKLE:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_SICKLE_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_SICKLE_SLOTS);
        break;
    case SHOP_STOCK_HOE:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_HOE_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_HOE_SLOTS);
        break;
    case SHOP_STOCK_AXE:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_AXE_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_AXE_SLOTS);
        break;
    case SHOP_STOCK_HAMMER:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_HAMMER_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_HAMMER_SLOTS);
        break;
    case SHOP_STOCK_WATERING_CAN:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_WATERING_CAN_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_WATERING_CAN_SLOTS);
        break;
    case SHOP_STOCK_BRUSH:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_BRUSH_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_BRUSH_SLOTS);
        break;
    case SHOP_STOCK_MILKER:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_MILKER_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_MILKER_SLOTS);
        break;
    case SHOP_STOCK_CLIPPER:
        this->price =
            this->stock_entry.price * GameState::instance()->stat_get(STAT_SHOP_CLIPPER_SLOTS);
        this->wonderful_slots = GameState::instance()->stat_get(STAT_SHOP_CLIPPER_SLOTS);
        break;
    case SHOP_STOCK_BUY_CHICKEN:
    case SHOP_STOCK_SELL_CHICKEN:
    case SHOP_STOCK_BUY_COW:
    case SHOP_STOCK_SELL_COW:
    case SHOP_STOCK_BUY_SHEEP:
    case SHOP_STOCK_SELL_SHEEP:
    case SHOP_STOCK_LUMBER:
    case SHOP_STOCK_STONE:
    case SHOP_STOCK_GOLD_LUMBER:
    default:
        this->price = this->stock_entry.price;
        this->wonderful_slots = 0;
        break;
    }

    look_set(idle_look);

    {
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            this->gfx_table->data_by_name("shop_choice_cursor.NCBR"));
        NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
            this->gfx_table->data_by_name("shop_choice_cursor.NCLR"));
        NNSG2dBinaryFileHeader *cells = static_cast<NNSG2dBinaryFileHeader *>(
            this->gfx_table->data_by_name("shop_choice_cursor.NCER"));
        NNSG2dBinaryFileHeader *anims = static_cast<NNSG2dBinaryFileHeader *>(
            this->gfx_table->data_by_name("shop_choice_cursor.NANR"));
        cursor = cell_create_data_animated(tiles, palette, cells, anims, "shop_choice_cursor.NCBR",
                                           "shop_choice_cursor.NCLR", "shop_choice_cursor.NCER",
                                           "shop_choice_cursor.NANR",
                                           (short)(this->x + shop_row_offsets[SHOP_ROW_CURSOR].x),
                                           (short)(this->y + shop_row_offsets[SHOP_ROW_CURSOR].y));
    }
    cursor->set_depth(this->z);

    item_gfx = new ("ShopMainMenu.cpp(174)") XbbArcManager("rom/pics/item/item.bin");

    icon_item_id = -1;
    if (this->item_id != -1) {
        icon_item_id = this->item_id;
    } else if (this->index == SHOP_STOCK_MEDIUM_RUCKSACK ||
               this->index == SHOP_STOCK_BIG_RUCKSACK) {
        icon_item_id = (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0)
                           ? ITEM_RUCKSACK_MALE
                           : ITEM_RUCKSACK_FEMALE;
    }
    if (icon_item_id != -1) {
        NNSG2dBinaryFileHeader *cells = static_cast<NNSG2dBinaryFileHeader *>(
            item_gfx->segment((unsigned short)(icon_item_id * ITEM_ICON_SEGMENTS)));
        NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
            item_gfx->segment((unsigned short)(icon_item_id * ITEM_ICON_SEGMENTS + 1)));
        icon = item_icon_sprite_create(icon_item_id, cells, palette,
                                       (short)(this->x + shop_row_offsets[SHOP_ROW_ICON].x),
                                       (short)(this->y + shop_row_offsets[SHOP_ROW_ICON].y), 0, 0);
        icon->set_depth(this->z);
    }

    this->owner->touch_get()->row_add(this, (short)(this->x - 0x7f), (short)(this->y - 4), 0xff, 16,
                                      1);

    if (this->item_id == ITEM_LUMBER || this->item_id == ITEM_MATERIAL_STONE ||
        this->item_id == ITEM_GOLD_LUMBER) { /* no grade */
        grade.quality = 0;
        grade.size = 0;
        grade.freshness = 0;
    } else if ((unsigned int)(this->stock_entry.category - SHOP_CATEGORY_FOOD) <=
               SHOP_CATEGORY_GOODS - SHOP_CATEGORY_FOOD) {
        GameState *game = GameState::instance();
        int day;
        int weather;
        grade_seed = this->index + 1;
        if (grade_seed % SHOP_DAILY_GRADE_SPAN == 0) {
            grade_seed = this->index + SHOP_DAILY_SEED_RESCUE;
        }
        day = game_date_to_day_index(&game->date);
        weather = game->weather_day_get(0);
        /* BUG: the rescue covers only the line's factor. When day + 1 is a multiple of 31 (day
         * index 30, 61, 92 ...: Summer 1 of Year 1, then every 31 days), so is the seed, and every
         * food and goods row grades 150 / 150 / 150, the lowest, that day. */
        grade_seed = grade_seed * ((day + 1) * (weather + 1));
        grade.quality = grade_seed * SHOP_DAILY_QUALITY_MULTIPLIER % SHOP_DAILY_GRADE_SPAN +
                        SHOP_DAILY_GRADE_MIN;
        grade.size =
            grade_seed * SHOP_DAILY_SIZE_MULTIPLIER % SHOP_DAILY_GRADE_SPAN + SHOP_DAILY_GRADE_MIN;
        grade.freshness = grade_seed * SHOP_DAILY_FRESHNESS_MULTIPLIER % SHOP_DAILY_GRADE_SPAN +
                          SHOP_DAILY_GRADE_MIN;
    } else {
        grade.quality = 0;
        grade.size = 0;
        grade.freshness = 0;
    }
    widget_flags |= SHOP_ROW_BUILT;
}

ShopMainMenu::~ShopMainMenu()
{
    release();
}

/* Release the cells and the icon, retire the texts, delete the icon bank. */
void ShopMainMenu::release()
{
    if (widget_flags == 0) {
        return;
    }
    if (frame != 0) {
        Cell::release(frame, 1);
    }
    if (cursor != 0) {
        Cell::release(cursor, 1);
    }
    if (icon != 0) {
        CellSprite::destroy(icon);
    }
    if (name_text != 0) {
        name_text->release = 1;
    }
    if (price_text != 0) {
        price_text->release = 1;
    }
    if (extra_text != 0) {
        extra_text->release = 1;
    }
    delete item_gfx;
    widget_flags = 0;
}

/* Draw the cursor while the row is focused. */
bool ShopMainMenu::update()
{
    if ((widget_flags & SHOP_ROW_HIDDEN) != 0) {
        return true;
    }
    if ((widget_flags & SHOP_ROW_FOCUSED) != 0) {
        WidgetList::instance()->add(cursor);
    }
    return true;
}

/* Draw the frame and the item icon. */
void ShopMainMenu::render()
{
    if ((widget_flags & SHOP_ROW_HIDDEN) != 0) {
        return;
    }
    if (frame != 0) {
        WidgetList::instance()->add(frame);
    }
    if (icon != 0) {
        BillboardDrawList::instance()->submit(icon);
    }
}

/* Place every part of the row at x,y and move its touch rectangle. */
void ShopMainMenu::position_set(int x, int y)
{
    if (frame != 0) {
        frame->set_position((short)(x + shop_row_offsets[SHOP_ROW_FRAME].x),
                            (short)(y + shop_row_offsets[SHOP_ROW_FRAME].y));
    }
    if (cursor != 0) { /* the cursor lies where the frame does */
        cursor->set_position((short)(x + shop_row_offsets[SHOP_ROW_FRAME].x),
                             (short)(y + shop_row_offsets[SHOP_ROW_FRAME].y));
    }
    if (name_text != 0) {
        name_text->set_position(x + shop_row_offsets[SHOP_ROW_NAME].x,
                                y + shop_row_offsets[SHOP_ROW_NAME].y);
    }
    if (price_text != 0) {
        price_text->set_position(x + shop_row_offsets[SHOP_ROW_PRICE].x -
                                     ((price_text->glyph_count_get() - 1) << 3),
                                 y + shop_row_offsets[SHOP_ROW_PRICE].y);
    }
    if (extra_text != 0) {
        extra_text->set_position(x + shop_row_offsets[SHOP_ROW_EXTRA].x,
                                 y + shop_row_offsets[SHOP_ROW_EXTRA].y);
    }
    if (icon != 0) {
        icon->set_position((short)(x + shop_row_offsets[SHOP_ROW_ICON].x),
                           (short)(y + shop_row_offsets[SHOP_ROW_ICON].y));
    }
    rect_set((short)(x - 0x7f), (short)(y - 4), 0xff, 16);
    this->x = x;
    this->y = y;
}

/* Move the row by a screen-space delta. */
void ShopMainMenu::move(int dx, int dy)
{
    position_set(x + dx, y + dy);
}

/* Show or hide the three texts; a hidden row is not drawn (SHOP_ROW_HIDDEN). */
void ShopMainMenu::visible_set(int visible)
{
    if (name_text != 0)
        name_text->set_visible(visible);
    if (price_text != 0)
        price_text->set_visible(visible);
    if (extra_text != 0)
        extra_text->set_visible(visible);
    if (visible != 0)
        widget_flags &= ~SHOP_ROW_HIDDEN;
    else
        widget_flags |= SHOP_ROW_HIDDEN;
}

/* Enable or disable the row's touch handlers (SHOP_ROW_DISABLED). */
void ShopMainMenu::enabled_set(int enabled)
{
    if (enabled != 0)
        widget_flags &= ~SHOP_ROW_DISABLED;
    else
        widget_flags |= SHOP_ROW_DISABLED;
}

/* SHOP_ROW_LOOK_FOCUSED with the focused and confirmed bits, or back to the idle look. */
void ShopMainMenu::focus_set(int focused)
{
    if (focused != 0) {
        look_set(SHOP_ROW_LOOK_FOCUSED);
        widget_flags |= (SHOP_ROW_FOCUSED | SHOP_ROW_CONFIRMED);
    } else {
        look_set(idle_look);
        widget_flags &= ~(SHOP_ROW_FOCUSED | SHOP_ROW_CONFIRMED);
    }
}

int ShopMainMenu::y_get()
{
    return y;
}

/* The stock line's index in ShopMain::stock. */
ShopStockIndex ShopMainMenu::index_get()
{
    return index;
}

int ShopMainMenu::item_id_get()
{
    return item_id;
}

/* The row item's quality, size and freshness, returned by value. */
ShopItemGrade ShopMainMenu::grade_get()
{
    return grade;
}

/* The stock line, whose name the label shows. */
char *ShopMainMenu::name_get()
{
    return stock_entry.name;
}

/* One of the row's costs, by ShopRowColumn. */
int ShopMainMenu::column_get(ShopRowColumn column)
{
    int value = 0;
    switch (column) {
    case SHOP_COLUMN_PRICE:
        value = price;
        break;
    case SHOP_COLUMN_MATERIALS:
        value = stock_entry.material_count;
        break;
    case SHOP_COLUMN_MATERIALS_PRICE:
        value = stock_entry.materials_price;
        break;
    }
    return value;
}

u8 ShopMainMenu::wonderful_slots_get()
{
    return wonderful_slots;
}

/* Focused or confirmed. */
bool ShopMainMenu::is_focused()
{
    return (widget_flags & (SHOP_ROW_FOCUSED | SHOP_ROW_CONFIRMED)) != 0;
}

/* The first tap focuses the row and shows its item in the upper screen's panel; a second confirms
 * it. */
void ShopMainMenu::press()
{
    u8 state;
    if ((widget_flags & SHOP_ROW_DISABLED) != 0)
        return;
    if (!press_gate())
        return;
    state = widget_flags;
    if ((state & SHOP_ROW_FOCUSED) == 0) {
        owner->row_choose(this);
        look_set(SHOP_ROW_LOOK_FOCUSED);
        widget_flags |= SHOP_ROW_FOCUSED;
    } else if ((state & SHOP_ROW_CONFIRMED) == 0) {
        widget_flags = state | SHOP_ROW_CONFIRMED;
    }
}

/* The touch moved off the row: back to the idle look. */
void ShopMainMenu::outside()
{
    if ((widget_flags & SHOP_ROW_DISABLED) != 0)
        return;
    if ((widget_flags & SHOP_ROW_FOCUSED) == 0)
        return;
    look_set(idle_look);
    widget_flags &= ~(SHOP_ROW_FOCUSED | SHOP_ROW_CONFIRMED);
}

/* Released on a confirmed row: report it (ShopMain::row_choose). */
void ShopMainMenu::not_touching()
{
    if ((widget_flags & SHOP_ROW_DISABLED) != 0)
        return;
    if ((widget_flags & SHOP_ROW_CONFIRMED) == 0)
        return;
    owner->row_choose(this);
}

/* Build the frame cell if needed, then set its animation for the look and rebuild the name and
 * price texts. An accessory shows its Orichalc as the price; a building, a road or a price of -1
 * shows none. */
void ShopMainMenu::look_set(ShopRowLook look)
{
    char text[UINT_TEXT_SIZE] = {0};
    u8 color;
    if (frame == 0) {
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu02.NCBR"));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu02.NCLR"));
        NNSG2dBinaryFileHeader *cells =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu02.NCER"));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("shop_menu02.NANR"));
        frame = cell_create_data_animated(
            tiles, palette, cells, anims, "shop_menu02.NCBR", "shop_menu02.NCLR",
            "shop_menu02.NCER", "shop_menu02.NANR", (short)(x + shop_row_offsets[SHOP_ROW_FRAME].x),
            (short)(y + shop_row_offsets[SHOP_ROW_FRAME].y));
        frame->set_depth(z);
    }
    frame->set_position((short)(x + shop_row_offsets[SHOP_ROW_FRAME].x),
                        (short)(y + shop_row_offsets[SHOP_ROW_FRAME].y));
    frame->sequence_set(shop_row_looks[look].frame_sequence);
    if (name_text != 0)
        name_text->release = 1;
    color = shop_row_looks[look].text_color;
    name_text = MessageManager::instance()->create_text(
        stock_entry.name, x + shop_row_offsets[SHOP_ROW_NAME].x,
        y + shop_row_offsets[SHOP_ROW_NAME].y, MSG_MODE_INSTANT, color, 1);
    name_text->set_depth(z);
    {
        int amount =
            (stock_entry.category == SHOP_CATEGORY_ACCESSORY) ? stock_entry.material_count : price;
        int digit_count;
        if (amount < 0)
            return;
        if (stock_entry.category == SHOP_CATEGORY_BUILDING)
            return;
        if (stock_entry.category == SHOP_CATEGORY_ROAD)
            return;
        if (price_text != 0)
            price_text->release = 1;
        itoa(amount, text, 10);
        digit_count = strlen(text);
        price_text = MessageManager::instance()->create_text(
            text, x + shop_row_offsets[SHOP_ROW_PRICE].x - ((digit_count - 1) << 3),
            y + shop_row_offsets[SHOP_ROW_PRICE].y, MSG_MODE_INSTANT, color, 1);
        price_text->set_depth(z);
        if (extra_text != 0)
            extra_text->release = 1;
    }
}
