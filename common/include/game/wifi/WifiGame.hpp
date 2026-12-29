/* WifiGame.hpp: the Wi-Fi mode's scene.
 *
 * It owns the lower screen's message window (up to four blocks of three rows, split by
 * window_text_set and created one every other frame by window_text_step), the text sprites
 * (text_create / text_release, used by its child screens too), the choice buttons under the
 * window (one or two, choice_open / choice_update) and the touch test the child screens share
 * (touch_hit, touch_phase_get). Its pages are a state machine in update; the child screens
 * (ChatLobby, FriendList, Friendcode, RankingDisp and the upper screen's SubVChatRoom) get the
 * scene as their owner. */
#ifndef IOH_WIFIGAME_HPP
#define IOH_WIFIGAME_HPP

#include <nitro/os/common/tick.h>
#include <base/dwc_account.h>

#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/game_state/records_object.hpp"

#include "game/items/item_containers.hpp"
#include "system/objects/object_node.hpp"
#include "system/scene/scene_manager.hpp"

struct Cell;
struct CellSprite;
struct Msg;
struct MsgSelect;
struct XbbTable;
struct SubVChatRoom;
struct ChatLobby;
struct Friendcode;
struct FriendList;
struct InputScreen;
struct RankingDisp;
struct Wifisystem;
struct WmExchangeNode;

/* One packet of exchange_page_update's local friend exchange (wm_send_data_store; the other
 * console's comes back through wm_shared_data_row_get). Steps 1 and 2 carry the names, steps
 * 3 and 4 the answer and the friend data. */
struct WifiExchangePacket {
    /* The packet is cleared before it is filled; nothing sets or reads unk_00. */
    u16 unk_00;
    u16 step;      /* WifiExchangeStep: the sender's step */
    u16 peer_step; /* WifiExchangeStep: the step the other console is to send next */
    union {
        struct {
            char name[12];
            char ranch_name[12];
        } names;
        struct {
            u8 answer;
            u8 token[12]; /* a DWCFriendData */
        } token;
    };
    u8 unk_1E[2]; /* cleared and sent with the packet, never read */
};

/* records_page_update's download buffer, laid out like RecordsObject's saved data and filled as
 * each ranking arrives; the page writes the two grids and the stats' places into the records
 * object. */
struct RankingDownload {
    /* RecordsObject's fields in their order; the page reads only the grids and the stats. */
    RTCDate rank_date;
    RTCDate last_submit_date;
    RTCTime last_submit_time;
    RTCDate current_date;
    RankRecord weekly_rows[RANK_GRID_STATS][RANK_GRID_PLACES]; /* wifi_rank_rows_copy */
    RankRecord regular_rows[RANK_GRID_STATS][RANK_GRID_PLACES];
    StatEntry stats[RECORDS_STAT_COUNT]; /* wifi_rank_place_store */
    s32 stat_bank[RECORDS_STAT_COUNT];
    s32 mine_trip_value;
    s32 day_catch_length;
    s32 day_fullness;
    u32 cipher_key;
};

/* WifiGame::shown_parts: the lower screen's parts update shows and runs this frame. */
enum WifiGameShown {
    WIFI_GAME_SHOW_MENU = 0x01,        /* the menu (MsgSelect::run) */
    WIFI_GAME_SHOW_CHOICE_PAIR = 0x02, /* the two choice buttons */
    WIFI_GAME_SHOW_CHOICE_ONE = 0x04,  /* the single choice button */
    /* the return button, pressed while return_pressed (return_button_visible_set) */
    WIFI_GAME_SHOW_RETURN = 0x08,
    WIFI_GAME_SHOW_DOG = 0x10,        /* the running dog and its shadow */
    WIFI_GAME_SHOW_VCHAT_ICON = 0x20, /* the voice chat icon, once wifi_vchat_send_countdown is 0 */
    /* The two communication icons on the main menu's items 1 and 3 (voice chat, the friend code
     * exchange). */
    WIFI_GAME_SHOW_MENU_ICONS = 0x40,
    /* the two communication icons on the ranking menu's items 0 and 1 */
    WIFI_GAME_SHOW_RANKING_ICONS = 0x80
};

/* WifiGame::records_flags: the parts of the rankings records_page_update has downloaded. */
enum WifiRecordsPart {
    WIFI_RECORDS_PART_WEEKLY_ROWS = 0x01,
    WIFI_RECORDS_PART_WEEKLY_PLACES = 0x02, /* the player's places in last week's five stats */
    WIFI_RECORDS_PART_REGULAR_ROWS = 0x04,
    WIFI_RECORDS_PART_REGULAR_PLACES = 0x08 /* the player's places in the first five stats */
};

/* WifiGame::touch_phase (touch_phase_get): the touched key's touch, set by touch_hit. */
enum WifiTouchPhase {
    WIFI_TOUCH_NONE,     /* no touch, or another key's */
    WIFI_TOUCH_DOWN,     /* the stylus came down on the key */
    WIFI_TOUCH_HELD,     /* the stylus stays on the key */
    WIFI_TOUCH_RELEASED, /* the stylus lifted while on the key */
    WIFI_TOUCH_SLID_OFF, /* moved off it */
};

/* A touch rectangle's fields, in the rectangle tables touch_hit reads (WifiGame's and its child
 * screens'). */
