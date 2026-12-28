/* MsgSelect: the talk box's list of choices. It slides up to six choices in (open), lets the
 * player pick one with the stylus (touch_update), and waits a moment before it reports the pick
 * (finish). MsgTalk owns one. */
#ifndef IOH_MSGSELECT_HPP
#define IOH_MSGSELECT_HPP

#include "common/types.h"

struct Msg;
struct CellSprite;

/* MsgSelect::select_flags' bits. */
enum MsgSelectFlag {
    MSG_SELECT_LAID_OUT = 0x02, /* layout placed the items: run runs the menu */
    MSG_SELECT_FINISHED = 0x04, /* an item was chosen and its wait is over (is_finished) */
};

/* MsgSelect::state: state_dispatch's three steps. */
enum MsgSelectState {
    MSG_SELECT_OPEN,   /* the items slide in (open) */
    MSG_SELECT_TOUCH,  /* the items take touches (touch_update) */
    MSG_SELECT_FINISH, /* a chosen item: the menu finishes (finish) */
};

#define MSG_SELECT_ITEMS 6          /* the choices a list holds */
#define MSG_SELECT_WIDE_GLYPHS 14   /* a choice longer than this takes the wide window (layout) */
#define MSG_SELECT_FINISH_FRAMES 30 /* finish's wait before the menu reports MSG_SELECT_FINISHED */
/* layout: the items' rows are MSG_SELECT_ROW_PITCH pixels apart, 2 more for each item fewer than
 * `max`; item i starts MSG_SELECT_SLIDE_FROM + i * MSG_SELECT_SLIDE_STAGGER pixels beside its place
 * (the even items to the left, the odd ones to the right), and open slides it in. */
#define MSG_SELECT_ROW_PITCH 32
#define MSG_SELECT_SLIDE_FROM 256
#define MSG_SELECT_SLIDE_STAGGER 85
#define MSG_SELECT_SLIDE_SPEED 24 /* pixels a frame */

/* One choice. */
struct MsgSelectItem {
    Msg *msg;          /* the text on screen */
    CellSprite *frame; /* the window round it */
    char *text;        /* a heap copy of the text, to draw it again in the other color */
    s16 x;             /* the window's center */
    s16 y;
    u8 pressed; /* the stylus is down on it: drawn red, a release here chooses it */
    u8 shown;   /* it has slid on screen (its sound has played) */
};

IOH_CHECK_OFFSET(MsgSelectItem, frame, 0x04);
IOH_CHECK_OFFSET(MsgSelectItem, text, 0x08);
IOH_CHECK_OFFSET(MsgSelectItem, x, 0x0C);
IOH_CHECK_OFFSET(MsgSelectItem, pressed, 0x10);
IOH_CHECK_OFFSET(MsgSelectItem, shown, 0x11);
IOH_CHECK_SIZE(MsgSelectItem, 0x14);

struct MsgSelect {
    MsgSelect();
    virtual ~MsgSelect();
    void reset();
    void clear_items();
    void run();
    void append(const char *text, int len);
    void layout(int x, int y, int max);
    bool is_finished();
    int cursor_get();
    void set_depth(u8 z);
    int item_x_get(int index);
    void frame_create(MsgSelectItem *item, int wide, int x, int y, int z, u8 red);
    void frame_set_pos(CellSprite *frame, int x, int y);
    void item_place(MsgSelectItem *item, int x, int y);
    bool item_hit_test(MsgSelectItem *item, int x, int y);
    void sprites_draw();
    void state_dispatch();
    void open();
    void touch_update();
    void finish();
    void item_select(MsgSelectItem *item, int selected);

    MsgSelectItem *items; /* MSG_SELECT_ITEMS of them */
    s32 wide;             /* a text is too long for the narrow window: all take the wide one */
    s32 state;            /* a MsgSelectState */
    u8 count;             /* items in use */
    u8 select_flags;      /* MsgSelectFlag bits */
    s8 cursor;            /* the chosen item */
    u8 depth;             /* the depth of the choices' text and frames */
    s16 x;                /* the list's center: the items slide to x */
    s16 y;
    s32 timer; /* the frames since the choice (finish) */
};

IOH_CHECK_OFFSET(MsgSelect, items, 0x04);
IOH_CHECK_OFFSET(MsgSelect, wide, 0x08);
IOH_CHECK_OFFSET(MsgSelect, state, 0x0C);
IOH_CHECK_OFFSET(MsgSelect, count, 0x10);
IOH_CHECK_OFFSET(MsgSelect, select_flags, 0x11);
IOH_CHECK_OFFSET(MsgSelect, depth, 0x13);
IOH_CHECK_OFFSET(MsgSelect, x, 0x14);
IOH_CHECK_OFFSET(MsgSelect, y, 0x16);
IOH_CHECK_OFFSET(MsgSelect, timer, 0x18);
IOH_CHECK_SIZE(MsgSelect, 0x1C);

#endif
