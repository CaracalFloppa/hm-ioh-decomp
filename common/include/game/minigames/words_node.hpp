/* words_node.hpp: the words of src/game/minigames/words_node.cpp that cross the screen. */
#ifndef IOH_WORDS_NODE_H
#define IOH_WORDS_NODE_H

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"

#include "system/objects/object_node.hpp"

/* WordsNode::state: the words' scroll in, hold and scroll out; before its first update, not
 * started. */
enum WordsState {
    WORDS_SCROLL_IN,
    WORDS_HOLD,
    WORDS_SCROLL_OUT,
    WORDS_NOT_STARTED,
};

/* A line of words that crosses the screen at a minigame's start (WORDS_*) and end (END_*): one
 * animated cell that scrolls in from the right, holds for two seconds and scrolls out to the left,
 * which starts the minigame's next step. create builds it in one of the current Minigame's pools
 * (words_pool). Once the minigame has finished, a touch press during the hold or after it ends the
 * words at once. */
struct WordsNode : ObjectNode {
    /* The cell's four files, and the cell's width in pixels. */
    WordsNode(const char *tiles, const char *cells, const char *anims, const char *palette,
              int width);
    virtual ~WordsNode();
    virtual bool update(); /* always 1 */
    virtual void render();
    void get_pos(int *x, int *y); /* the cell's position */
    /* The words, in pool `pool` of the current minigame. */
    static WordsNode *create(int pool, const char *tiles, const char *cells, const char *anims,
                             const char *palette, int width);
    static void *operator new(size_t size); /* a block of words_pool */
    void create_cell(const char *tiles, const char *cells, const char *anims, const char *palette);
    void release_cell();
    void place_cell();  /* at x, halfway down the screen */
    void submit_cell(); /* onto the widget list */

    /* The states (state, a WordsState): enter, update and leave each. */
    void enter_state();
    void update_state();
    void leave_state();
    void set_state(int next); /* leave, switch, enter */
    /* Starts right of the screen, with the finish sound once the minigame has finished. */
    void enter_scroll_in();
    void update_scroll_in();   /* to the middle, then hold */
    void leave_scroll_in();    /* empty */
    void enter_hold();         /* two seconds; a finished minigame allows the touch skip */
    void update_hold();        /* then scroll out */
    void leave_hold();         /* empty */
    void enter_scroll_out();   /* empty */
    void update_scroll_out();  /* to x -width/2, then leave */
    void leave_scroll_out();   /* the minigame's next step */
    bool scroll_to(int limit); /* one step to the left; 1 once at `limit` */
    static int current_pool(); /* words_pool */

    s32 state; /* a WordsState */
    CellHandle cell;
    s32 x;          /* pixels */
    s32 width;      /* the cell's width */
    s32 timer;      /* the hold's frames left */
    bool skippable; /* a touch press ends the words, without the scroll-out */
};
IOH_CHECK_OFFSET(WordsNode, state, 0x14);
IOH_CHECK_OFFSET(WordsNode, cell, 0x18);
IOH_CHECK_OFFSET(WordsNode, x, 0x1C);
IOH_CHECK_OFFSET(WordsNode, width, 0x20);
IOH_CHECK_OFFSET(WordsNode, timer, 0x24);
IOH_CHECK_OFFSET(WordsNode, skippable, 0x28);
IOH_CHECK_SIZE(WordsNode, 0x2C);

/* The pool create is building in (-1 = none), read by current_pool. */
extern int words_pool;

#endif /* IOH_WORDS_NODE_H */
