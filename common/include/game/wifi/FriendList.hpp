/* FriendList.hpp: the Wi-Fi mode's friend list.
 *
 * The WifiGame scene creates it and polls result_get. Five rows of the friend roster with their
 * two-digit numbers, scroll arrows, a delete button (enabled while a friend is selected; it asks
 * through the scene's choice window and removes the friend) and a button to the friend-code
 * screen (enabled while the roster has room). The upper screen is a SubFriendList. */
#ifndef IOH_FRIENDLIST_HPP
#define IOH_FRIENDLIST_HPP

#include "common/types.h"

#include "game/wifi/friend_roster.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

struct WifiGame;

struct Cell;
struct SubFriendList;

#define FRIEND_LIST_ROWS 5          /* the rows on screen */
#define FRIEND_LIST_NUMBER_DIGITS 2 /* a row's number, and the friend count */
#define FRIEND_LIST_SCROLL_REPEAT 8 /* frames between the scrolls of a held arrow */

/* FriendList::buttons, button_flags: the two arrows, then the two buttons. */
enum FriendListButtonId {
    FRIEND_BUTTON_UP_ARROW,
    FRIEND_BUTTON_DOWN_ARROW,
    FRIEND_BUTTON_ADD,
    FRIEND_BUTTON_DELETE,
    FRIEND_BUTTON_COUNT,
    FRIEND_BUTTON_ARROW_COUNT = FRIEND_BUTTON_ADD,
};

/* The buttons' cell looks (Cell::sequence_set): an arrow has two (released, pressed) from arrow *
 * 2, a button three from its look set * 3; the delete button's set is
 * FRIEND_BUTTON_DELETE_LOOK_SET. */
#define FRIEND_ARROW_LOOKS 2
#define FRIEND_BUTTON_LOOKS 3
#define FRIEND_BUTTON_LOOK_PRESSED 1
#define FRIEND_BUTTON_LOOK_DISABLED 2
#define FRIEND_BUTTON_DELETE_LOOK_SET 2

/* FriendList::button_flags: the up / down arrows' and the two buttons' word. */
enum FriendListButtonFlag {
    /* the low bits count down the frames the pressed look stays (update's end) */
    FRIEND_LIST_BUTTON_PRESS_FRAMES = 0x000F,
    FRIEND_LIST_BUTTON_HELD_FRAMES = 4,  /* set each frame a button is held */
    FRIEND_LIST_BUTTON_ARROW_FRAMES = 9, /* a press or repeat on an arrow */
    FRIEND_LIST_BUTTON_ENABLED = 0x8000,
};

/* FriendList's touch keys (s_rects, WifiGame::touch_hit). */
enum FriendListKey {
    FRIEND_LIST_KEY_ROW_0, /* the five rows */
    FRIEND_LIST_KEY_ROW_1,
    FRIEND_LIST_KEY_ROW_2,
    FRIEND_LIST_KEY_ROW_3,
    FRIEND_LIST_KEY_ROW_4,
    FRIEND_LIST_KEY_UP_ARROW,
    FRIEND_LIST_KEY_DOWN_ARROW,
    FRIEND_LIST_KEY_ADD, /* opens the friend code entry */
    FRIEND_LIST_KEY_DELETE,
    FRIEND_LIST_KEY_RETURN,
    FRIEND_LIST_KEY_MISS,   /* a touch beside the keys, which drops the selection */
    FRIEND_LIST_KEY_UNK_11, /* nothing uses it */
    FRIEND_LIST_KEY_NONE,   /* touch_hit: no key; scroll_update: no scroll */
};

/* FriendList::result (result_get): 0 while the list runs, then how it ended. */
enum FriendListResult {
    FRIEND_LIST_RUNNING,
    FRIEND_LIST_BACK,
    FRIEND_LIST_ADD, /* WifiGame opens Friendcode */
};

/* FriendList::state: update's state machine. */
enum FriendListState {
    FRIEND_LIST_STATE_START,         /* set the arrows, the buttons and the rows */
    FRIEND_LIST_STATE_INPUT,         /* a row, an arrow, a button or back */
    FRIEND_LIST_STATE_ROW_NAMES,     /* the rows' names, one a frame */
    FRIEND_LIST_STATE_DELETE_PROMPT, /* MSG_LABEL_DELETE_FRIEND_PROMPT with the friend's names */
    FRIEND_LIST_STATE_DELETE_PROMPT_WAIT,
    FRIEND_LIST_STATE_ADD,  /* end: FRIEND_LIST_ADD */
    FRIEND_LIST_STATE_BACK, /* end: FRIEND_LIST_BACK */
};

struct FriendList : ObjectNode {
    FriendList(WifiGame *scene);
    virtual ~FriendList();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* none */

    int result_get(); /* WifiGame */
    void scroll_update();
    int touch_hit();
    void rows_refresh();
    bool row_text_build();
    void roster_load();

    XbbTable *gfx_table; /* the pictures in gfx, by name */
    u8 *gfx;             /* rom/console/friendlist_Eng.bin */
    u32 unk_1C;          /* no code touches it */
    CellSprite *title_plate;
    CellSprite *count_plate;
    CellSprite *number_plates[FRIEND_LIST_ROWS];
    struct Cell *rows_box;                     /* the white box of the five rows */
    struct Cell *buttons[FRIEND_BUTTON_COUNT]; /* FriendListButtonId */
    struct Cell *cursor;                       /* over the selected row, else off screen */
    struct Cell *row_digits[FRIEND_LIST_ROWS][FRIEND_LIST_NUMBER_DIGITS]; /* each row's number */
    u32 unk_7C[2];                                                        /* no code touches it */
    s32 result;                                                           /* FriendListResult */
    s32 state;                                                            /* FriendListState */
    s32 selected_row;                   /* the selected row on screen, -1 none */
    s32 selected_friend;                /* its roster index, -1 none */
    s32 first_row;                      /* the first row's position in the list */
    s32 count;                          /* friends in the roster */
    s32 row_text[FRIEND_LIST_ROWS];     /* the scene's text slots of the row names */
    s32 friends[FRIEND_ROSTER_FRIENDS]; /* roster index by list position, -1 none */
    /* FriendListButtonFlag: enabled, and the press frames left */
    u16 button_flags[FRIEND_BUTTON_COUNT];
    s32 count_text; /* the friend count's text slot */
    WifiGame *scene;
    struct SubFriendList *panel; /* the upper screen */
    u32 unk_13C;                 /* no code touches it */
    s32 scroll;                  /* FRIEND_LIST_KEY_UP_ARROW / _DOWN_ARROW, _NONE */
    s32 repeat_frames;           /* frames until a held arrow scrolls again */
    s32 rows_left;               /* row names left to rebuild (one a frame) */
};

IOH_CHECK_OFFSET(FriendList, gfx_table, 0x14);
IOH_CHECK_OFFSET(FriendList, row_digits, 0x54);
IOH_CHECK_OFFSET(FriendList, result, 0x84);
IOH_CHECK_OFFSET(FriendList, friends, 0xB0);
IOH_CHECK_OFFSET(FriendList, button_flags, 0x128);
IOH_CHECK_OFFSET(FriendList, scene, 0x134);
IOH_CHECK_OFFSET(FriendList, rows_left, 0x148);
IOH_CHECK_SIZE(FriendList, 0x14C);

#endif /* IOH_FRIENDLIST_HPP */
