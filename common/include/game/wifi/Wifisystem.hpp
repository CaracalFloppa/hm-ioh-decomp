/* Wifisystem.hpp: the Wi-Fi mode's connection system.
 *
 * One ObjectNode, Wifisystem, drives the connection each frame; the state is the file's statics,
 * which its free functions (the DWC wrappers WifiGame and its child screens call) read and write;
 * WifiGame reads wifi_silent_shutdown itself. The destructor leaves WIFI_STATE_GONE. The DWC
 * allocator's blocks are kept in wifi_alloc_table. */
#ifndef IOH_WIFISYSTEM_HPP
#define IOH_WIFISYSTEM_HPP

#include <nitro/rtc.h>
#include <base/dwc_account.h>
#include <base/dwc_ranking.h>

#include "common/types.h"

#include "game/game_state/records_object.hpp"

#include "system/objects/object_node.hpp"

/* DWC's allocations (wifi_mem_alloc / wifi_mem_free): up to WIFI_ALLOC_SLOTS blocks at once, each
 * handed out WIFI_ALLOC_ALIGN-byte aligned from a heap block that much larger. */
#define WIFI_ALLOC_SLOTS 1024
#define WIFI_ALLOC_ALIGN 32
/* Wifisystem's constructor clears only the first 64 slots */
#define WIFI_ALLOC_SLOTS_CLEARED 64

/* The consoles of a match, by AID (DWC_SetupGameServer's limit): their names, receive buffers and
 * timeouts. */
#define WIFI_PLAYERS 4
#define WIFI_RECV_BUFFER_SIZE 0x1000
#define WIFI_RECV_TIMEOUT_MS 10000 /* DWC_SetRecvTimeoutTime */

/* Frames the connection waits before it gives up: joining a friend's room (the host waits without a
 * limit), a ranking put or get (then DWC_RnkCancelProcess). */
#define WIFI_MATCH_TIMEOUT_FRAMES 3600
#define WIFI_RANK_TIMEOUT_FRAMES 1200

#define WIFI_ERROR_MESSAGE_SIZE 385 /* the error message's buffer */
/* The error code after the message: five digits, shown for codes from 10000 (the top digit's
 * place) */
#define WIFI_ERROR_CODE_DIGITS 5
#define WIFI_ERROR_CODE_TOP_PLACE 10000

/* DWC's error codes as wifi_error_message_build reads them, made positive (DWC reports -code). The
 * bands are the DWC library's: the NAS login server's results (its auth library: 20000 + the
 * server's result code, 23000 + an HTTP status), the service locator's (dwc_svl.h's
 * DWC_SVL_ERROR_BASENUM and _HTTPBASENUM), the access-point connection's (the AC library's
 * DWC_AC_ECODE_* codes, a band of 100 each), the download add-in's and the sequences'
 * (dwc_error.h's DWC_ECODE_SEQ_*). The _LAST and _SETTINGS_LAST names are the band edges the
 * message choice tests: in the AC bands the first four codes ask the player to check the
 * settings. */