enum WifiRectField {
    WIFI_RECT_X,
    WIFI_RECT_Y,
    WIFI_RECT_W,
    WIFI_RECT_H,
    WIFI_RECT_FIELDS,
};

/* touch_hit's results besides a key. */
enum WifiTouchHit {
    WIFI_TOUCH_HIT_MISS = -2, /* a touch on none of the keys */
    WIFI_TOUCH_HIT_NONE = -1, /* no touch (touch_key: no key) */
};

/* WifiGame's own touch keys (touch_hit): the choice buttons (s_choice_rects), then the return
 * button. choice_update returns the chosen button's key. */
enum WifiGameKey {
    WIFI_KEY_YES,    /* the pair's left button */
    WIFI_KEY_NO,     /* the pair's right button */
    WIFI_KEY_OK,     /* the single button */
    WIFI_KEY_RETURN, /* return_button_rect */
};
#define WIFI_CHOICE_BUTTONS WIFI_KEY_RETURN /* the keys before the return button */

/* WifiGame's text sprites (texts: text_create / text_release, the child screens' too). */
#define WIFI_TEXT_SLOT_COUNT 256

/* The message window (window_text_set / window_text_step): a message is split into up to four
 * blocks, one every other frame, each a text sprite of three rows (a text ends at its third
 * "@n"), a row 16 pixels high. */
#define WIFI_WINDOW_TEXT_COUNT 4
#define WIFI_WINDOW_TEXT_ROWS 3
#define WIFI_WINDOW_ROW_HEIGHT 16
#define WIFI_WINDOW_TEXT_SIZE (WIFI_WINDOW_TEXT_ROWS * 32 + 1) /* a block's letters */

/* The weekly prizes (WIFI_PAGE_PRIZE_NEXT): a place up to WIFI_PRIZE_PLACE_LAST is told and earns
 * Cumulative Rank points (weekly_rank_points_add), one up to WIFI_GIFT_PLACE_LAST a reward item
 * too, first place WIFI_FIRST_PLACE_GIFTS. */
#define WIFI_PRIZE_PLACE_LAST 1000
#define WIFI_PRIZE_PLACE_DIGITS 4
#define WIFI_GIFT_PLACE_LAST 10
#define WIFI_FIRST_PLACE_GIFTS 2

#define WIFI_RANKING_HELP_PAGES 12 /* the ranking explanation's */
#define WIFI_MESSAGE_SIZE 384      /* message_create's buffer for one message */
#define WIFI_MENU_ITEM_SIZE 128    /* a menu item's text buffer */

/* The choice buttons' looks: com_yesno.NANR's sequences (Cell::sequence_set), two per WifiGameKey,
 * its normal look then its pressed one. */
enum WifiChoiceLook {
    WIFI_CHOICE_LOOK_NORMAL,
    WIFI_CHOICE_LOOK_PRESSED,
    WIFI_CHOICE_LOOK_COUNT,
};

/* WifiGame::choice_timers: a held button keeps its pressed look WIFI_CHOICE_PRESS_FRAMES frames; a
 * released one is chosen: its timer counts from WIFI_CHOICE_CHOSEN + WIFI_CHOICE_CHOSEN_FRAMES down
 * to WIFI_CHOICE_CHOSEN, where choice_update returns its key. */
#define WIFI_CHOICE_PRESS_FRAMES 4
#define WIFI_CHOICE_CHOSEN 256
#define WIFI_CHOICE_CHOSEN_FRAMES 16

/* WifiExchangePacket::step / peer_step: the local exchange's handshake (exchange_page_update). A
 * console sends its names at WIFI_EXCHANGE_STEP_NAMES and answers a packet of the other's by its
 * peer_step; the friend data goes the same way at WIFI_EXCHANGE_STEP_TOKEN. */
enum WifiExchangeStep {
    WIFI_EXCHANGE_STEP_NONE,
    WIFI_EXCHANGE_STEP_NAMES,      /* the packet carries the player's and the ranch's names */
    WIFI_EXCHANGE_STEP_NAMES_SEEN, /* the other console has them */
    WIFI_EXCHANGE_STEP_TOKEN,      /* the answer and the friend data */
    WIFI_EXCHANGE_STEP_TOKEN_SEEN, /* the other console has them */
    /* The parent's game info (wm_parent_game_info_send): a searching child takes a parent whose
     * peer_step is not 0. */
    WIFI_EXCHANGE_PARENT_INFO = 6,
};

/* WifiGame::page: update's pages, in order. A page that only starts something (a fade, a
 * sub-screen) moves on the next frame; a _WAIT page waits for it (the brightness fades, a choice, a
 * sub-screen's result). */
