/* DiaryButton.hpp: the save/load screen's Yes/No buttons. */
#ifndef IOH_DIARYBUTTON_HPP
#define IOH_DIARYBUTTON_HPP

#include "common/types.h"

#include "system/save/save_data.hpp"
#include "system/sprite/cell.hpp"

#include "ui/menu_widget.hpp"

struct DiaryScreen;
struct TouchManagerRow;

struct FontNode;

/* DiaryButton::index. */
enum DiaryButtonIndex { DIARY_BUTTON_YES, DIARY_BUTTON_NO, DIARY_BUTTON_COUNT };

/* DiaryButton::touch_state, also the cell's sequence and the text's look (text_y, text_style). */
enum DiaryButtonState {
    DIARY_BUTTON_IDLE = 1,
    DIARY_BUTTON_PRESSED = 2,
};

/* The buttons' layout (pixels): each button's center x, the cell's y, the text's y (2 px lower
 * while pressed), a character's width, and the touch rectangle (centered on the button). */
#define DIARY_YES_X 72
#define DIARY_NO_X 184
#define DIARY_BUTTON_Y 160
#define DIARY_TEXT_Y 152
#define DIARY_TEXT_Y_PRESSED 154
/* The text's style (FontManager::add_text's color) while idle and while pressed. */
#define DIARY_TEXT_STYLE_IDLE 0
#define DIARY_TEXT_STYLE_PRESSED 1
#define DIARY_CHAR_WIDTH 8
#define DIARY_TOUCH_Y 146
#define DIARY_TOUCH_W 74
#define DIARY_TOUCH_H 29

/* One Yes/No confirmation button of the save/load screen; array_create builds both. A
 * MenuWidget: pressing it shows the pressed text and color, releasing it inside selects it
 * (DiaryScreen reads tapped_get), sliding outside restores it. */
struct DiaryButton : MenuWidget {
    DiaryButton(); /* the pair's new[] */
    virtual ~DiaryButton();
    virtual bool update(); /* queue the cell, return true */
    virtual void press();
    virtual void outside();
    virtual void not_touching(); /* released inside: tapped */
    void init(struct DiaryScreen *owner, int index);
    void build_text(int state);
    bool tapped_get();
    static DiaryButton *array_create(struct DiaryScreen *owner);
    static u8 button_x(int index); /* DIARY_YES_X, DIARY_NO_X */
    static u8 text_x(u8 index, const char *text);
    static u8 text_y(int state);
    static u8 text_style(int state);

    u8 index;       /* a DiaryButtonIndex */
    bool tapped;    /* set when released inside */
    u8 touch_state; /* a DiaryButtonState */
    struct DiaryScreen *owner;
    Cell *cell;
    struct TouchManagerRow *touch_row;
    FontNode *text;
};
IOH_CHECK_OFFSET(DiaryButton, owner, 0x14);
IOH_CHECK_OFFSET(DiaryButton, index, 0x0E);
IOH_CHECK_OFFSET(DiaryButton, tapped, 0x0F);
IOH_CHECK_OFFSET(DiaryButton, touch_state, 0x10);
IOH_CHECK_OFFSET(DiaryButton, cell, 0x18);
IOH_CHECK_OFFSET(DiaryButton, touch_row, 0x1C);
IOH_CHECK_OFFSET(DiaryButton, text, 0x20);
IOH_CHECK_SIZE(DiaryButton, 0x24);

#endif
