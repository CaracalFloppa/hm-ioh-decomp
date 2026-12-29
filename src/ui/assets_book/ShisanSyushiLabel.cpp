/* ShisanSyushiLabel.cpp: one row of the day list on the balance sheet (assets book):
 * the day number, the day's income and expenses and the marks comparing them, sliding one row per
 * scroll step.
 *
 * The class is in ui/assets_book/ShisanSyushiLabel.hpp, the day list in
 * ui/assets_book/shisan_syushi_list.hpp.
 */
#include "ui/assets_book/ShisanSyushiLabel.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"

#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_syushi_list.hpp"
#include "ui/assets_book/ShisanSyushi.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanSyushiLabel::ShisanSyushiLabel()
{
    int i;
    visible = 1;
    timer = 0;
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        amounts[i] = 0;
    }
}

/* The marks, the digits, the row sprite and the amounts. */
ShisanSyushiLabel::~ShisanSyushiLabel()
{
    int i;
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        Cell::release(marks[i], 1);
    }
    for (i = 0; i < SYUSHI_DAY_DIGITS; i++) {
        Cell::release(digits[i], 1);
    }
    CellSprite::destroy(background);
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        if (amounts[i] != 0) {
            amounts[i]->deactivate();
        }
    }
}

/* Queue a visible row's marks and day digits (the tens from day 10) and, while a
 * slide runs, move the row one step; the last step tells the list. */
bool ShisanSyushiLabel::update()
{
    int i;
    WidgetList *widgets;
    int step;
    if (visible == 0) {
        return true;
    }
    widgets = WidgetList::instance();
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        widgets->add(marks[i]);
    }
    widgets->add(digits[0]);
    if (day >= SYUSHI_TENS_FIRST_DAY) {
        widgets->add(digits[1]);
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    step = velocity;
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        marks[i]->y += step << FX32_SHIFT;
    }
    for (i = 0; i < SYUSHI_DAY_DIGITS; i++) {
        digits[i]->y += step << FX32_SHIFT;
    }
    background->rect.y += velocity;
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        if (amounts[i] != 0) {
            amounts[i]->y_move(velocity);
        }
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
    }
    return true;
}

/* Render a visible row's background. */
void ShisanSyushiLabel::render()
{
    if (visible == 0) {
        return;
    }
    BillboardDrawList::instance()->submit(background);
}

/* The rows of `list`, one per day, at most SYUSHI_LIST_ROWS. */
ShisanSyushiLabel *ShisanSyushiLabel::array_create(ShisanSyushiList *list)
{
    int count;
    int i;
    ShisanSyushiLabel *rows;
    count = list->count_get();
    rows = new ("ShisanSyushiLabel.cpp(204)") ShisanSyushiLabel[count];
    for (i = 0; i < count; i++) {
        rows[i].init(list, i);
    }
    return rows;
}

/* The init's files: the comparison marks, the day digits and the row sprite. */
static const char *s_mark_files[CELL_FILE_KIND_COUNT] = {
    /* CELL_FILE_TILES */ "syushi_money_color.NCBR",
    /* CELL_FILE_PALETTE */ "syushi_money_color.NCLR",
    /* CELL_FILE_CELLS */ "syushi_money_color.NCER",
    /* CELL_FILE_ANIMS */ "syushi_money_color.NANR",
};
static const char *s_digit_files[CELL_FILE_KIND_COUNT] = {
    /* CELL_FILE_TILES */ "syushi_day_counter.NCBR",
    /* CELL_FILE_PALETTE */ "syushi_day_counter.NCLR",
    /* CELL_FILE_CELLS */ "syushi_day_counter.NCER",
    /* CELL_FILE_ANIMS */ "syushi_day_counter.NANR",
};
static TileFiles s_background_files = {"syushi_01.NCBR", "syushi_00.NCLR"};

/* Row `slot` of `list`: its position, the two comparison marks, the two day
 * digits and the row sprite. */
void ShisanSyushiLabel::init(ShisanSyushiList *list, int slot)
{
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *mark_data[CELL_FILE_KIND_COUNT];
    NNSG2dBinaryFileHeader *digit_data[CELL_FILE_KIND_COUNT];
    unsigned int i;
    int j;

    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->page_get()->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(mark_data); i++) {
        mark_data[i] =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_mark_files[i]));
    }
    for (j = 0; j < SYUSHI_COLUMNS; j++) {
        marks[j] = cell_create_data_animated(
            mark_data[CELL_FILE_TILES], mark_data[CELL_FILE_PALETTE], mark_data[CELL_FILE_CELLS],
            mark_data[CELL_FILE_ANIMS], s_mark_files[CELL_FILE_TILES],
            s_mark_files[CELL_FILE_PALETTE], s_mark_files[CELL_FILE_CELLS],
            s_mark_files[CELL_FILE_ANIMS], mark_x(j), top_y);
        marks[j]->set_depth(2);
    }
    for (i = 0; i < ARRAY_COUNT(digit_data); i++) {
        digit_data[i] =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_digit_files[i]));
    }
    {
        s16 y = top_y - 3;
        s16 dx = 0;
        int k;
        for (k = 0; k < SYUSHI_DAY_DIGITS; k++) {
            digits[k] = cell_create_data_animated(
                digit_data[CELL_FILE_TILES], digit_data[CELL_FILE_PALETTE],
                digit_data[CELL_FILE_CELLS], digit_data[CELL_FILE_ANIMS],
                s_digit_files[CELL_FILE_TILES], s_digit_files[CELL_FILE_PALETTE],
                s_digit_files[CELL_FILE_CELLS], s_digit_files[CELL_FILE_ANIMS], digit_x(k) + dx, y);
            digits[k]->set_depth(3);
        }
    }
    background =
        sprite_create_screen_named(gfx_table->data_by_name(s_background_files.tiles),
                                   gfx_table->data_by_name(s_background_files.palette), 18, top_y,
                                   s_background_files.tiles, s_background_files.palette, 0, 0);
    background->set_depth(2);
}