enum WifiErrorCode {
    WIFI_ECODE_NAS_ERROR = 20100, /* the NAS's error results start here */
    /* DWC_ERROR_AUTH_STOP_SERVICE's code; also a reply DWC cannot read */
    WIFI_ECODE_NAS_STOP_SERVICE = 20101,
    WIFI_ECODE_NAS_ACCOUNT_EXPIRED = 20108, /* DWCAUTH_E_NASACCTEXPIRE */
    WIFI_ECODE_NAS_OUT_OF_SERVICE = 20110,  /* DWC_ERROR_AUTH_OUT_OF_SERVICE's code */
    WIFI_ECODE_NAS_LAST = 20999,
    WIFI_ECODE_NAS_HTTP = 23000, /* + the NAS reply's HTTP status */
    WIFI_ECODE_NAS_HTTP_LAST = 23999,
    WIFI_ECODE_SVL = 24000, /* DWC_SVL_ERROR_BASENUM, then DWC_SVL_ERROR_HTTPBASENUM (25000) */
    WIFI_ECODE_SVL_HTTP_LAST = 25999,
    /* DWC_ECODE_SEQ_ADDINS + DWC_ECODE_FUNC_ND: the download add-in */
    WIFI_ECODE_ADDINS_ND = 31000,
    WIFI_ECODE_ADDINS_ND_LAST = 31999,
    WIFI_ECODE_AC_DISCONNECTED = 50000,     /* DWC_AC_ECODE_DISCONNECTED */
    WIFI_ECODE_AC_AP_NOT_FOUND = 50099,     /* DWC_AC_ECODE_AP_NOT_FOUND */
    WIFI_ECODE_AC_SSID_MISMATCH = 51099,    /* DWC_AC_ECODE_SSID_MISMATCH */
    WIFI_ECODE_AC_USB_UNREACHABLE = 51103,  /* the code MSG_WFC_USB_CONNECTOR_UNREACHABLE answers */
    WIFI_ECODE_AC_WEP_FAILURE_LAST = 51198, /* the band of DWC_AC_ECODE_WEP_FAILURE (51100) */
    WIFI_ECODE_AC_OVER_CAPACITY = 51200,    /* DWC_AC_ECODE_OVER_CAPACITY */
    WIFI_ECODE_AC_OVER_CAPACITY_LAST = 51299,
    WIFI_ECODE_AC_NOT_CONNECTED = 51300, /* DWC_AC_ECODE_NOT_CONNECTED */
    WIFI_ECODE_AC_NOT_CONNECTED_LAST = 51398,
    WIFI_ECODE_AC_DHCP = 52000, /* DWC_AC_ECODE_DHCP */
    WIFI_ECODE_AC_DHCP_SETTINGS_LAST = 52003,
    WIFI_ECODE_AC_DHCP_LAST = 52098,
    WIFI_ECODE_AC_NETCHECK_DNS = 52100, /* DWC_AC_ECODE_NETCHECK_DNS */
    WIFI_ECODE_AC_NETCHECK_DNS_SETTINGS_LAST = 52103,
    WIFI_ECODE_AC_NETCHECK_DNS_LAST = 52198,
    WIFI_ECODE_AC_NETCHECK_1 = 52200, /* DWC_AC_ECODE_NETCHECK_1 */
    WIFI_ECODE_AC_NETCHECK_1_SETTINGS_LAST = 52203,
    WIFI_ECODE_AC_NETCHECK_1_LAST = 52298,
    WIFI_ECODE_AC_NETCHECK_2 = 52300, /* DWC_AC_ECODE_NETCHECK_2 */
    WIFI_ECODE_AC_NETCHECK_2_LAST = 52399,
    WIFI_ECODE_AC_AUTH_1 = 53000, /* DWC_AC_ECODE_AUTH_1, then _AUTH_2 and _AUTH_3 (53100, 53200) */
    WIFI_ECODE_AC_AUTH_3_LAST = 53299,
    /* DWC_ERROR_DISCONNECTED's code: 54000 + the access point's type */
    WIFI_ECODE_DISCONNECTED_AP = 54000,
    WIFI_ECODE_DISCONNECTED_AP_LAST = 54099,
    WIFI_ECODE_SEQ_LOGIN = 60000,        /* DWC_ECODE_SEQ_LOGIN: the sequence codes from here up */
    WIFI_ECODE_MATCH_SC_CL_FAIL = 80430, /* DWC_ECODE_SEQ_MATCH + DWC_ECODE_TYPE_SC_CL_FAIL */
};

#define WIFI_JST_HOURS 9 /* Japan's time: DWC's (UTC) plus nine hours (wifi_datetime_jst) */
/* the player's name as the login screen name (wifi_login_name_build) */
#define WIFI_LOGIN_NAME_CHARS 6
/* wifi_login_name_build: the name codes from here up are looked up in the table of accented
 * letters; the table's first 30 letters are below it and pass through as they are */
#define WIFI_LOGIN_NAME_MAPPED_FIRST 0xC0
#define WIFI_EVAL_EVERY_PLAYER 0x7FFFFF /* wifi_eval_player_callback: every player rated the same */

struct Wifisystem : ObjectNode {
    Wifisystem();
    virtual ~Wifisystem();
    virtual bool update();
};

