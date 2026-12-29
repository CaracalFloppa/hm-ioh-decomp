/* Msg: one line or page of message text, typed out token by token as glyph sprites (or into the sub
 * screen's text layer). MessageManager::create_msg and create_text make one.
 *
 * Each frame update reads as many tokens as the pace allows: an '@' control code is obeyed
 * (control_code), anything else is drawn at the pen (glyph_add). A code can insert another string,
 * which is read to its end before the text goes on. */
#ifndef IOH_MSG_H
#define IOH_MSG_H

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"

/* Flag bits. */
#define MSG_ALIVE 0x001    /* set by the constructor; 0 = released */
#define MSG_FINISHED 0x002 /* end of text (advance) */
#define MSG_BUFFERED 0x004 /* render into the font buffer instead of glyph sprites (sprites == 0) */
#define MSG_HIDDEN 0x008   /* set_visible(0) */
#define MSG_WAITING 0x010  /* MSG_CONTROL_WAIT or set_waiting; is_waiting */
#define MSG_PAUSED 0x020   /* set with MSG_WAITING; stops update */
#define MSG_FAST 0x040     /* show up to MSG_FAST_TOKENS tokens a frame (fast_forward, modes 3/4) */
#define MSG_INSERTING 0x080 /* reading the inserted string (insert_text) */
#define MSG_SOUND 0x100     /* a sound with every glyph (set_sound) */

#define MSG_FAST_TOKENS 0x40 /* MSG_FAST: the tokens shown in one frame at most */

/* The text's '@' control codes (Msg::control_code): '@' and a character in one big-endian
 * halfword, as Font::text_token_decode reads them. */
#define MSG_CONTROL(c) (('@' << 8) | (c))
/* The 0 bytes after the constructor's copy of the text: one 2-byte token's worth. */
#define MSG_TEXT_END_ZEROS TEXT_CONTROL_BYTES
enum MsgControl {
    MSG_CONTROL_NEWLINE = MSG_CONTROL('n'),
    MSG_CONTROL_WAIT = MSG_CONTROL('w'),     /* wait for the player */
    MSG_CONTROL_PAGE = MSG_CONTROL('p'),     /* drop the glyphs, the pen back to the anchor */
    MSG_CONTROL_NOT_FAST = MSG_CONTROL('s'), /* ends MSG_FAST */
    /* MessageManager's slots 0..3 */
    MSG_CONTROL_SLOT_0 = MSG_CONTROL('!'),
    MSG_CONTROL_SLOT_1 = MSG_CONTROL('#'),
    MSG_CONTROL_SLOT_2 = MSG_CONTROL('$'),
    MSG_CONTROL_SLOT_3 = MSG_CONTROL('%'),
    /* the game state's names */
    MSG_CONTROL_PLAYER_NAME = MSG_CONTROL('l'),
    MSG_CONTROL_CHILD_NAME = MSG_CONTROL('c'),
    MSG_CONTROL_RANCH_NAME = MSG_CONTROL('f'),
    MSG_CONTROL_NICKNAME = MSG_CONTROL('m'),
    MSG_CONTROL_ISLAND_NAME = MSG_CONTROL('i'),
    MSG_CONTROL_RANCHER_TITLE = MSG_CONTROL('t'),
    /* the text color */
    MSG_CONTROL_COLOR_DEFAULT = MSG_CONTROL('0'),
    MSG_CONTROL_COLOR_1 = MSG_CONTROL('1'),
    MSG_CONTROL_COLOR_2 = MSG_CONTROL('2'),
    /* no effect in Msg */
    MSG_CONTROL_H = MSG_CONTROL('h'),
    MSG_CONTROL_D = MSG_CONTROL('d'),
};

/* How a Msg shows its text (the constructor's `mode`: its switch sets the pacing). */
enum MsgMode {
    MSG_MODE_TYPED,      /* one token a frame */
    MSG_MODE_TYPED_SLOW, /* one token every other frame */
    MSG_MODE_TYPED_FAST, /* two tokens a frame */
    /* MSG_FAST, and the constructor runs update once: up to MSG_FAST_TOKENS tokens at once,
     * stopping at the first @w or @s */
    MSG_MODE_INSTANT,
    MSG_MODE_FAST, /* MSG_FAST from the first update */
};

