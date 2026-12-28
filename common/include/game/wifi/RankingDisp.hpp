/* RankingDisp.hpp: the Wi-Fi mode's rankings: a list of five records in four columns, and a
 * record's or the player's own ranks. The WifiGame scene makes it. */
#ifndef IOH_RANKINGDISP_HPP
#define IOH_RANKINGDISP_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/cell.hpp"

struct CellSprite;
struct WifiGame;

/* One ranked-row text cell, filled by quality_cell_format: a blank template, the
 * two-letter grade, the localized "Rank " label and a 3-digit value. */
struct RankingQualityCell {
    u8 quality_rank[2]; /* "D ", "C ", "B ", "A ", "S " */
    u8 label[11];       /* localized "Rank "/"Rang "/"Grd " ... */
    u8 digits[3];       /* the 3-digit value, left blank-padded */
};

/* RankingDisp::shown_parts: the parts update and render draw (active_set clears them). */
enum RankingShown {
    RANKING_SHOW_TABS = 0x01, /* the four column tabs (ranking01) */
    /* the scroll arrows (ranking03), each while the window can move */
    RANKING_SHOW_UP_ARROW = 0x02,
    RANKING_SHOW_DOWN_ARROW = 0x04,
    RANKING_SHOW_TITLE = 0x08, /* the title plate, the detail page's row plates and message frame */
    RANKING_SHOW_CROWNS = 0x10, /* the crowns of places 1 to 3 (ranking02) */
    RANKING_SHOW_ROWS = 0x20    /* the list rows: their plates, taps and the record frame */
};

/* format_number's style bits. */
enum RankingNumberStyle {
    RANKING_NUMBER_FULL_WIDTH = 0x01, /* two-byte digits and blank */
    RANKING_NUMBER_ZERO_PAD = 0x02    /* leading zeros instead of blanks */
};

/* RankingDisp::column: the four tabs. Their texts are Fixed, Past, Current and My Ranks; their
 * images (s_column_images) carry the developers' names. */
enum RankingColumn {
    RANKING_COLUMN_REGULAR,   /* ranking_itumono: stats 0-4 */
    RANKING_COLUMN_LAST_WEEK, /* ranking_zensyuu: the week already ranked (last_week_stats_fill) */
    RANKING_COLUMN_THIS_WEEK, /* ranking_konsyuu: the week being collected (rank_week_stats_fill) */
    RANKING_COLUMN_MY_RANKS,  /* ranking_jibun: the player's ranks in every stat */
    RANKING_COLUMN_COUNT,
};

/* The list page's rows (RANKING_TOUCH_LIST_ROW_0 ..: row_id, row_text, icon) and the detail pages'
 * rows (RANKING_TOUCH_DETAIL_ROW_0 ..: a window on the records, first_record the first). */
#define RANKING_LIST_ROWS 5
#define RANKING_DETAIL_ROWS 3

/* The row plates' pictures (s_column_images): one set per list column but the player's ranks
 * (row_plates, RANKING_LIST_ROWS each), then one per detail page (detail_plates,
 * RANKING_DETAIL_ROWS each). */
enum RankingImage {
    RANKING_PLATE_REGULAR,
    RANKING_PLATE_LAST_WEEK,
    RANKING_PLATE_THIS_WEEK,
    RANKING_PLATE_REGULAR_DETAIL,
    RANKING_PLATE_LAST_WEEK_DETAIL,
    RANKING_PLATE_MY_RANKS,
    RANKING_PLATE_COUNT,
};
/* RankingDisp::row_plates (the list columns' images, RANKING_LIST_ROWS each) and detail_plates (the
 * detail pages'). */
#define RANKING_ROW_PLATES (RANKING_PLATE_REGULAR_DETAIL * RANKING_LIST_ROWS)
#define RANKING_DETAIL_PLATES                                                                      \
    ((RANKING_PLATE_COUNT - RANKING_PLATE_REGULAR_DETAIL) * RANKING_DETAIL_ROWS)
#define RANKING_BG_SPRITES 4 /* ranking_bg00..03.NCBR */

/* The tabs' and the scroll arrows' looks (ranking01.NANR / ranking03.NANR sequences,
 * Cell::sequence_set): two per tab or arrow, plain then pressed (the chosen tab, a touched
 * arrow). */
