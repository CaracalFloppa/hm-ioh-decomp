/* ShisanSyushiLabel.hpp: a row of the balance sheet's day list. The list is in
 * ui/assets_book/shisan_syushi_list.hpp. */
#ifndef IOH_SHISANSYUSHILABEL_HPP
#define IOH_SHISANSYUSHILABEL_HPP

#include "common/types.h"

struct Cell;
struct CellSprite;
struct FontNode;
struct ShisanSyushiList;

/* A row's two columns (amounts, marks), its day number's digits (ones, tens) and the marks' looks:
 * the larger amount's column gets its mark. */
enum SyushiColumn { SYUSHI_INCOME, SYUSHI_EXPENSE, SYUSHI_COLUMNS };
#define SYUSHI_DAY_DIGITS 2
#define SYUSHI_TENS_FIRST_DAY 9 /* the record index of day 10, the first with a tens digit */
/* The row's layout (pixels): amounts and marks a column step apart, the digits right to left from
 * the ones, the rows a row step apart from the first. */
#define SYUSHI_AMOUNT_X 112
#define SYUSHI_AMOUNT_STEP 104
#define SYUSHI_MARK_X 88
#define SYUSHI_MARK_STEP 105
#define SYUSHI_DIGIT_X 19
#define SYUSHI_DIGIT_WIDTH 8
#define SYUSHI_LABEL_FIRST_Y 75
#define SYUSHI_LABEL_ROW_HEIGHT 24
enum SyushiMark { SYUSHI_MARK_NONE, SYUSHI_MARK_INCOME_AHEAD, SYUSHI_MARK_EXPENSE_AHEAD };

/* List row: one recorded day. */
struct ShisanSyushiLabel {
    ShisanSyushiLabel(); /* array_create's new[] */
    virtual ~ShisanSyushiLabel();

    bool update(); /* the marks and digits, a slide step */
    void render();
    void init(ShisanSyushiList *list, int slot);
    void set_day(int day); /* number, amounts, marks */
    void slide_up_begin();
    void slide_down_begin();
    void y_above_set();
    void y_below_set();
    void visible_set(u8 visible);

    static int amount_x(SyushiColumn index);
    static int digit_x(int index);
    static int mark_x(int index);
    static int row_y(int index);

    static ShisanSyushiLabel *array_create(ShisanSyushiList *list);

    u8 visible;  /* visible_set */
    s8 day;      /* record index, 0-based */
    u8 slot;     /* row slot */
    s8 velocity; /* slide step (-9/+9) */
    s8 accel;    /* +/-2 */
    u8 timer;    /* slide frames (4) */
    s16 top_y;   /* row_y */
    ShisanSyushiList *list;
    FontNode *amounts[SYUSHI_COLUMNS]; /* income and expenses */
    Cell *marks[SYUSHI_COLUMNS];       /* the comparison marks */
    Cell *digits[SYUSHI_DAY_DIGITS];   /* the day number, ones and tens */
    CellSprite *background;            /* the row sprite */
};

IOH_CHECK_OFFSET(ShisanSyushiLabel, visible, 0x04);
IOH_CHECK_OFFSET(ShisanSyushiLabel, day, 0x05);
IOH_CHECK_OFFSET(ShisanSyushiLabel, slot, 0x06);
IOH_CHECK_OFFSET(ShisanSyushiLabel, velocity, 0x07);
IOH_CHECK_OFFSET(ShisanSyushiLabel, timer, 0x09);
IOH_CHECK_OFFSET(ShisanSyushiLabel, top_y, 0x0A);
IOH_CHECK_OFFSET(ShisanSyushiLabel, list, 0x0C);
IOH_CHECK_OFFSET(ShisanSyushiLabel, amounts, 0x10);
IOH_CHECK_OFFSET(ShisanSyushiLabel, marks, 0x18);
IOH_CHECK_OFFSET(ShisanSyushiLabel, digits, 0x20);
IOH_CHECK_OFFSET(ShisanSyushiLabel, background, 0x28);
IOH_CHECK_SIZE(ShisanSyushiLabel, 0x2C);

#endif