/* Show day `day`: its number, its income and expenses, and the marks and text
 * colors that compare them. */
void ShisanSyushiLabel::set_day(int day)
{
    FontManager *fonts;
    LedgerEntry *record;
    int i;
    int number;
    u8 income_color;
    u8 expense_color;
    u16 income_mark;
    u16 expense_mark;
    this->day = day;
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        if (amounts[i] != 0) {
            amounts[i]->deactivate();
            amounts[i] = 0;
        }
    }
    for (i = 0; i < SYUSHI_COLUMNS; i++) {
        marks[i]->y = top_y << FX32_SHIFT;
    }
    for (i = 0; i < SYUSHI_DAY_DIGITS; i++) {
        digits[i]->y = (top_y - 3) << FX32_SHIFT;
    }
    background->rect.y = top_y;
    number = this->day + 1;
    digits[0]->sequence_set(number % 10);
    digits[1]->sequence_set(number / 10);
    fonts = list->page_get()->fonts_get();
    record = GameState::instance()->ledger_day(this->day);
    if (record->income > record->expense) {
        income_color = FONT_BLUE;
        income_mark = SYUSHI_MARK_INCOME_AHEAD;
        expense_color = FONT_MENU_WHITE;
        expense_mark = SYUSHI_MARK_NONE;
    } else if (record->income < record->expense) {
        income_color = FONT_MENU_WHITE;
        expense_color = FONT_RED;
        expense_mark = SYUSHI_MARK_EXPENSE_AHEAD;
        income_mark = SYUSHI_MARK_NONE;
    } else {
        income_color = FONT_MENU_WHITE;
        income_mark = SYUSHI_MARK_NONE;
        expense_color = FONT_MENU_WHITE;
        expense_mark = SYUSHI_MARK_NONE;
    }
    amounts[SYUSHI_INCOME] =
        fonts->add_number(record->income, (u8)amount_x(SYUSHI_INCOME), 0, 3, 1, income_color);
    amounts[SYUSHI_EXPENSE] =
        fonts->add_number(record->expense, (u8)amount_x(SYUSHI_EXPENSE), 0, 3, 1, expense_color);
    amounts[SYUSHI_INCOME]->y_set(top_y);
    amounts[SYUSHI_EXPENSE]->y_set(top_y);
    marks[SYUSHI_INCOME]->sequence_set(income_mark);
    marks[SYUSHI_EXPENSE]->sequence_set(expense_mark);
}

/* Slide up one row (four frames). */
void ShisanSyushiLabel::slide_up_begin()
{
    velocity = -9;
    accel = 2;
    timer = 4;
}

/* Slide down one row (four frames). */
void ShisanSyushiLabel::slide_down_begin()
{
    velocity = 9;
    accel = -2;
    timer = 4;
}

/* Put the row above the first visible one. */
void ShisanSyushiLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Put the row below the last visible one. */
void ShisanSyushiLabel::y_below_set()
{
    top_y = row_y(SYUSHI_LIST_VISIBLE);
}

/* Show or hide the row. */
void ShisanSyushiLabel::visible_set(u8 visible)
{
    this->visible = visible;
}

/* The x of amount `index`. */
int ShisanSyushiLabel::amount_x(SyushiColumn index)
{
    return index * SYUSHI_AMOUNT_STEP + SYUSHI_AMOUNT_X;
}

/* The x of digit `index` (0 the ones), leftward. */
int ShisanSyushiLabel::digit_x(int index)
{
    return SYUSHI_DIGIT_X - index * SYUSHI_DIGIT_WIDTH;
}

/* The x of mark `index`. */
int ShisanSyushiLabel::mark_x(int index)
{
    return index * SYUSHI_MARK_STEP + SYUSHI_MARK_X;
}

/* The position of row `index`. */
int ShisanSyushiLabel::row_y(int index)
{
    return index * SYUSHI_LABEL_ROW_HEIGHT + SYUSHI_LABEL_FIRST_Y;
}