enum RankingButtonLook {
    RANKING_LOOK_NORMAL,
    RANKING_LOOK_SELECTED,
    RANKING_LOOK_COUNT,
};

/* Places 1 to RANKING_CROWNS get a mark on the detail rows (ranking02.NANR's sequences, place -
 * 1). */
#define RANKING_CROWNS 3

/* A held scroll arrow moves the window again every RANKING_SCROLL_REPEAT_FRAMES + 1 frames; a
 * touched arrow keeps its pressed look for RANKING_ARROW_PRESSED_FRAMES. */
#define RANKING_SCROLL_REPEAT_FRAMES 8
#define RANKING_ARROW_PRESSED_FRAMES 9

/* format_number's widths: a grid place (" --" when none), a grade cell's value
 * (RankingQualityCell::digits), the player's rank ("-----" past 99999) and a score. */
#define RANKING_PLACE_WIDTH 3
#define RANKING_QUALITY_WIDTH 3
#define RANKING_RANK_WIDTH 5
#define RANKING_SCORE_WIDTH 10
/* A ranking text row's layout, in characters after its name (summary_row_build) or its label
 * (record_row_build): quality_cell_format's grade cell is RANKING_QUALITY_CELL_SIZE wide (the
 * grade, the rank label, then the value right-aligned at its end); the value's units start at the
 * units column, the grade cell or the score just before them. */
#define RANKING_QUALITY_TEXT_SIZE 2 /* a grade: "D " .. "S " */
#define RANKING_QUALITY_CELL_SIZE 16
#define RANKING_SUMMARY_NAME_COLUMN 6 /* a summary row's name, after the place */
#define RANKING_SUMMARY_UNITS_COLUMN 32
#define RANKING_DETAIL_UNITS_COLUMN 30

/* RankingDisp::detail_mode: which touch rectangles touch_hit tests. */
enum RankingDetailMode {
    RANKING_DETAIL_NONE,     /* the list page: RANKING_TOUCH_TAB_REGULAR .. RANKING_TOUCH_RETURN */
    RANKING_DETAIL_SUMMARY,  /* a record's summary: RANKING_TOUCH_RETURN .. */
    RANKING_DETAIL_MY_RANKS, /* the player's ranks: RANKING_TOUCH_RETURN .. */
};

/* touch_hit's results: the index of the touched rectangle in s_touch_rects. */
enum RankingTouch {
    RANKING_TOUCH_TAB_REGULAR, /* the four tabs, one per RankingColumn */
    RANKING_TOUCH_TAB_LAST_WEEK,
    RANKING_TOUCH_TAB_THIS_WEEK,
    RANKING_TOUCH_TAB_MY_RANKS,
    RANKING_TOUCH_LIST_ROW_0, /* the list page's five rows */
    RANKING_TOUCH_LIST_ROW_1,
    RANKING_TOUCH_LIST_ROW_2,
    RANKING_TOUCH_LIST_ROW_3,
    RANKING_TOUCH_LIST_ROW_4,
    RANKING_TOUCH_RETURN, /* the return button */
    RANKING_TOUCH_UP_ARROW,
    RANKING_TOUCH_DOWN_ARROW,
    RANKING_TOUCH_DETAIL_ROW_0, /* the detail pages' three rows */
    RANKING_TOUCH_DETAIL_ROW_1,
    RANKING_TOUCH_DETAIL_ROW_2,
    RANKING_TOUCH_UNK_15, /* no rectangle */
    RANKING_TOUCH_NONE,   /* a touch on none (WIFI_TOUCH_HIT_MISS); scroll_dir: no scroll */
};