enum WifiGamePage {
    WIFI_PAGE_FADE_IN,            /* fade the two screens in from black */
    WIFI_PAGE_FADE_IN_WAIT,       /* then take the player's name as the roster's own */
    WIFI_PAGE_SAVE_PROMPT,        /* "save first?" (MSG_LABEL_SAVE_FIRST_PROMPT), two choices */
    WIFI_PAGE_SAVE_PROMPT_WAIT,   /* yes: start the save; no: quit */
    WIFI_PAGE_SAVING,             /* the save job, "Saving" animated; then the autosave notice */
    WIFI_PAGE_SAVED_NOTICE_WAIT,  /* OK: show the ESRB online notice */
    WIFI_PAGE_RATING_NOTICE_WAIT, /* OK: go on to the name check */
    WIFI_PAGE_SAVE_FAILED,        /* MSG_WFC_WRITE_FAILED: stays here */
    WIFI_PAGE_NAME_CHECK,         /* no own name yet: open InputScreen for one */
    WIFI_PAGE_NAME_ENTRY,         /* the name is entered: store it */
    WIFI_PAGE_NAME_DONE,          /* reopen the upper screen (SubVChatRoom) */
    WIFI_PAGE_QUIT,               /* fade both screens out */
    WIFI_PAGE_QUIT_WAIT,          /* then leave for the field */
    WIFI_PAGE_MAIN_MENU, /* build the main menu (rankings, voice chat, roster, exchange, quit) */
    WIFI_PAGE_MAIN_MENU_WAIT,       /* the menu's choice (WifiMainMenuItem) */
    WIFI_PAGE_ROSTER,               /* the friend roster: fade out */
    WIFI_PAGE_ROSTER_FADE_OUT_WAIT, /* then close the upper screen */
    WIFI_PAGE_ROSTER_OPEN,          /* open FriendList, fade in, show the return button */
    WIFI_PAGE_ROSTER_FADE_IN_WAIT,
    WIFI_PAGE_ROSTER_WAIT,       /* FriendList's result: fade out */
    WIFI_PAGE_ROSTER_CLOSE_WAIT, /* close FriendList: back to the menu, or add a friend */
    WIFI_PAGE_ROSTER_BACK,       /* reopen the upper screen, fade in */
    WIFI_PAGE_ROSTER_BACK_WAIT,  /* to the main menu, saving first if save_needed */
    WIFI_PAGE_FRIEND_CODE,       /* add a friend: open Friendcode, fade in */
    WIFI_PAGE_FRIEND_CODE_FADE_IN_WAIT,
    WIFI_PAGE_FRIEND_CODE_WAIT,      /* the code is entered (or canceled): fade out */
    WIFI_PAGE_FRIEND_CODE_CANCELLED, /* close Friendcode, back to the roster */
    /* close Friendcode and the upper screen, on to the friend's name */
    WIFI_PAGE_FRIEND_CODE_ENTERED,
    WIFI_PAGE_FRIEND_NAME, /* InputScreen for the friend's name, fade in */
    WIFI_PAGE_FRIEND_NAME_FADE_IN_WAIT,
    WIFI_PAGE_FRIEND_NAME_WAIT, /* the name is entered: fade out */
    WIFI_PAGE_FRIEND_NAME_CLOSE_WAIT,
    WIFI_PAGE_FRIEND_RANCH, /* InputScreen for the friend's ranch name, fade in */
    WIFI_PAGE_FRIEND_RANCH_FADE_IN_WAIT,
    /* the ranch name is entered: add the friend to the roster, fade out */
    WIFI_PAGE_FRIEND_RANCH_WAIT,
    WIFI_PAGE_FRIEND_RANCH_CLOSE_WAIT, /* back to the roster */
    WIFI_PAGE_CONNECT,    /* connect to Nintendo WFC (connect_page_update, WifiConnectState) */
    WIFI_PAGE_DISCONNECT, /* "Disconnecting" (unless silent) */
    WIFI_PAGE_DISCONNECT_START,  /* until the Wi-Fi shutdown starts */
    WIFI_PAGE_DISCONNECT_WAIT,   /* until it is done: free the Wi-Fi system, "Disconnected" */
    WIFI_PAGE_DISCONNECTED_WAIT, /* OK: to return_page, saving first if save_needed */
    WIFI_PAGE_LOBBY,             /* voice chat: open ChatLobby */
    WIFI_PAGE_LOBBY_WAIT,        /* ChatLobby's result */
    WIFI_PAGE_LOBBY_ERROR,       /* the connection failed in the lobby: the error message */
    WIFI_PAGE_LOBBY_ERROR_WAIT,  /* back to the lobby, or disconnect */
    /* the player's own room for friends (CHAT_LOBBY_HOSTING): start the voice chat */
    WIFI_PAGE_LOBBY_HOSTING,
    /* a called friend answered (CHAT_LOBBY_MATCHED): start the voice chat */
    WIFI_PAGE_LOBBY_MATCHED,
    WIFI_PAGE_VOICE_CHAT,   /* the voice chat (voice_chat_page_update, WifiVoiceChatState) */
    WIFI_PAGE_RANKING_MENU, /* build the ranking menu (register, submit, explanation, view, back) */
    WIFI_PAGE_RANKING_MENU_WAIT, /* its choice (WifiRankingMenuItem) */
    WIFI_PAGE_RANKING_HELP,      /* the explanation's page `step` */
    WIFI_PAGE_RANKING_HELP_WAIT, /* OK: the next page, then back to the menu */
    WIFI_PAGE_RANKINGS,          /* view the rankings: fade out */
    WIFI_PAGE_RANKINGS_OPEN,     /* open RankingDisp, show the return button */
    WIFI_PAGE_RANKINGS_FADE_IN,
    WIFI_PAGE_RANKINGS_FADE_IN_WAIT,
    WIFI_PAGE_RANKINGS_WAIT,       /* RankingDisp is done: fade out */
    WIFI_PAGE_RANKINGS_CLOSE,      /* close RankingDisp, fade in */
    WIFI_PAGE_RANKINGS_CLOSE_WAIT, /* back to the ranking menu */
    WIFI_PAGE_RECORDS_REGISTER,    /* register / update the rankings (records_page_update) */
    WIFI_PAGE_PRIZES,              /* after a registration: reset the prize count */
    WIFI_PAGE_PRIZE_NEXT,          /* the next of last week's five stats with a place to tell */
    WIFI_PAGE_PRIZE_WAIT,
    WIFI_PAGE_PRIZE_GIFT, /* the reward items the places earned, into the toolbar or rucksack */
    WIFI_PAGE_PRIZE_GIFT_WAIT, /* back to the ranking menu */
    WIFI_PAGE_RECORDS_SUBMIT,  /* submit the records (records_page_update) */
    /* the local friend code exchange (exchange_page_update, WifiExchangeState) */
    WIFI_PAGE_EXCHANGE,
    WIFI_PAGE_ROSTER_SAVE,        /* the Wi-Fi pages' save, once save_needed */
    WIFI_PAGE_ROSTER_SAVING,      /* the save job: to return_page */
    WIFI_PAGE_ROSTER_SAVE_FAILED, /* MSG_WFC_WRITE_FAILED: stays here */
};

