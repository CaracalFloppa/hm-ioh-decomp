/* Staffroll.hpp: the credits screen (SCENE_STAFFROLL). Its rows scroll up over the title's logo;
 * each owns one line's text (MSG_BANK_STAFF_ROLL; the text ends at a ":End" line, and a "-" line
 * is blank). */
#ifndef IOH_STAFFROLL_HPP
#define IOH_STAFFROLL_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/text/Msg.hpp"

/* One row of the credits. */
struct StaffrollRow {
    Msg *text;
    u8 stops;        /* 1 = a closing line: stops at target_y */
    s32 target_y;    /* where it stops */
    s32 hold_frames; /* frames it still stands there (from STAFFROLL_CLOSING_HOLD) */
    bool present;    /* the row is in use */
};

/* After the credits' first ":End" the roll goes on from this message of MSG_BANK_STAFF_ROLL (the
 * closing lines, up to the second ":End"). */
#define STAFFROLL_CLOSING_FIRST_LINE 1000

/* Staffroll::progress_flags' bits. */
enum StaffrollProgress {
    /* the text has ended and every row has left: the credits are over (is_done) */
    STAFFROLL_DONE = 0x01,
    /* past the first ":End": the closing lines (from STAFFROLL_CLOSING_FIRST_LINE) stop on screen,
     * one under another, and hold */
    STAFFROLL_CLOSING = 0x02,
    STAFFROLL_TEXT_ENDED = 0x04, /* past the second ":End": no more lines spawn */
};

/* The credits screen, an ObjectNode that keeps ObjectNode's vblank. SceneRequest::screen_create
 * makes it (SCENE_STAFFROLL). */
struct Staffroll : ObjectNode {
    Staffroll(); /* clears the rows and the counters */
    virtual ~Staffroll();
    virtual bool update();                  /* always 1 */
    virtual void render();                  /* nothing */
    static void *operator new(size_t size); /* a block of POOL_STAFFROLL */

    void rows_release_all();
    bool is_done();
    void row_spawn();
    void rows_animate();
    int row_free_index();
    void row_drop(int index);
    void finish_if_empty();

    StaffrollRow rows[14];  /* the lines on screen */
    s32 spawn_countdown;    /* updates to the next line, from STAFFROLL_SPAWN_WAIT */
    s32 next_line;          /* the next MSG_BANK_STAFF_ROLL message */
    u8 progress_flags;      /* StaffrollProgress bits */
    s32 closing_line_index; /* from 0, one for each closing line */
};

IOH_CHECK_OFFSET(Staffroll, rows, 0x014);
IOH_CHECK_OFFSET(Staffroll, spawn_countdown, 0x12C);
IOH_CHECK_OFFSET(Staffroll, next_line, 0x130);
IOH_CHECK_OFFSET(Staffroll, progress_flags, 0x134);
IOH_CHECK_OFFSET(Staffroll, closing_line_index, 0x138);
IOH_CHECK_SIZE(Staffroll, 0x13C);
IOH_CHECK_OFFSET(StaffrollRow, text, 0x00);
IOH_CHECK_OFFSET(StaffrollRow, stops, 0x04);
IOH_CHECK_OFFSET(StaffrollRow, target_y, 0x08);
IOH_CHECK_OFFSET(StaffrollRow, hold_frames, 0x0C);
IOH_CHECK_OFFSET(StaffrollRow, present, 0x10);
IOH_CHECK_SIZE(StaffrollRow, 0x14);

#endif