struct Msg : ObjectNode {
    /* Copies `text` and places the pen at (x, y); `mode` a MsgMode; `color` is the default glyph
     * palette; `sprites` == 0 renders into the font buffer instead of glyph sprites. */
    Msg(const char *text, int x, int y, MsgMode mode, u8 color, u8 sprites);
    virtual ~Msg();
    virtual bool update(); /* paces the tokens */
    virtual void render(); /* submits the glyph sprites */
    /* A block of g_object_manager.pool[POOL_MSG] */
    static void *operator new(size_t size);

    void dispose();                  /* the glyphs (or font buffer), the text, the renderer */
    void set_visible(int visible);   /* 0 sets MSG_HIDDEN */
    void set_waiting(int on);        /* MSG_WAITING | MSG_PAUSED */
    void fast_forward();             /* MSG_FAST */
    void set_depth(int z);           /* every glyph's depth, kept for new glyphs */
    void set_position(int x, int y); /* moves the text so its anchor is (x, y) */
    void move_relative(int dx, int dy);
    void set_sound(int on); /* MSG_SOUND */
    bool is_waiting();
    bool is_finished();
    int text_width(); /* x from the first glyph to the last */
    u16 glyph_count_get();
    int anchor_y_get();
    void advance();                     /* one token: a control code or a glyph */
    int next_token();                   /* from the inserted string or the text */
    void control_code();                /* the '@' codes */
    void glyph_add();                   /* the token as a glyph sprite or into the buffer */
    void insert_text(const char *text); /* a substitution ahead of the rest */
    int insert_token_next();            /* one token of the inserted string */

    Font *font;              /* its own renderer */
    CellSprite *glyphs[320]; /* the glyphs of the page, `count` of them */
    char *text;              /* a heap copy of the text */
    char *cursor;            /* the next token in the text */
    s16 token;               /* the token just read: its glyph, or a MsgControl */
    u8 token_len;            /* and its kind (TextTokenKind) */
    s16 anchor_x;            /* where each line starts */
    s16 anchor_y;            /* the first line's top */
    s16 pen_x;               /* where the next glyph goes */
    s16 pen_y;
    s8 delay;         /* the frames to wait between two tokens; below 0, -delay tokens a frame */
    s8 timer;         /* the frames waited so far */
    u16 count;        /* the glyphs drawn on this page */
    u8 depth;         /* the glyphs' depth */
    u8 color_default; /* the color MSG_CONTROL_COLOR_DEFAULT goes back to */
    u8 color;         /* the next glyph's palette (FontColor) */
    char insert_buf[320]; /* the inserted string, and what was left of the one before */
    char *insert;         /* the next token in insert_buf */
    u16 text_flags;       /* MSG_* bits */
};

IOH_CHECK_OFFSET(Msg, font, 0x014);
IOH_CHECK_OFFSET(Msg, glyphs, 0x018);
IOH_CHECK_OFFSET(Msg, text, 0x518);
IOH_CHECK_OFFSET(Msg, cursor, 0x51C);
IOH_CHECK_OFFSET(Msg, token, 0x520);
IOH_CHECK_OFFSET(Msg, token_len, 0x522);
IOH_CHECK_OFFSET(Msg, anchor_x, 0x524);
IOH_CHECK_OFFSET(Msg, anchor_y, 0x526);
IOH_CHECK_OFFSET(Msg, pen_x, 0x528);
IOH_CHECK_OFFSET(Msg, pen_y, 0x52A);
IOH_CHECK_OFFSET(Msg, delay, 0x52C);
IOH_CHECK_OFFSET(Msg, timer, 0x52D);
IOH_CHECK_OFFSET(Msg, count, 0x52E);
IOH_CHECK_OFFSET(Msg, depth, 0x530);
IOH_CHECK_OFFSET(Msg, color_default, 0x531);
IOH_CHECK_OFFSET(Msg, color, 0x532);
IOH_CHECK_OFFSET(Msg, insert_buf, 0x533);
IOH_CHECK_OFFSET(Msg, insert, 0x674);
IOH_CHECK_OFFSET(Msg, text_flags, 0x678);
IOH_CHECK_SIZE(Msg, 0x67C);

#endif /* IOH_MSG_H */