/* The main menu's items (WIFI_PAGE_MAIN_MENU_WAIT). */
enum WifiMainMenuItem {
    WIFI_MAIN_MENU_RANKINGS,
    WIFI_MAIN_MENU_VOICE_CHAT,
    WIFI_MAIN_MENU_ROSTER,
    WIFI_MAIN_MENU_EXCHANGE,
    WIFI_MAIN_MENU_QUIT,
};

/* The ranking menu's items (WIFI_PAGE_RANKING_MENU_WAIT; MSG_WIFI_RANKING_MENU + item). */
enum WifiRankingMenuItem {
    WIFI_RANKING_MENU_REGISTER, /* "Register/Update Rankings" */
    WIFI_RANKING_MENU_SUBMIT,
    WIFI_RANKING_MENU_EXPLANATION,
    WIFI_RANKING_MENU_VIEW,
    WIFI_RANKING_MENU_BACK,
    WIFI_RANKING_MENU_COUNT,
};

/* WifiGame::ranking_task: what the connection is for. */
enum WifiRankingTask {
    WIFI_RANKING_TASK_NONE,     /* voice chat */
    WIFI_RANKING_TASK_REGISTER, /* register / update the rankings */
    WIFI_RANKING_TASK_SUBMIT,   /* submit the records */
    WIFI_RANKING_TASK_CATCH_UP, /* a registration that found a missed week: update again */
};

/* WifiGame::login_mode: the profile connect_page_update logs in with. */
enum WifiLoginMode {
    WIFI_LOGIN_EXISTING, /* this console's saved profile */
    WIFI_LOGIN_NEW,      /* a first connection: the user info is saved */
    WIFI_LOGIN_RECREATE, /* the user data was created again (WIFI_CONNECT_UPDATE_CONFIRM_WAIT) */
};

/* WifiGame::page_state on WIFI_PAGE_CONNECT (connect_page_update). WIFI_CONNECT_CANCELLED, _DONE
 * and _DISCONNECT end it: update reads them. */
enum WifiConnectState {
    WIFI_CONNECT_CHECK,  /* the name, the Wi-Fi settings and the saved profile */
    WIFI_CONNECT_PROMPT, /* MSG_WFC_CONNECT_PROMPT, two choices */
    WIFI_CONNECT_PROMPT_WAIT,
    WIFI_CONNECT_CANCELLED, /* end: back to the menu */
    WIFI_CONNECT_UNK_4,     /* nothing enters these two */
    WIFI_CONNECT_UNK_5,
    WIFI_CONNECT_SETTINGS_ERASED_NOTICE, /* MSG_WFC_USER_INFO_ERASED */
    WIFI_CONNECT_SETTINGS_ERASED_WAIT,
    /* the saved profile is damaged: MSG_WFC_USER_INFO_ERASED */
    WIFI_CONNECT_PROFILE_DAMAGED_NOTICE,
    WIFI_CONNECT_PROFILE_DAMAGED_WAIT, /* then MSG_WFC_INITIALIZE_PROMPT */
    WIFI_CONNECT_INITIALIZE_PROMPT_WAIT,
    WIFI_CONNECT_SAVE_USER_INFO_PROMPT, /* a first connection: MSG_WFC_SAVE_USER_INFO_PROMPT */
    WIFI_CONNECT_SAVE_USER_INFO_PROMPT_WAIT,
    /* another console's profile: this, _UPDATE_PROMPT, _CODE_CHANGED_NOTICE */
    WIFI_CONNECT_MISMATCH_NOTICE,
    WIFI_CONNECT_MISMATCH_NOTICE_WAIT,
    WIFI_CONNECT_UPDATE_PROMPT, /* MSG_WFC_UPDATE_USER_INFO_PROMPT */
    WIFI_CONNECT_UPDATE_PROMPT_WAIT,
    WIFI_CONNECT_CODE_CHANGED_NOTICE, /* MSG_WFC_FRIEND_CODE_CHANGED */
    WIFI_CONNECT_CODE_CHANGED_NOTICE_WAIT,
    WIFI_CONNECT_UPDATE_CONFIRM,      /* MSG_WFC_UPDATE_CONFIRM */
    WIFI_CONNECT_UPDATE_CONFIRM_WAIT, /* yes: create the user data again */
    WIFI_CONNECT_BEGIN,               /* "Connecting": create the Wi-Fi system */
    WIFI_CONNECT_BEGIN_WAIT,
    WIFI_CONNECT_UNK_17, /* nothing enters it */
    WIFI_CONNECT_LOGIN,
    WIFI_CONNECT_LOGIN_WAIT,     /* this console's profile */
    WIFI_CONNECT_UNK_1A,         /* nothing enters it */
    WIFI_CONNECT_LOGIN_NEW_WAIT, /* a new profile: then the user info is saved */
    WIFI_CONNECT_USER_INFO_SAVED_NOTICE,
    WIFI_CONNECT_USER_INFO_SAVED_WAIT,
    WIFI_CONNECT_USER_INFO_SAVED, /* on to WIFI_CONNECT_DISCONNECT */
    WIFI_CONNECT_LOGOUT,          /* a ranking task has the server's date and time: log out */
    WIFI_CONNECT_LOGOUT_WAIT,
    WIFI_CONNECT_DONE,                    /* end: update goes on to the lobby or the records */
    WIFI_CONNECT_NAME_REJECTED_SHUTDOWN,  /* the server refused the name: shut the Wi-Fi down */
    WIFI_CONNECT_NAME_REJECTED_NOTICE,    /* MSG_WFC_USER_NAME_REJECTED */
    WIFI_CONNECT_NAME_REJECTED_WAIT,      /* then MSG_WFC_CHANGE_NAME_PROMPT */
    WIFI_CONNECT_CHANGE_NAME_PROMPT_WAIT, /* yes: fade out for InputScreen */
    WIFI_CONNECT_NAME_FADE_OUT_WAIT,
    WIFI_CONNECT_NAME_ENTRY, /* open InputScreen, fade in */
    WIFI_CONNECT_NAME_FADE_IN_WAIT,
    WIFI_CONNECT_NAME_ENTRY_WAIT, /* the new name is the roster's and the player's: fade out */
    WIFI_CONNECT_NAME_CLOSE_WAIT,
    WIFI_CONNECT_NAME_DONE,      /* reopen the upper screen, fade in */
    WIFI_CONNECT_NAME_DONE_WAIT, /* then WIFI_CONNECT_CANCELLED */
    WIFI_CONNECT_ERROR,          /* the connection failed: error_update's error message */
    WIFI_CONNECT_ERROR_WAIT,
    WIFI_CONNECT_DISCONNECT, /* end: update disconnects */
};