/* The ranking records and the friend list's status (Wifisystem.cpp's state). */
struct WifiRankRecord { /* the ranking user data, checksummed */
    u16 checksum;       /* MATH_CalcChecksum8 over size bytes, taken as 0 */
    u8 size;            /* sizeof(WifiRankRecord) */
    u8 name[12];
    /* wifi_rank_score_queue's kind; wifi_rank_rows_copy returns it as RankRecord::title_prefix */
    u8 title_prefix;
};

struct WifiRankGet { /* DWC_RnkGetScoreAsync's parameter block (the head of a DWCRnkGetParam) */
    u32 size;        /* of the query mode's struct below */
    /* DWCRnkGetParam's union: the two query modes wifi_rank_query fills. */
    union {
        struct {
            u32 sort;
            u32 since;
        } order;
        struct {
            u32 sort;
            u32 limit;
            u32 since;
        } toplist;
    };
};

struct WifiFriendStatus {
    u8 status; /* DWC_GetFriendStatusSC's result */
    u8 num_entry;
};

/* One DWC allocation: the heap block and the 32-byte aligned address handed out. */
struct WifiAlloc {
    u8 *block;
    u8 *aligned;
};

/* The Wi-Fi system's state (wifi_state_get), one wifi_state_<name> function each
 * (wifi_state_update). A state function returns the next state; the screens start the ranking or
 * the login from WIFI_STATE_IDLE and watch for the others. */
enum WifiState {
    WIFI_STATE_INET_START, /* connect to the access point */
    WIFI_STATE_INET_WAIT,  /* wait for the connection */
    WIFI_STATE_IDLE,       /* connected: wifi_rank_begin or wifi_login_begin */
    WIFI_STATE_RANK_INIT,  /* start the ranking library */
    WIFI_STATE_RANK_IDLE,  /* ready for a put or a get */
    WIFI_STATE_RANK_PUT,   /* put the score */
    WIFI_STATE_RANK_GET,   /* get the scores */
    WIFI_STATE_RANK_PUT_WAIT,
    WIFI_STATE_RANK_GET_WAIT,
    WIFI_STATE_RANK_GET_DONE, /* the scores are in */
    WIFI_STATE_RANK_CANCEL,
    WIFI_STATE_RANK_STOP, /* stop the ranking library (also a failed put or get) */
    WIFI_STATE_LOGIN,
    WIFI_STATE_LOGIN_WAIT,
    WIFI_STATE_INGAMESN_INVALID, /* the server refused the player's name */
    WIFI_STATE_LOGGED_IN,
    WIFI_STATE_MATCH_ANYBODY,
    WIFI_STATE_MATCH_FRIENDS,
    WIFI_STATE_GAME_SERVER,      /* host a server for friends to join */
    WIFI_STATE_GAME_SERVER_JOIN, /* join a friend's server */
    WIFI_STATE_MATCH_WAIT,
    WIFI_STATE_UNK_15, /* nothing enters it */
    WIFI_STATE_MATCHED,
    WIFI_STATE_CLOSE_CONNECTIONS,
    WIFI_STATE_LOGOUT,
    WIFI_STATE_SHUTDOWN, /* shut everything down; wifi_error_check stops from here on */
    WIFI_STATE_SHUTDOWN_DONE,
    WIFI_STATE_UNK_1B,        /* nothing enters it */
    WIFI_STATE_ERROR,         /* a DWC error or a disconnect (wifi_error_check): wifi_error_show */
    WIFI_STATE_ERROR_ROUTE,   /* the error screen: once acknowledged, where to go back to */
    WIFI_STATE_ERROR_MESSAGE, /* a disconnect's message text */
    WIFI_STATE_FATAL,         /* DWC_ETYPE_FATAL: the screens ask to turn the power off */
    WIFI_STATE_UNK_20,        /* nothing enters these */
    WIFI_STATE_UNK_21,
    WIFI_STATE_UNK_22, /* wifi_state_update runs no state from here on */
    WIFI_STATE_GONE,   /* no Wi-Fi account, or the system is gone */
};

/* Wifisystem.cpp's s_request: where wifi_state_error_route goes back to after a light error. */
enum WifiRequest {
    WIFI_REQUEST_NONE,    /* WIFI_STATE_IDLE */
    WIFI_REQUEST_STARTED, /* a ranking or a login was begun: WIFI_STATE_LOGGED_IN */
    WIFI_REQUEST_UNK_2,   /* never set: WIFI_STATE_RANK_STOP */
};