/* RankingDisp::state: update's state machine. */
enum RankingState {
    RANKING_STATE_LIST_OPEN,  /* light the column's tab, start the list rows */
    RANKING_STATE_LIST,       /* a tab, a row or the return button */
    RANKING_STATE_LIST_BUILD, /* the five list rows */
    /* a this-week row: its record's description in the message window */
    RANKING_STATE_LIST_MESSAGE,
    RANKING_STATE_LIST_MESSAGE_DELAY, /* four frames */
    RANKING_STATE_SUMMARY_CLEAR,      /* a record's summary: free the list's text */
    RANKING_STATE_SUMMARY_TITLE,      /* the record's name and icon */
    RANKING_STATE_SUMMARY_OPEN,       /* its detail text and places */
    RANKING_STATE_SUMMARY,            /* the return button or the arrows */
    RANKING_STATE_SUMMARY_BUILD,      /* the window's rows */
    RANKING_STATE_SUMMARY_CLOSE,      /* free the summary's text, back to the list */
    RANKING_STATE_MY_RANKS_CLEAR,     /* the player's ranks: free the list's text */
    RANKING_STATE_MY_RANKS_OPEN,      /* the "My Ranks" title */
    RANKING_STATE_MY_RANKS,           /* the return button, the arrows or a row */
    RANKING_STATE_MY_RANKS_BUILD,     /* the window's rows, one every other frame */
    RANKING_STATE_MY_RANKS_MESSAGE,   /* a row: its record's description */
    RANKING_STATE_MY_RANKS_MESSAGE_DELAY,
    RANKING_STATE_MY_RANKS_CLOSE, /* free the text, back to the list */
    RANKING_STATE_LEAVE,          /* the list's back button: count out, then done */
};

struct RankingDisp : ObjectNode {
    RankingDisp(WifiGame *scene);
    virtual ~RankingDisp();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* none */

    /* The page interface and the row helpers. The formatters (quality_cell_format,
     * format_rank_cell, format_number, record_label) do not read the display. */
    int is_done();
    int column_get();
    void active_set(bool on); /* 0 ends the page (update returns), 1 starts it */
    void scroll_rows();
    void list_rows_reset();
    bool list_row_build();
    void summary_rows_begin();
    bool summary_row_build();
    void quality_cell_format(unsigned int quality, char *text);
    int format_rank_cell(int quality, char *text);
    void detail_text_build();
    void detail_rows_begin();
    bool record_row_build();
    void format_number(char *text, unsigned int number, unsigned short digits,
                       unsigned char style); /* RankingNumberStyle */
    int touch_hit();
    void record_label(int id, char *label);
    void row_icon_set(int id, int slot, int y);

    WifiGame *scene; /* it holds the text slots */
    XbbTable *gfx_table;
    char *gfx;                                        /* the picture archive, s_paths */
    CellSprite *backgrounds[RANKING_BG_SPRITES];      /* ranking_bg00..03.NCBR */
    CellSprite *row_plates[RANKING_ROW_PLATES];       /* 3 columns x 5 rows, plates 0..2 */
    CellSprite *detail_plates[RANKING_DETAIL_PLATES]; /* the detail pages' 3 rows, plates 3..5 */
    Cell *cursor_cells[2];                            /* ranking_frame_s.*, ranking_frame_l.* */
    Cell *icons[RANKING_LIST_ROWS];                   /* ranking_icon.* */
    Cell *crown_cells
        [RANKING_CROWNS]; /* ranking02.*: the crowns of places 1 to 3 (RANKING_SHOW_CROWNS) */
    Cell
        *tab_cell[RANKING_COLUMN_COUNT]; /* ranking01.*: the four column tabs (RANKING_SHOW_TABS) */
    Cell *arrow_cell[2];                 /* ranking03.*: the up and down arrows */
    Cell *title_plate;                   /* ranking_title_plate.* */
    s32 frame;                           /* render frame counter */
    s32 state;                           /* RankingState */
    s32 done;                            /* 1 when the page finished (RANKING_STATE_LEAVE) */
    s32 detail_mode;                     /* RankingDetailMode */
    s32 tab_pressed_frames[RANKING_COLUMN_COUNT]; /* frames left of the tabs' pressed looks */
    s32 unk_0F4[6];                               /* no code touches it */
    /* frames left of the arrows' pressed looks (RANKING_ARROW_PRESSED_FRAMES) */
    s32 arrow_pressed_frames[2];
    s32 unk_114[3];                  /* no code touches it */
    s32 shown_parts;                 /* RankingShown */
    s32 tick;                        /* incremented by every update */
    int column;                      /* RankingColumn */
    s32 selected_row;                /* selected list row 0..4 (-1 none) */
    s32 record_id;                   /* selected record id (RECORDS_STAT_NONE = none) */
    s32 rank_id;                     /* selected rank-record id (RECORDS_STAT_NONE = none) */
    s32 row_id[RANKING_LIST_ROWS];   /* record ids of the five list rows */
    s32 row_text[RANKING_LIST_ROWS]; /* text slots of the five list rows, -1 free */
    s32 title_text;                  /* text slot of the title/summary row, -1 free */
    s32 first_record;                /* first visible record id of the row window */
    s32 record_count; /* records the window moves over: RANK_GRID_PLACES or RECORDS_STAT_COUNT */
    s32 unk_16C[10];  /* no code touches it */
    s32 icon_sequences[RANKING_LIST_ROWS]; /* per-row icon frame, -1 = hidden */
    s32 message_record; /* the record whose description the message window shows, -1 none */
    s32 active;         /* page active flag: 0 = inactive (update returns) */
    s32 delay;          /* frame delay of the current step */
    s32 scroll_dir;     /* RANKING_TOUCH_UP_ARROW / _DOWN_ARROW, _NONE */
    s32 scroll_repeat;  /* arrow auto-repeat timer (RANKING_SCROLL_REPEAT_FRAMES) */
    s32 rows_left;      /* rows this window still has to build */
};