/* The account notices' page states come in pairs, the notice and its _WAIT (connect_page_update
 * picks the notice's message by the pair). */
#define WIFI_CONNECT_NOTICE_STATES (WIFI_CONNECT_UPDATE_PROMPT - WIFI_CONNECT_MISMATCH_NOTICE)

/* WifiGame::page_state on WIFI_PAGE_RECORDS_REGISTER / _SUBMIT (records_page_update).
 * WIFI_RECORDS_FINISHED ends it. A _READY_WAIT state waits for the ranking server to be ready, a
 * _QUERY one asks it for one of five stats (`step`), a _WAIT one takes the answer. */
enum WifiRecordsState {
    WIFI_RECORDS_TIME_CHECK,         /* the weekday and the server's time allow it */
    WIFI_RECORDS_CALCULATING_NOTICE, /* else MSG_LABEL_RANKINGS_CALCULATING */
    WIFI_RECORDS_CALCULATING_WAIT,
    WIFI_RECORDS_WEEK_CHECK,      /* the ranking week against the server's */
    WIFI_RECORDS_REGISTER_PROMPT, /* a new week: MSG_WIFI_RANKING_REGISTER_PROMPT */
    WIFI_RECORDS_REGISTER_PROMPT_WAIT,
    WIFI_RECORDS_REGISTERED_NOTICE, /* MSG_WIFI_RANKING_REGISTERED, two seconds */
    WIFI_RECORDS_REGISTERED_DELAY,  /* then reset the ranking week: registration complete */
    WIFI_RECORDS_REGISTERED_WAIT,
    WIFI_RECORDS_INFO_CURRENT_NOTICE, /* the same week: MSG_WIFI_RANKING_INFO_CURRENT */
    WIFI_RECORDS_INFO_CURRENT_WAIT, /* a missed week: update anyway (WIFI_RANKING_TASK_CATCH_UP) */
    WIFI_RECORDS_NOT_REGISTERED_NOTICE, /* submit in a new week: MSG_WIFI_RANKING_NOT_REGISTERED */
    WIFI_RECORDS_NOT_REGISTERED_WAIT,
    WIFI_RECORDS_SUBMIT_CHECK, /* already submitted: MSG_LABEL_RECORDS_ALREADY_SUBMITTED */
    WIFI_RECORDS_ALREADY_SUBMITTED_WAIT,
    WIFI_RECORDS_SUBMIT,            /* "Submitting records": start the ranking session */
    WIFI_RECORDS_SUBMIT_READY_WAIT, /* collect the records */
    WIFI_RECORDS_SUBMIT_SCORE,      /* queue the score of ranked stat `step` (ten) */
    WIFI_RECORDS_SUBMIT_SCORE_WAIT,
    WIFI_RECORDS_UPDATE, /* "Updating records": start the session, allocate records_buffer */
    WIFI_RECORDS_WEEKLY_ROWS_READY_WAIT, /* last week's five rankings */
    WIFI_RECORDS_WEEKLY_ROWS_QUERY,
    WIFI_RECORDS_WEEKLY_ROWS_WAIT,
    WIFI_RECORDS_WEEKLY_PLACES_READY_WAIT, /* the player's places in last week's five */
    WIFI_RECORDS_WEEKLY_PLACES_QUERY,
    WIFI_RECORDS_WEEKLY_PLACES_WAIT,
    WIFI_RECORDS_REGULAR_ROWS_READY_WAIT, /* the first five stats' rankings */
    WIFI_RECORDS_REGULAR_ROWS_QUERY,
    WIFI_RECORDS_REGULAR_ROWS_WAIT,
    WIFI_RECORDS_REGULAR_PLACES_READY_WAIT, /* the player's places in the first five stats */
    WIFI_RECORDS_REGULAR_PLACES_QUERY,
    WIFI_RECORDS_REGULAR_PLACES_WAIT,
    WIFI_RECORDS_WRITE,         /* write the downloaded parts into the records object */
    WIFI_RECORDS_FAILED_NOTICE, /* MSG_LABEL_COMMUNICATION_FAILED */
    WIFI_RECORDS_FAILED_WAIT,
    WIFI_RECORDS_CANCELLED_NOTICE, /* the return button: MSG_LABEL_COMMUNICATION_CANCELED */
    WIFI_RECORDS_CANCELLED_WAIT,
    WIFI_RECORDS_FREE,  /* free records_buffer */
    WIFI_RECORDS_ERROR, /* the connection failed: error_update's error message */
    WIFI_RECORDS_ERROR_WAIT,
    WIFI_RECORDS_FINISHED, /* end */
};