/* The status string the game sets for itself (Wifisystem.cpp's s_status_texts, by the player's
 * gender: "ma", "fe") and reads back from a friend's (ChatLobby::friend_poll: the friend's face) is
 * two letters. */
#define WIFI_STATUS_TEXT_LEN 2

/* The file's functions the Wi-Fi screens call (free functions on the state). */
void wifi_vchat_frame_update(void);
const WifiFriendStatus *wifi_friend_status(int idx, char *status_string);
bool wifi_room_host_begin(void);
bool wifi_room_join_begin(int friend_index);
WifiState wifi_error_show(void);
void wifi_error_ack(void);
WifiState wifi_state_get(void);
int wifi_my_aid(void);
char *wifi_error_message_get(void);
bool wifi_player_name_take_changed(int aid, char *dst);
bool wifi_rank_score_queue(unsigned int category, unsigned char title_prefix, unsigned int score,
                           unsigned char *user_data, unsigned int size);
bool wifi_rank_query(DWCRnkGetMode mode, u32 category, u32 since);
bool wifi_rank_rows_copy(
    RankRecord *rows); /* the rows into a records grid's row (RecordsObject's) */
bool wifi_rank_place_store(StatEntry *stat); /* the player's rank as the stat's place */
bool wifi_datetime_jst(RTCDate *date, RTCTime *time);

/* wifi_error_message_build sets it when no access point could be used: WifiGame::update then
 * closes the connection without its messages, and clears it. */
extern bool wifi_silent_shutdown;
extern WifiAlloc wifi_alloc_table[WIFI_ALLOC_SLOTS];

bool wifi_account_is_valid(void);
void wifi_buddy_friend_callback(int index, void *param);
void wifi_error_check(void);
void wifi_error_message_build(void);
void wifi_error_message_clear(void);
int wifi_eval_player_callback(int index, void *param);
void wifi_friend_deleted_callback(int deleted_index, int src_index, void *param);
void wifi_friend_status_callback(int index, u8 status, const char *status_string, void *param);
bool wifi_friends_changed_take(void);
bool wifi_is_initialized(void);
int wifi_link_level(void);
bool wifi_login_begin(void);
void wifi_login_name_build(unsigned char *name, unsigned short *out);
bool wifi_logout_begin(void);
void wifi_name_packet_send(void);
void wifi_new_client_callback(int index, void *param);
bool wifi_rank_begin(void);
bool wifi_rank_cancel(void);
void wifi_recv_timeout_callback(u8 aid);
int wifi_rank_result_get(void);
bool wifi_shutdown_begin(void);
bool wifi_start(void);
WifiState wifi_state_close_connections(void);
WifiState wifi_state_error_message(void);
WifiState wifi_state_error_route(void);
WifiState wifi_state_game_server(void);
WifiState wifi_state_game_server_join(void);
WifiState wifi_state_idle(void);
WifiState wifi_state_inet_start(void);
WifiState wifi_state_inet_wait(void);
WifiState wifi_state_ingamesn_invalid(void);
WifiState wifi_state_logged_in(void);
WifiState wifi_state_login(void);
WifiState wifi_state_login_wait(void);
WifiState wifi_state_logout(void);
WifiState wifi_state_match_anybody(void);
WifiState wifi_state_match_friends(void);
WifiState wifi_state_match_wait(void);
WifiState wifi_state_matched(void);
WifiState wifi_state_rank_cancel(void);
WifiState wifi_state_rank_get_start(void);
WifiState wifi_state_rank_get_done(void);
WifiState wifi_state_rank_get_wait(void);
WifiState wifi_state_rank_idle(void);
WifiState wifi_state_rank_init(void);
WifiState wifi_state_rank_put(void);
WifiState wifi_state_rank_put_wait(void);
WifiState wifi_state_rank_stop(void);
WifiState wifi_state_shutdown(void);
bool wifi_state_update(void);
void wifi_user_recv_callback(u8 aid, u8 *data, int size);
void wifi_user_send_callback(int size, u8 aid);
bool wifi_vchat_close(void);
bool wifi_vchat_open(void);

#endif /* IOH_WIFISYSTEM_HPP */