IOH_CHECK_OFFSET(RankingQualityCell, quality_rank, 0x00);
IOH_CHECK_OFFSET(RankingQualityCell, label, 0x02);
IOH_CHECK_OFFSET(RankingQualityCell, digits, 0x0D);
IOH_CHECK_SIZE(RankingQualityCell, 0x10);

IOH_CHECK_OFFSET(RankingDisp, scene, 0x014);
IOH_CHECK_OFFSET(RankingDisp, gfx_table, 0x018);
IOH_CHECK_OFFSET(RankingDisp, gfx, 0x01C);
IOH_CHECK_OFFSET(RankingDisp, backgrounds, 0x020);
IOH_CHECK_OFFSET(RankingDisp, row_plates, 0x030);
IOH_CHECK_OFFSET(RankingDisp, detail_plates, 0x06C);
IOH_CHECK_OFFSET(RankingDisp, cursor_cells, 0x090);
IOH_CHECK_OFFSET(RankingDisp, icons, 0x098);
IOH_CHECK_OFFSET(RankingDisp, crown_cells, 0x0AC);
IOH_CHECK_OFFSET(RankingDisp, tab_cell, 0x0B8);
IOH_CHECK_OFFSET(RankingDisp, arrow_cell, 0x0C8);
IOH_CHECK_OFFSET(RankingDisp, title_plate, 0x0D0);
IOH_CHECK_OFFSET(RankingDisp, frame, 0x0D4);
IOH_CHECK_OFFSET(RankingDisp, state, 0x0D8);
IOH_CHECK_OFFSET(RankingDisp, done, 0x0DC);
IOH_CHECK_OFFSET(RankingDisp, detail_mode, 0x0E0);
IOH_CHECK_OFFSET(RankingDisp, tab_pressed_frames, 0x0E4);
IOH_CHECK_OFFSET(RankingDisp, arrow_pressed_frames, 0x10C);
IOH_CHECK_OFFSET(RankingDisp, shown_parts, 0x120);
IOH_CHECK_OFFSET(RankingDisp, tick, 0x124);
IOH_CHECK_OFFSET(RankingDisp, column, 0x128);
IOH_CHECK_OFFSET(RankingDisp, selected_row, 0x12C);
IOH_CHECK_OFFSET(RankingDisp, record_id, 0x130);
IOH_CHECK_OFFSET(RankingDisp, rank_id, 0x134);
IOH_CHECK_OFFSET(RankingDisp, row_id, 0x138);
IOH_CHECK_OFFSET(RankingDisp, row_text, 0x14C);
IOH_CHECK_OFFSET(RankingDisp, title_text, 0x160);
IOH_CHECK_OFFSET(RankingDisp, first_record, 0x164);
IOH_CHECK_OFFSET(RankingDisp, record_count, 0x168);
IOH_CHECK_OFFSET(RankingDisp, icon_sequences, 0x194);
IOH_CHECK_OFFSET(RankingDisp, message_record, 0x1A8);
IOH_CHECK_OFFSET(RankingDisp, active, 0x1AC);
IOH_CHECK_OFFSET(RankingDisp, delay, 0x1B0);
IOH_CHECK_OFFSET(RankingDisp, scroll_dir, 0x1B4);
IOH_CHECK_OFFSET(RankingDisp, scroll_repeat, 0x1B8);
IOH_CHECK_OFFSET(RankingDisp, rows_left, 0x1BC);
IOH_CHECK_SIZE(RankingDisp, 0x1C0);

#endif /* IOH_RANKINGDISP_HPP */