/* WifiGame::page_state on WIFI_PAGE_VOICE_CHAT (voice_chat_page_update). WIFI_VCHAT_CLOSED and
 * WIFI_VCHAT_ERROR_DONE end it. */
enum WifiVoiceChatState {
    WIFI_VCHAT_FADE_OUT,
    WIFI_VCHAT_OPEN,          /* open RankingDisp and the voice chat */
    WIFI_VCHAT_FADE_IN_DELAY, /* eight frames */
    WIFI_VCHAT_FADE_IN_WAIT,
    WIFI_VCHAT_MENU, /* build the menu: view the rankings, quit the voice chat */
    WIFI_VCHAT_MENU_WAIT,
    WIFI_VCHAT_RANKINGS,    /* RankingDisp's pages until it is done */
    WIFI_VCHAT_QUIT_PROMPT, /* MSG_WFC_DISCONNECT_PROMPT */
    WIFI_VCHAT_QUIT_PROMPT_WAIT,
    WIFI_VCHAT_CLOSE,      /* fade out */
    WIFI_VCHAT_CLOSE_WAIT, /* close the voice chat and RankingDisp, fade in */
    WIFI_VCHAT_CLOSE_FADE_IN_WAIT,
    WIFI_VCHAT_CLOSED, /* end */
    WIFI_VCHAT_ERROR,  /* the connection failed: error_update's error message */
    WIFI_VCHAT_ERROR_WAIT,
    WIFI_VCHAT_UNK_15,     /* nothing enters it */
    WIFI_VCHAT_ERROR_DONE, /* end */
};

/* The voice chat menu's items (WIFI_VCHAT_MENU_WAIT). */
enum WifiVoiceChatMenuItem {
    WIFI_VCHAT_MENU_VIEW_RANKINGS,
    WIFI_VCHAT_MENU_QUIT,
};

/* WifiGame::page_state on WIFI_PAGE_EXCHANGE (exchange_page_update: the local friend code
 * exchange). WIFI_EXCHANGE_FINISHED ends it. */
enum WifiExchangeState {
    WIFI_EXCHANGE_ROSTER_CHECK, /* a full roster: MSG_WIFI_ROSTER_FULL */
    WIFI_EXCHANGE_ROSTER_FULL_WAIT,
    WIFI_EXCHANGE_WIRELESS_PROMPT, /* MSG_WIFI_WIRELESS_PROMPT */
    WIFI_EXCHANGE_WIRELESS_PROMPT_WAIT,
    WIFI_EXCHANGE_OPEN, /* open the wireless scene */
    WIFI_EXCHANGE_OPEN_WAIT,
    WIFI_EXCHANGE_MENU, /* build the menu: Search, Wait, Done */
    WIFI_EXCHANGE_MENU_WAIT,
    WIFI_EXCHANGE_PARENT,       /* Wait: send the game info as parent */
    WIFI_EXCHANGE_PARENT_DELAY, /* one second */
    WIFI_EXCHANGE_PARENT_WAIT,  /* for a child, or the return button */
    WIFI_EXCHANGE_SEARCH,       /* Search: as child */
    WIFI_EXCHANGE_SEARCH_WAIT,  /* take the first parent found, or the return button */
    WIFI_EXCHANGE_CHILD_CONNECT_WAIT,
    WIFI_EXCHANGE_NAMES, /* "Communicating": send the names (steps 1 and 2) */
    WIFI_EXCHANGE_NAMES_WAIT,
    WIFI_EXCHANGE_ACCEPT_PROMPT,      /* MSG_WIFI_EXCHANGE_PROMPT with the other player's names */
    WIFI_EXCHANGE_ACCEPT_PROMPT_WAIT, /* send the answer and the friend data (steps 3 and 4) */
    WIFI_EXCHANGE_TOKENS_WAIT,
    WIFI_EXCHANGE_STORE, /* both accepted: add the friend */
    WIFI_EXCHANGE_DONE_WAIT,
    WIFI_EXCHANGE_CANCELLED,   /* one declined: MSG_WIFI_EXCHANGE_CANCELED */
    WIFI_EXCHANGE_NOTICE_WAIT, /* the cancel or the failed registration's notice */
    WIFI_EXCHANGE_CLOSE,       /* Done: close the wireless scene */
    WIFI_EXCHANGE_CLOSE_WAIT,
    WIFI_EXCHANGE_FINISHED, /* end */
    WIFI_EXCHANGE_FAILED,   /* MSG_WIFI_EXCHANGE_FAILED (also on an error of the wireless scene) */
    WIFI_EXCHANGE_FAILED_WAIT,
};

