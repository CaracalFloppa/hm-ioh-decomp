/* TextWindow: the talk box's window. Its frame, its tail (the balloon's point, on the lower edge,
 * towards the left or the right speaker) and the skip arrow, shown while the message waits for a
 * button or a touch. MsgTalk (MsgTalk.hpp) owns one. */
#ifndef IOH_TEXT_WINDOW_H
#define IOH_TEXT_WINDOW_H

#include "common/types.h"

struct Cell;
struct CellSprite;

/* One part of the window: its tiles, palette, cells and animation files, its offset from
 * the window's position and its depth. */
struct TextWindowPart {
    const char *tiles;
    const char *palette;
    const char *cells;
    const char *anims;
    s16 x;
    s16 y;
    u8 z;
};

IOH_CHECK_SIZE(TextWindowPart, 0x18);

/* TextWindow::draw_flags */
#define TEXT_WINDOW_READY 0x01      /* the parts exist */
#define TEXT_WINDOW_SHOW_FRAME 0x02 /* draw the frame */
#define TEXT_WINDOW_SHOW_TAIL 0x04  /* draw the tail (when it is placed) */
#define TEXT_WINDOW_SHOW_SKIP 0x08  /* draw the skip arrow */

class TextWindow
{
  public:
    TextWindow(int x, int y);
    virtual ~TextWindow();
    void release(); /* delete the parts */
    void draw();
    void frame_visible(bool on);
    void tail_visible(bool on);
    void skip_arrow_visible_set(int on);
    void frame_depth_set(int z);
    void tail_depth_set(int z);
    void skip_depth_set(int z);
    void set_depth(int z);        /* every part's depth: its own plus `z` */
    void tail_side_set(int side); /* the tail towards the left (0) or right (1) speaker, -1 none */

    CellSprite *frame;
    CellSprite *tail;
    Cell *skip;
    s32 tail_side; /* 0 left, 1 right, -1 none */
    s16 x;
    s16 y;
    u8 draw_flags; /* TEXT_WINDOW_* bits */
};

IOH_CHECK_SIZE(TextWindow, 0x1C);

#endif /* IOH_TEXT_WINDOW_H */