/* The exchange menu's items (WIFI_EXCHANGE_MENU_WAIT). */
enum WifiExchangeMenuItem {
    WIFI_EXCHANGE_MENU_SEARCH,
    WIFI_EXCHANGE_MENU_WAIT_FOR_CHILD,
    WIFI_EXCHANGE_MENU_DONE,
};

/* WifiGame::friendcode_result: Friendcode's result (friendcode_result_set). */
enum WifiFriendcodeResult {
    WIFI_FRIENDCODE_PENDING,
    WIFI_FRIENDCODE_ENTERED,   /* a valid code: on to the friend's name */
    WIFI_FRIENDCODE_CANCELLED, /* back to the roster */
};

/* WifiGame::error_state (error_update, which returns it): the Wi-Fi system's error message, then
 * its state. */
enum WifiErrorState {
    WIFI_ERROR_SHOW,           /* show the error message (wifi_error_show) */
    WIFI_ERROR_WAIT,           /* OK: acknowledge it */
    WIFI_ERROR_STATUS_WAIT,    /* the Wi-Fi system's next state */
    WIFI_ERROR_LOGGED_IN,      /* WIFI_STATE_LOGGED_IN again */
    WIFI_ERROR_LOGGED_OUT,     /* WIFI_STATE_IDLE, _RANK_IDLE or _SHUTDOWN */
    WIFI_ERROR_POWER_OFF,      /* WIFI_STATE_FATAL: MSG_WFC_TURN_POWER_OFF */
    WIFI_ERROR_POWER_OFF_WAIT, /* stays here */
};

struct WifiGame : ObjectNode {
    WifiGame();
    virtual ~WifiGame();
    virtual bool update(); /* the pages */
    virtual void render();
    virtual void vblank();

    void display_init();
    void lists_clear();
    void record_label_load(int stat, char *out); /* RankingDisp */
    void exchange_page_update();
    void records_page_update();
    void voice_chat_page_update();
    void connect_page_update();
    void error_reset();
    WifiErrorState error_update();
    void friendcode_result_set(WifiFriendcodeResult result); /* Friendcode */
    void save_needed_set();                                  /* FriendList */
    void choice_open(bool single);
    void choice_hide();
    void choice_reset(int top);
    int choice_update();
    int touch_hit(const short *rects, int start, int end);
    WifiTouchPhase touch_phase_get(int key);
    void return_button_visible_set(bool visible);
    bool touch_released(int key);
    void panel_message_set(const char *text);
    void panel_message_clear();
    int text_create(const char *text, short x, short y, u8 z, u8 color);
    void text_release(int slot);
    int text_slot_take();
    int message_create(MessageBank bank, int id, int x, short y, u8 z, u8 color);
    int window_text_set(char *text, int x, int y, u8 z, u8 color);
    bool window_text_step();
    void window_text_clear();
    void records_collect();
    int container_wonderful_points(ContainerKind container, int pages);
    void weekly_rank_points_add(unsigned int place);
    bool banned_word_in_name(char *name);

    s32 unk_014;         /* the constructor: 0; nothing reads it */
    s32 unk_018[7];      /* the constructor: 0, but [2] and [3] 1 */
    s32 unk_034[7];      /* the constructor: -1 */
    u64 render_ticks;    /* render: the billboard pass's ticks */
    OSTick widget_ticks; /* render: the widget pass's ticks */
    /* FieldScene's third render timing (the scenes time their passes alike: billboards, widgets,
     * models); this scene draws no models and never sets it. */
    OSTick model_ticks;
    /* WorldSceneId: the destructor requests it; WORLD_SCENE_NONE while the scene runs */
    WorldSceneId next_scene;
    CellSprite *background; /* drawn while background_visible */
    XbbTable *gfx_table;
    u8 *gfx;
    CellSprite *window;                        /* the message window, drawn while a block is up */
    Cell *choice_buttons[WIFI_CHOICE_BUTTONS]; /* two choices, then the single one */
    Cell *return_button;
    Cell *dog_cells[2];               /* the running dog, then its shadow */
    Cell *vchat_icon;                 /* voice_chat07 */
    Cell *comm_icons[2];              /* communication_icon: its look 1 or 0, by the menu */
    u16 return_pressed;               /* touch_released: the key is held */
    Msg *texts[WIFI_TEXT_SLOT_COUNT]; /* text_create's slots */
    MsgSelect *menu;
    s32 shown_parts;                                                   /* WifiGameShown */
    s32 unk_4AC;                                                       /* the constructor: -1 */
    char window_blocks[WIFI_WINDOW_TEXT_COUNT][WIFI_WINDOW_TEXT_SIZE]; /* window_text_set */
    s32 window_block_slots[WIFI_WINDOW_TEXT_COUNT]; /* the blocks' text slots, -1 none */
    u8 window_z;
    u8 window_color; /* the window text's FontColor (text_create's color) */
    s16 window_x;
    s16 window_y;
    s32 window_blocks_left; /* blocks left to create */
    s32 next_window_block;  /* the next one to create */
    /* a button's pressed look (WIFI_CHOICE_PRESS_FRAMES, WIFI_CHOICE_CHOSEN) */
    s16 choice_timers[WIFI_CHOICE_BUTTONS];
    WifiGamePage page;
    s32 page_state; /* the page's own states: WifiConnectState, WifiRecordsState, ... */
    WifiErrorState error_state;
    WifiGamePage return_page; /* the page after the save or the Wi-Fi shutdown */
    s32 page_timer;           /* frames before the next step (fades, the menu's send) */
    WifiFriendcodeResult friendcode_result;
    WifiRankingTask ranking_task;
    WifiLoginMode login_mode;
    char friend_code[13];       /* Friendcode's digits (update) */
    char friend_name[13];       /* InputScreen INPUT_MODE_FRIEND_NAME (update) */
    char friend_ranch_name[13]; /* InputScreen INPUT_MODE_FRIEND_RANCH_NAME (update) */
    s32 save_needed;            /* the roster, rankings, name or user info changed */
    bool background_visible;
    u8 unk_6A9[7]; /* no code touches these bytes */
    RTCDate date;  /* connect_page_update: the server's date and time (Japan's time) */
    RTCTime time;
    s32 step;                        /* the record or stat a page loop is on */
    s32 gift_count;                  /* update: the reward items the uploaded records earn */
    RankingDownload *records_buffer; /* records_page_update: the downloaded rankings */
    u16 records_flags;               /* WifiRecordsPart: the parts downloaded */
    u8 unk_6DA[6];                   /* no code touches these bytes */
    Wifisystem *wifi_system;         /* while its page is open */
    Friendcode *friendcode;          /* while its page is open */
    FriendList *friend_list;         /* while its page is open */
    InputScreen *input_screen;       /* while its page is open */
    ChatLobby *chat_lobby;           /* while its page is open */
    RankingDisp *ranking;            /* while its page is open */
    WmExchangeNode *exchange_node;   /* while the local exchange is open */
    SubVChatRoom *panel; /* the upper screen, except on the roster's and the name entries' pages */
    bool exchange_open;  /* exchange_page_update: the local (DS Wireless) exchange is open */
    s32 send_timer;      /* exchange_page_update: frames before the first packet */
    WifiExchangePacket packet;     /* the packet this console sends */
    WifiExchangePacket parents[3]; /* the parents found (the game info sent as parent) */
    char peer_name[13];
    char peer_ranch_name[13];
    u8 peer_answer;           /* the other console's answer to the exchange */
    DWCFriendData peer_token; /* the other console's friend data */
    s32 touch_key;            /* touch_hit: the key touched, or WIFI_TOUCH_HIT_NONE */
    WifiTouchPhase touch_phase;
};

IOH_CHECK_OFFSET(WifiGame, unk_034, 0x34);
IOH_CHECK_OFFSET(WifiGame, render_ticks, 0x50);
IOH_CHECK_OFFSET(WifiGame, next_scene, 0x68);
IOH_CHECK_OFFSET(WifiGame, choice_buttons, 0x7C);
IOH_CHECK_OFFSET(WifiGame, return_pressed, 0xA0);
IOH_CHECK_OFFSET(WifiGame, texts, 0xA4);
IOH_CHECK_OFFSET(WifiGame, shown_parts, 0x4A8);
IOH_CHECK_OFFSET(WifiGame, window_block_slots, 0x634);
IOH_CHECK_OFFSET(WifiGame, window_x, 0x646);
IOH_CHECK_OFFSET(WifiGame, window_blocks_left, 0x64C);
IOH_CHECK_OFFSET(WifiGame, choice_timers, 0x654);
IOH_CHECK_OFFSET(WifiGame, error_state, 0x664);
IOH_CHECK_OFFSET(WifiGame, friendcode_result, 0x670);
IOH_CHECK_OFFSET(WifiGame, save_needed, 0x6A4);
IOH_CHECK_OFFSET(WifiGame, records_buffer, 0x6D4);
IOH_CHECK_OFFSET(WifiGame, friend_code, 0x67C);
IOH_CHECK_OFFSET(WifiGame, date, 0x6B0);
IOH_CHECK_OFFSET(WifiGame, step, 0x6CC);
IOH_CHECK_OFFSET(WifiGame, packet, 0x708);
IOH_CHECK_OFFSET(WifiGame, peer_name, 0x788);
IOH_CHECK_OFFSET(WifiGame, peer_token, 0x7A4);
IOH_CHECK_SIZE(WifiExchangePacket, 0x20);
IOH_CHECK_SIZE(RankingDownload, 0xAB0);
IOH_CHECK_OFFSET(WifiGame, wifi_system, 0x6E0);
IOH_CHECK_OFFSET(WifiGame, exchange_node, 0x6F8);
IOH_CHECK_OFFSET(WifiGame, panel, 0x6FC);
IOH_CHECK_OFFSET(WifiGame, touch_phase, 0x7B4);

#endif /* IOH_WIFIGAME_HPP */
