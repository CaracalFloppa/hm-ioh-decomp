/* Wifisystem.cpp: the Wi-Fi mode's connection system: the ObjectNode that runs the connection state
 * machine each frame. The class and the state are in game/wifi/Wifisystem.hpp. The free functions
 * after the class are the DWC wrappers the Wi-Fi screens call and the state machine's steps; each
 * step returns the next state. */
#include "game/wifi/Wifisystem.hpp"

#include <nitro/os.h>
#include <nitro/mi/memory.h>
#include <nitro/math/checksum.h>
#include <nitro/rtc.h>
#include <dwc.h>
#include <vct.h>
#include <string.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/wifi/friend_roster.hpp"
#include "game/wifi/wifi_voice_chat.hpp"

#include "system/text/MessageManager.hpp"
#include "system/text/sjis.hpp"

/* This file's functions. */
bool wifi_state_update(void);
void *wifi_mem_alloc(DWCAllocType name, u32 size, int align);
void wifi_mem_free(DWCAllocType name, void *memory, u32 size);
bool wifi_account_is_valid(void);
void wifi_error_message_build(void);
WifiState wifi_state_inet_start(void);
WifiState wifi_state_inet_wait(void);
WifiState wifi_state_idle(void);
WifiState wifi_state_login(void);
WifiState wifi_state_login_wait(void);
WifiState wifi_state_logged_in(void);
WifiState wifi_state_match_anybody(void);
WifiState wifi_state_match_friends(void);
WifiState wifi_state_game_server(void);
WifiState wifi_state_game_server_join(void);
WifiState wifi_state_match_wait(void);
WifiState wifi_state_matched(void);
WifiState wifi_state_close_connections(void);
WifiState wifi_state_logout(void);
WifiState wifi_state_rank_init(void);
WifiState wifi_state_rank_idle(void);
WifiState wifi_state_rank_put(void);
WifiState wifi_state_rank_put_wait(void);
WifiState wifi_state_rank_get_start(void);
WifiState wifi_state_rank_get_wait(void);
WifiState wifi_state_rank_get_done(void);
WifiState wifi_state_rank_cancel(void);
WifiState wifi_state_rank_stop(void);
int wifi_rank_result_get(void);
WifiState wifi_state_shutdown(void);
WifiState wifi_state_ingamesn_invalid(void);
WifiState wifi_state_error_message(void);
WifiState wifi_state_error_route(void);
void wifi_error_check(void);
void wifi_login_callback(DWCError error, int profile_id, void *param);
int wifi_eval_player_callback(int index, void *param);
void wifi_matched_callback(DWCError error, BOOL cancel, void *param);
void wifi_game_server_matched_callback(DWCError error, BOOL cancel, BOOL is_self, BOOL is_server,
                                       int index, void *param);
void wifi_new_client_callback(int index, void *param);
void wifi_recv_timeout_callback(u8 aid);
void wifi_login_name_build(unsigned char *name, unsigned short *out);
void wifi_error_message_clear(void);
void wifi_user_send_callback(int size, u8 aid);
void wifi_user_recv_callback(u8 aid, u8 *data, int size);
void wifi_connection_closed_callback(DWCError error, BOOL is_local, BOOL is_server, u8 aid,
                                     int index, void *param);
void wifi_servers_updated_callback(DWCError error, BOOL changed, void *param);
void wifi_buddy_friend_callback(int index, void *param);
void wifi_friend_deleted_callback(int deleted_index, int src_index, void *param);
void wifi_friend_status_callback(int index, u8 status, const char *status_string, void *param);
void wifi_name_packet_send(void);

// --------------------
// CONSTANTS
// --------------------

/* The game's identity on Nintendo's servers: the friend matching's, and the rankings' key. */
#define WIFI_PRODUCT_ID 0x2c18
#define WIFI_GAME_NAME "harmooniohds"
#define WIFI_GAME_SECRET "iCyIlW"
#define WIFI_RANKING_KEY "TJwFVuWaOKCpgpGFISTc000222e500004dc700008000500a1c0eharmooniohds"

#define WIFI_NAME_SEND_FRAMES 180 /* a matched console sends its player's name again after these */

// --------------------
// DATA
// --------------------

/* The name packet's magic. */
static const unsigned char s_name_magic[] = {'_', 'N', 'A', 'M'};

/* The own status strings, by the player's gender. */
static const char *s_status_texts[] = {"ma", "fe"};

// --------------------
// TYPES
// --------------------

/* The game's DWC release's DWCInetControl: its first four members (the header in vendor/ is from a
 * newer release, which adds the WDS state after them). */
struct WifiInetControl {
    int ac_state;
    u16 state;
    u16 online;
    u16 dma_no;
    u16 power_mode;
};

/* The connection error and the message that shows it. */
struct WifiError {
    s32 error;      /* DWC_GetLastErrorEx's */
    s32 code;       /* its error code */
    u8 shown;       /* on screen, waiting for the player to dismiss it */
    u8 unk_09;      /* read beside lost_host before both error routes; nothing sets it */
    bool lost_host; /* the room's host is gone */
    char *message;  /* the error text */
};

/* The connection state. */
static bool s_match_failed; /* the match failed */
static bool s_rank_ready;   /* DWC_RnkInitialize done */
static bool s_matched;
static bool s_logged_in;
static bool s_initialized; /* DWC started (wifi_start) */
static bool s_connected;
static bool s_vchat_open;  /* the voice-chat session is running */
static u8 s_request;       /* WifiRequest */
bool wifi_silent_shutdown; /* WifiGame closes the connection without its messages */
static bool s_friends_changed;
static u16 s_name_send_timer;
static s32 s_is_game_client; /* 0 game server set up, 1 connected to one */
static s32 s_frames;         /* Wifisystem::update counts them */
static s32 s_profile_id;     /* the login callback's */
static s32 s_rank_result;    /* the last DWC ranking call's */
static s32 s_rank_timeout;
static s32 s_match_timeout;
static WifiState s_state;
static WifiInetControl s_inet;
static WifiError s_error;

/* Shift-JIS characters and their Unicode values (nothing reads the table). */
static const unsigned short s_sjis_unicode[][2] = {
    {0x838F, 0x30EF}, {0x8392, 0x30F2}, {0x8393, 0x30F3}, {0x8394, 0x30F4}, {0x8149, 0x0021},
    {0x8148, 0x003F}, {0x815B, 0x30FC}, {0x8140, 0x0020}, {0x8145, 0x2022}, {0x8143, 0x002C},
    {0x8144, 0x002E}, {0x819B, 0x25CB}, {0x81A0, 0x25A1}, {0x81A2, 0x25B3}, {0x817E, 0x00D7},
    {0x8199, 0x2606}, {0x81CD, 0x0020},
};

// --------------------
// FUNCTIONS
// --------------------

Wifisystem::Wifisystem()
{
    int i;

    s_state = WIFI_STATE_INET_START;
    for (i = 0; i < WIFI_ALLOC_SLOTS_CLEARED; i++) {
        wifi_alloc_table[i].block = 0;
        wifi_alloc_table[i].aligned = 0;
    }
    s_error.shown = 0;
    s_error.unk_09 = 0;
    s_error.lost_host = false;
    s_error.message = 0;
}

static s32 s_rank_put_category;
static s32 s_rank_score;
static WifiRankRecord s_rank_record;                      /* the ranking user data */
static u16 s_login_name[16];                              /* DWC_LoginAsync's in-game screen name */
static u8 s_names[WIFI_PLAYERS][FRIEND_ROSTER_NAME_SIZE]; /* the connected players' names, by AID */
static WifiFriendStatus s_friend_statuses[FRIEND_ROSTER_FRIENDS];
static DWCRnkGetMode s_rank_mode;
static u32 s_rank_get_category; /* the query's category */
static WifiRankGet s_rank_get;
u32 unk_0218627C[0x40]; /* nothing reads it */
static DWCFriendsMatchControl s_friends_match;
WifiAlloc wifi_alloc_table[WIFI_ALLOC_SLOTS]; /* DWC's allocations */
static u8 s_recv_buffers[WIFI_PLAYERS][WIFI_RECV_BUFFER_SIZE];
u8 unk_0218D194[4]; /* nothing reads it */
static u8 s_name_changed
    [WIFI_PLAYERS]; /* by AID: the name changed since wifi_player_name_take_changed read it */
static u8 s_friend_indices[32]; /* the friend to match (DWC_ConnectToFriendsAsync's list) */
static u8 s_name_packet[16];    /* "_NAM" and the player's name, sent to every console */
u8 unk_0218D1CC[0x1f4];         /* nothing reads it */
static u8 s_dwc_work[DWC_INIT_WORK_SIZE] ATTRIBUTE_ALIGN(32); /* DWC_Init's work area */

Wifisystem::~Wifisystem()
{
    s_state = WIFI_STATE_GONE;
}

bool Wifisystem::update()
{
    s_frames++;
    wifi_state_update();
    return true;
}

/* In a match (WIFI_STATE_MATCHED) with the voice chat open, run it. */
void wifi_vchat_frame_update(void)
{
    if (s_state != WIFI_STATE_MATCHED)
        return;
    if (!s_vchat_open)
        return;
    VCT_Main();
}

/* Start DWC and install the allocator after clearing its table. */
bool wifi_start(void)
{
    int i;

    if (DWC_Init(s_dwc_work) == DWC_INIT_RESULT_DESTROY_OTHER_SETTING) {
        s_initialized = 0;
    } else {
        s_initialized = 1;
        for (i = 0; i < WIFI_ALLOC_SLOTS; i++) {
            wifi_alloc_table[i].aligned = 0;
            wifi_alloc_table[i].block = 0;
        }
        DWC_SetMemFunc(wifi_mem_alloc, wifi_mem_free);
    }
    return s_initialized;
}

bool wifi_is_initialized(void)
{
    return s_initialized;
}

/* DWC's allocator: a heap block 32 bytes larger, handed out 32-byte aligned. */
void *wifi_mem_alloc(DWCAllocType name, u32 size, int align)
{
    int i;
    int lock = OS_DisableInterrupts();
    int pad = size & (WIFI_ALLOC_ALIGN - 1);
    int block;
    int ofs;

    if (pad != 0) {
        pad = WIFI_ALLOC_ALIGN - pad;
        size += pad;
    }
    for (i = 0; i < WIFI_ALLOC_SLOTS; i++) {
        if (wifi_alloc_table[i].block == 0) {
            wifi_alloc_table[i].block = new ("Wifisystem.cpp(342)") u8[size + WIFI_ALLOC_ALIGN];
            break;
        }
    }
    if (i < WIFI_ALLOC_SLOTS) {
        block = (int)wifi_alloc_table[i].block;
        ofs = block & (WIFI_ALLOC_ALIGN - 1);
        if (ofs == 0)
            ofs = WIFI_ALLOC_ALIGN;
        size = WIFI_ALLOC_ALIGN - ofs + block; /* from here on the aligned address */
        wifi_alloc_table[i].aligned = (u8 *)size;
    } else {
        size = 0;
    }
    OS_RestoreInterrupts(lock);
    return (u8 *)size;
}

/* DWC's free. */
void wifi_mem_free(DWCAllocType name, void *memory, u32 size)
{
    int lock;
    int i;

    if (memory == 0)
        return;
    lock = OS_DisableInterrupts();
    for (i = 0; i < WIFI_ALLOC_SLOTS; i++) {
        u8 *aligned = wifi_alloc_table[i].aligned;
        if (aligned == memory) {
            delete[] wifi_alloc_table[i].block;
            wifi_alloc_table[i].aligned = 0;
            wifi_alloc_table[i].block = 0;
            break;
        }
    }
    OS_RestoreInterrupts(lock);
}

/* Whether the save's Wi-Fi user data belongs to this DS. */
bool wifi_account_is_valid(void)
{
    return DWC_CheckValidConsole(FriendRoster::instance()->user_data_get()) != 0;
}

/* A friend's status (and its status string). */
const WifiFriendStatus *wifi_friend_status(int idx, char *status_string)
{
    unsigned char max_entry;
    WifiFriendStatus *friend_status = &s_friend_statuses[idx];
    int result;

    result = DWC_GetFriendStatusSC(FriendRoster::instance()->friend_data_at(idx), &max_entry,
                                   &friend_status->num_entry, status_string);
    s_friend_statuses[idx].status = result;
    return friend_status;
}

/* Begin the session for a ranking put or get once the session is ready (WIFI_STATE_IDLE). */
bool wifi_rank_begin(void)
{
    if (s_state != WIFI_STATE_IDLE)
        return false;
    s_state = WIFI_STATE_RANK_INIT;
    s_request = WIFI_REQUEST_STARTED;
    return true;
}

/* Begin the DWC login once the session is ready (WIFI_STATE_IDLE). */
bool wifi_login_begin(void)
{
    if (s_state != WIFI_STATE_IDLE)
        return false;
    s_state = WIFI_STATE_LOGIN;
    s_request = WIFI_REQUEST_STARTED;
    return true;
}

/* Logged in (WIFI_STATE_LOGGED_IN): clear the four names and open a room
 * (WIFI_STATE_GAME_SERVER). */
bool wifi_room_host_begin(void)
{
    int i;

    if (s_state == WIFI_STATE_LOGGED_IN) {
        for (i = 0; i < WIFI_PLAYERS; i++) {
            MI_CpuCopy8("            ", s_names[i], 12);
            s_name_changed[i] = 1;
        }
        s_state = WIFI_STATE_GAME_SERVER;
        return true;
    }
    return false;
}

/* The same, joining the room of friend `friend_index` (WIFI_STATE_GAME_SERVER_JOIN). */
bool wifi_room_join_begin(int friend_index)
{
    int i;

    if (s_state == WIFI_STATE_LOGGED_IN) {
        for (i = 0; i < WIFI_PLAYERS; i++) {
            MI_CpuCopy8("            ", s_names[i], 12);
            s_name_changed[i] = 1;
        }
        s_state = WIFI_STATE_GAME_SERVER_JOIN;
        s_friend_indices[0] = friend_index;
        return true;
    }
    return false;
}

/* Queue a score for the ranking server (WIFI_STATE_RANK_IDLE -> WIFI_STATE_RANK_PUT). `size` is
 * not used. */
bool wifi_rank_score_queue(unsigned int category, unsigned char title_prefix, unsigned int score,
                           unsigned char *user_data, unsigned int size)
{
    unsigned char *from;
    unsigned char *to;
    unsigned char lead_byte;
    unsigned char trail_byte;
    unsigned int i;

    if (s_state == WIFI_STATE_RANK_IDLE) {
        s_rank_put_category = category;
        s_rank_score = score;
        from = user_data;
        to = s_rank_record.name;
        for (i = (FRIEND_ROSTER_NAME_SIZE - 1) / SJIS_CHAR_BYTES; i != 0; i--) {
            lead_byte = *from;
            trail_byte = from[1];
            from += SJIS_CHAR_BYTES;
            *to = lead_byte;
            to[1] = trail_byte;
            to += SJIS_CHAR_BYTES;
        }
        s_rank_record.title_prefix = title_prefix;
        s_rank_record.size = sizeof(WifiRankRecord);
        s_rank_record.checksum = 0;
        s_rank_record.checksum = MATH_CalcChecksum8(&s_rank_record, s_rank_record.size);
        s_state = WIFI_STATE_RANK_PUT;
        return true;
    }
    return false;
}

/* Queue a ranking query (WIFI_STATE_RANK_IDLE -> WIFI_STATE_RANK_GET). */
bool wifi_rank_query(DWCRnkGetMode mode, u32 category, u32 since)
{
    if (s_state == WIFI_STATE_RANK_IDLE) {
        s_rank_mode = mode;
        if (mode == DWC_RNK_GET_MODE_TOPLIST) {
            s_rank_get_category = category;
            s_rank_get.size = sizeof(s_rank_get.toplist);
            s_rank_get.toplist.sort = DWC_RNK_ORDER_DES;
            s_rank_get.toplist.limit = RANK_GRID_PLACES;
            s_rank_get.toplist.since = since;
        } else {
            s_rank_get_category = category;
            s_rank_get.size = sizeof(s_rank_get.order);
            s_rank_get.order.sort = DWC_RNK_ORDER_DES;
            s_rank_get.order.since = since;
        }
        s_state = WIFI_STATE_RANK_GET;
        return true;
    }
    return false;
}

/* Copy the ranking rows whose user data checks out. */
bool wifi_rank_rows_copy(RankRecord *rows)
{
    DWCRnkData row;
    u32 count;
    int i;
    WifiRankRecord *sent;
    unsigned short saved;

    count = 0;
    s_state = WIFI_STATE_RANK_IDLE;
    if (s_rank_mode == DWC_RNK_GET_MODE_TOPLIST && DWC_RnkResGetRowCount(&count) == 0) {
        if (count == 0)
            return true;
        for (i = 0; i < (unsigned)count; i++) {
            if (DWC_RnkResGetRow(&row, i) == 0 && row.size == sizeof(WifiRankRecord)) {
                sent = (WifiRankRecord *)row.userdata;
                saved = sent->checksum;
                sent->checksum = 0;
                if (saved == MATH_CalcChecksum8(sent, sent->size)) {
                    rows->score = row.score;
                    MI_CpuCopy8(sent->name, rows->name, 12);
                    rows->title_prefix = sent->title_prefix;
                    rows++;
                }
            }
        }
        return true;
    }
    return false;
}

/* Store the player's own rank (at most STAT_PLACE_MAX) as `stat`'s place; the ranking goes back
 * to idle. False unless the last query asked for the order and its result reads. */
bool wifi_rank_place_store(StatEntry *stat)
{
    u32 order;
    unsigned int place;

    s_state = WIFI_STATE_RANK_IDLE;
    if (s_rank_mode == DWC_RNK_GET_MODE_ORDER) {
        order = 0;
        if (DWC_RnkResGetOrder(&order) == 0) {
            if (order != 0) {
                place = order;
                if (place > STAT_PLACE_MAX)
                    place = STAT_PLACE_MAX;
                stat->place = place;
            }
            return true;
        }
    }
    return false;
}

/* Stop waiting for the ranking server. */
bool wifi_rank_cancel(void)
{
    if (s_state == WIFI_STATE_RANK_PUT_WAIT || s_state == WIFI_STATE_RANK_GET_WAIT) {
        s_state = WIFI_STATE_RANK_CANCEL;
        return true;
    }
    return false;
}

bool wifi_logout_begin(void)
{
    if (s_state == WIFI_STATE_LOGGED_IN) {
        s_state = WIFI_STATE_LOGOUT;
        return true;
    }
    return false;
}

bool wifi_shutdown_begin(void)
{
    if (s_state < WIFI_STATE_SHUTDOWN) {
        s_state = WIFI_STATE_SHUTDOWN;
        return true;
    }
    if (s_state == WIFI_STATE_SHUTDOWN_DONE)
        return true;
    s_state = WIFI_STATE_SHUTDOWN;
    return true;
}

/* Open the voice chat, once. */
bool wifi_vchat_open(void)
{
    if (s_vchat_open)
        return false;
    wifi_vchat_session_start();
    s_vchat_open = 1;
    s_name_send_timer = 0;
    return true;
}

/* Close the voice chat. */
bool wifi_vchat_close(void)
{
    if (!s_vchat_open)
        return false;
    s_vchat_open = 0;
    wifi_vchat_session_stop();
    return true;
}

/* After an error (WIFI_STATE_ERROR): a disconnect gets the message text (WIFI_STATE_ERROR_MESSAGE),
 * anything else the error screen (WIFI_STATE_ERROR_ROUTE). */
WifiState wifi_error_show(void)
{
    if (s_state == WIFI_STATE_ERROR) {
        if (s_error.unk_09 != 0 || s_error.lost_host) {
            if (s_error.message != 0)
                delete[] s_error.message;
            s_error.message = new ("Wifisystem.cpp(798)") char[WIFI_ERROR_MESSAGE_SIZE];
            MessageManager::instance()->copy_text(MSG_BANK_WFC, MSG_WFC_COMMUNICATION_ERROR,
                                                  s_error.message, WIFI_ERROR_MESSAGE_SIZE);
            s_error.unk_09 = 0;
            s_error.lost_host = 0;
            s_connected = 0;
            s_matched = 0;
            s_state = WIFI_STATE_ERROR_MESSAGE;
        } else {
            wifi_error_message_build();
            s_error.shown = 1;
            s_state = WIFI_STATE_ERROR_ROUTE;
        }
    }
    return s_state;
}

void wifi_error_ack(void)
{
    s_error.shown = 0;
}

WifiState wifi_state_get(void)
{
    return s_state;
}

int wifi_link_level(void)
{
    return DWC_GetLinkLevel();
}

int wifi_my_aid(void)
{
    return DWC_GetMyAID();
}

/* The state machine (Wifisystem::update). */
bool wifi_state_update(void)
{
    if (s_state >= WIFI_STATE_UNK_22)
        return false;
    switch (s_state) {
    case WIFI_STATE_INET_START:
        s_state = wifi_state_inet_start();
        break;
    case WIFI_STATE_INET_WAIT:
        s_state = wifi_state_inet_wait();
        break;
    case WIFI_STATE_IDLE:
        s_state = wifi_state_idle();
        break;
    case WIFI_STATE_RANK_INIT:
        s_state = wifi_state_rank_init();
        break;
    case WIFI_STATE_RANK_IDLE:
        s_state = wifi_state_rank_idle();
        break;
    case WIFI_STATE_RANK_PUT:
        s_state = wifi_state_rank_put();
        break;
    case WIFI_STATE_RANK_GET:
        s_state = wifi_state_rank_get_start();
        break;
    case WIFI_STATE_RANK_PUT_WAIT:
        s_state = wifi_state_rank_put_wait();
        break;
    case WIFI_STATE_RANK_GET_WAIT:
        s_state = wifi_state_rank_get_wait();
        break;
    case WIFI_STATE_RANK_GET_DONE:
        s_state = wifi_state_rank_get_done();
        break;
    case WIFI_STATE_RANK_CANCEL:
        s_state = wifi_state_rank_cancel();
        break;
    case WIFI_STATE_RANK_STOP:
        s_state = wifi_state_rank_stop();
        break;
    case WIFI_STATE_LOGIN:
        s_state = wifi_state_login();
        break;
    case WIFI_STATE_LOGIN_WAIT:
        s_state = wifi_state_login_wait();
        break;
    case WIFI_STATE_INGAMESN_INVALID:
        s_state = wifi_state_ingamesn_invalid();
        break;
    case WIFI_STATE_LOGGED_IN:
        s_state = wifi_state_logged_in();
        break;
    case WIFI_STATE_MATCH_ANYBODY:
        s_state = wifi_state_match_anybody();
        break;
    case WIFI_STATE_MATCH_FRIENDS:
        s_state = wifi_state_match_friends();
        break;
    case WIFI_STATE_GAME_SERVER:
        s_state = wifi_state_game_server();
        break;
    case WIFI_STATE_GAME_SERVER_JOIN:
        s_state = wifi_state_game_server_join();
        break;
    case WIFI_STATE_MATCH_WAIT:
        s_state = wifi_state_match_wait();
        break;
    case WIFI_STATE_MATCHED:
        s_state = wifi_state_matched();
        break;
    case WIFI_STATE_CLOSE_CONNECTIONS:
        s_state = wifi_state_close_connections();
        break;
    case WIFI_STATE_LOGOUT:
        s_state = wifi_state_logout();
        break;
    case WIFI_STATE_SHUTDOWN:
        s_state = wifi_state_shutdown();
        break;
    case WIFI_STATE_ERROR_ROUTE:
        s_state = wifi_state_error_route();
        break;
    case WIFI_STATE_ERROR_MESSAGE:
        s_state = wifi_state_error_message();
        break;
    case WIFI_STATE_FATAL:
        break;
    }
    if (s_rank_ready)
        wifi_rank_result_get();
    wifi_error_check();
    wifi_link_level();
    return true;
}

/* WIFI_STATE_INET_START: connect to the access point. */
WifiState wifi_state_inet_start(void)
{
    if (!wifi_account_is_valid())
        return WIFI_STATE_GONE;
    DWC_InitInet((DWCInetControl *)&s_inet);
    DWC_SetAuthServer(DWC_CONNECTINET_AUTH_RELEASE);
    DWC_ConnectInetAsync();
    return WIFI_STATE_INET_WAIT;
}

/* WIFI_STATE_INET_WAIT: wait for the connection. */
WifiState wifi_state_inet_wait(void)
{
    DWC_ProcessInet();
    if (DWC_CheckInet() && DWC_GetInetStatus() == DWC_CONNECTINET_STATE_CONNECTED)
        return WIFI_STATE_IDLE;
    return WIFI_STATE_INET_WAIT;
}

/* WIFI_STATE_IDLE: idle. */
WifiState wifi_state_idle(void)
{
    return WIFI_STATE_IDLE;
}

/* WIFI_STATE_LOGIN: log in. */
WifiState wifi_state_login(void)
{
    FriendRoster *roster = FriendRoster::instance();

    DWC_InitFriendsMatch(&s_friends_match, roster->user_data_get(), WIFI_PRODUCT_ID, WIFI_GAME_NAME,
                         WIFI_GAME_SECRET, 0, 0, roster->friend_data_at(0), FRIEND_ROSTER_FRIENDS);
    s_logged_in = 0;
    MI_CpuFill8(s_login_name, 0, 0x10);
    wifi_login_name_build((unsigned char *)FriendRoster::instance()->own_name_get(), s_login_name);
    if (DWC_LoginAsync(s_login_name, 0, wifi_login_callback, 0) != 0)
        return WIFI_STATE_LOGIN_WAIT;
    return WIFI_STATE_SHUTDOWN;
}

/* WIFI_STATE_LOGIN_WAIT: wait for the login, then set the receive buffers. */
WifiState wifi_state_login_wait(void)
{
    int i;

    DWC_ProcessFriendsMatch();
    if (s_logged_in) {
        if (DWC_GetIngamesnCheckResult() == DWC_INGAMESN_INVALID)
            return WIFI_STATE_INGAMESN_INVALID;
        for (i = 0; i < WIFI_PLAYERS; i++) {
            DWC_SetRecvBuffer(i, s_recv_buffers[i], WIFI_RECV_BUFFER_SIZE);
        }
        return WIFI_STATE_LOGGED_IN;
    }
    return WIFI_STATE_LOGIN_WAIT;
}

/* WIFI_STATE_LOGGED_IN: logged in. */
WifiState wifi_state_logged_in(void)
{
    DWC_ProcessFriendsMatch();
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_MATCH_ANYBODY: match anybody. */
WifiState wifi_state_match_anybody(void)
{
    DWC_ProcessFriendsMatch();
    if (DWC_ConnectToAnybodyAsync(WIFI_PLAYERS, 0, wifi_matched_callback, 0, 0, 0) != 0) {
        s_connected = 0;
        s_match_failed = 0;
        return WIFI_STATE_MATCH_WAIT;
    }
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_MATCH_FRIENDS: match friends. */
WifiState wifi_state_match_friends(void)
{
    DWC_ProcessFriendsMatch();
    if (DWC_ConnectToFriendsAsync(s_friend_indices, FRIEND_ROSTER_FRIENDS, WIFI_PLAYERS, TRUE,
                                  wifi_matched_callback, 0, wifi_eval_player_callback, 0) != 0) {
        s_connected = 0;
        s_match_failed = 0;
        return WIFI_STATE_MATCH_WAIT;
    }
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_GAME_SERVER: be the game server. */
WifiState wifi_state_game_server(void)
{
    DWC_ProcessFriendsMatch();
    if (DWC_SetupGameServer(WIFI_PLAYERS, wifi_game_server_matched_callback, 0,
                            wifi_new_client_callback, 0) != 0) {
        s_connected = 0;
        s_match_failed = 0;
        s_match_timeout = WIFI_MATCH_TIMEOUT_FRAMES;
        s_is_game_client = 0;
        return WIFI_STATE_MATCH_WAIT;
    }
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_GAME_SERVER_JOIN: join a friend's server. */
WifiState wifi_state_game_server_join(void)
{
    DWC_ProcessFriendsMatch();
    if (DWC_ConnectToGameServerAsync(s_friend_indices[0], wifi_game_server_matched_callback, 0,
                                     wifi_new_client_callback, 0) != 0) {
        s_connected = 0;
        s_match_failed = 0;
        s_match_timeout = WIFI_MATCH_TIMEOUT_FRAMES;
        s_is_game_client = 1;
        return WIFI_STATE_MATCH_WAIT;
    }
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_MATCH_WAIT: wait for the match (or time out as the server's client). */
WifiState wifi_state_match_wait(void)
{
    DWC_ProcessFriendsMatch();
    if (s_connected) {
        s_matched = 1;
        return WIFI_STATE_MATCHED;
    }
    if (s_match_failed)
        return WIFI_STATE_LOGGED_IN;
    if (s_is_game_client == 1) {
        if (--s_match_timeout < 0) {
            DWC_CancelMatching();
            return WIFI_STATE_LOGGED_IN;
        }
    }
    return WIFI_STATE_MATCH_WAIT;
}

/* WIFI_STATE_MATCHED: matched; with the voice chat open, follow its members and send the name
 * now and then. */
WifiState wifi_state_matched(void)
{
    DWC_ProcessFriendsMatch();
    if (s_vchat_open) {
        wifi_vchat_peer_sync();
        s_name_send_timer++;
        if (s_name_send_timer > WIFI_NAME_SEND_FRAMES) {
            wifi_name_packet_send();
            s_name_send_timer = 0;
        }
    }
    if (!s_connected || s_match_failed)
        return WIFI_STATE_CLOSE_CONNECTIONS;
    return WIFI_STATE_MATCHED;
}

/* WIFI_STATE_CLOSE_CONNECTIONS: close the connections. */
WifiState wifi_state_close_connections(void)
{
    wifi_vchat_close();
    DWC_CloseConnectionsAsync();
    return WIFI_STATE_LOGGED_IN;
}

/* WIFI_STATE_LOGOUT: log out. */
WifiState wifi_state_logout(void)
{
    wifi_vchat_close();
    if (s_logged_in) {
        DWC_ShutdownFriendsMatch();
        s_logged_in = 0;
    }
    return WIFI_STATE_INET_WAIT;
}

/* WIFI_STATE_RANK_INIT: start the ranking library. */
WifiState wifi_state_rank_init(void)
{
    int error = DWC_RnkInitialize(WIFI_RANKING_KEY, FriendRoster::instance()->user_data_get());

    s_rank_result = error;
    if (error != 0)
        return WIFI_STATE_RANK_STOP;
    s_rank_ready = 1;
    return WIFI_STATE_RANK_IDLE;
}

/* WIFI_STATE_RANK_IDLE: ranking idle. */
WifiState wifi_state_rank_idle(void)
{
    return WIFI_STATE_RANK_IDLE;
}

/* WIFI_STATE_RANK_PUT: put the score. */
WifiState wifi_state_rank_put(void)
{
    int error = DWC_RnkPutScoreAsync(s_rank_put_category, DWC_RNK_REGION_JP, s_rank_score,
                                     &s_rank_record, s_rank_record.size);

    s_rank_result = error;
    if (error != 0)
        return WIFI_STATE_RANK_STOP;
    s_rank_timeout = WIFI_RANK_TIMEOUT_FRAMES;
    return WIFI_STATE_RANK_PUT_WAIT;
}

/* WIFI_STATE_RANK_PUT_WAIT: wait for the put. */
WifiState wifi_state_rank_put_wait(void)
{
    int result = DWC_RnkProcess();

    s_rank_result = result;
    if (result != 0) {
        if (result == DWC_RNK_PROCESS_NOTASK) {
            result = DWC_RnkGetState();
            switch (result) {
            case DWC_RNK_STATE_COMPLETED:
                return WIFI_STATE_RANK_IDLE;
            case DWC_RNK_STATE_ERROR:
                return WIFI_STATE_RANK_STOP;
            }
        } else {
            return WIFI_STATE_RANK_STOP;
        }
    } else {
        if (--s_rank_timeout < 0) {
            result = DWC_RnkCancelProcess();
            switch (result) {
            case DWC_RNK_SUCCESS:
                return WIFI_STATE_RANK_STOP;
            case DWC_RNK_IN_ERROR:
            case DWC_RNK_ERROR_CANCEL_NOTASK:
                result = DWC_RnkGetState();
                switch (result) {
                case DWC_RNK_STATE_COMPLETED:
                    return WIFI_STATE_RANK_IDLE;
                case DWC_RNK_STATE_ERROR:
                    return WIFI_STATE_RANK_STOP;
                }
                break;
            }
        }
    }
    return WIFI_STATE_RANK_PUT_WAIT;
}

/* WIFI_STATE_RANK_GET: start the score download and its timeout. */
WifiState wifi_state_rank_get_start(void)
{
    int error = DWC_RnkGetScoreAsync(s_rank_mode, s_rank_get_category, DWC_RNK_REGION_JP,
                                     (DWCRnkGetParam *)&s_rank_get);

    s_rank_result = error;
    if (error != 0)
        return WIFI_STATE_RANK_STOP;
    s_rank_timeout = WIFI_RANK_TIMEOUT_FRAMES;
    return WIFI_STATE_RANK_GET_WAIT;
}

/* WIFI_STATE_RANK_GET_WAIT: wait for the scores. */
WifiState wifi_state_rank_get_wait(void)
{
    int result = DWC_RnkProcess();

    s_rank_result = result;
    if (result != 0) {
        if (result == DWC_RNK_PROCESS_NOTASK) {
            result = DWC_RnkGetState();
            switch (result) {
            case DWC_RNK_STATE_COMPLETED:
                return WIFI_STATE_RANK_GET_DONE;
            case DWC_RNK_STATE_ERROR:
                return WIFI_STATE_RANK_STOP;
            }
        } else {
            return WIFI_STATE_RANK_STOP;
        }
    } else {
        if (--s_rank_timeout < 0) {
            result = DWC_RnkCancelProcess();
            switch (result) {
            case DWC_RNK_SUCCESS:
                return WIFI_STATE_RANK_STOP;
            case DWC_RNK_IN_ERROR:
            case DWC_RNK_ERROR_CANCEL_NOTASK:
                result = DWC_RnkGetState();
                switch (result) {
                case DWC_RNK_STATE_COMPLETED:
                    return WIFI_STATE_RANK_GET_DONE;
                case DWC_RNK_STATE_ERROR:
                    return WIFI_STATE_RANK_STOP;
                }
                break;
            }
        }
    }
    return WIFI_STATE_RANK_GET_WAIT;
}

/* WIFI_STATE_RANK_GET_DONE: scores in. */
WifiState wifi_state_rank_get_done(void)
{
    return WIFI_STATE_RANK_GET_DONE;
}

/* WIFI_STATE_RANK_CANCEL: cancel. */
WifiState wifi_state_rank_cancel(void)
{
    DWC_RnkCancelProcess();
    return WIFI_STATE_RANK_STOP;
}

/* WIFI_STATE_RANK_STOP: stop the ranking library. The state becomes WIFI_STATE_LOGGED_IN
 * although the ranking began logged out; the pages only disconnect from here. */
WifiState wifi_state_rank_stop(void)
{
    if (s_rank_ready) {
        DWC_RnkShutdown();
        s_rank_ready = 0;
    }
    return WIFI_STATE_LOGGED_IN;
}

int wifi_rank_result_get(void)
{
    return s_rank_result;
}

/* WIFI_STATE_SHUTDOWN: shut everything down. */
WifiState wifi_state_shutdown(void)
{
    int cleanup_running;

    wifi_vchat_close();
    if (s_error.shown != 0) {
        s_error.shown = 0;
        DWC_ClearError();
    }
    if (s_logged_in) {
        DWC_ShutdownFriendsMatch();
        s_logged_in = 0;
    }
    if (s_rank_ready) {
        DWC_RnkShutdown();
        s_rank_ready = 0;
    }
    cleanup_running = DWC_CleanupInetAsync();
    if (cleanup_running != 0) {
        DWC_ClearError();
        return WIFI_STATE_SHUTDOWN_DONE;
    }
    return WIFI_STATE_SHUTDOWN;
}

/* WIFI_STATE_INGAMESN_INVALID. */
WifiState wifi_state_ingamesn_invalid(void)
{
    return WIFI_STATE_INGAMESN_INVALID;
}

/* WIFI_STATE_ERROR_MESSAGE. */
WifiState wifi_state_error_message(void)
{
    return s_error.shown ? WIFI_STATE_ERROR_MESSAGE : WIFI_STATE_CLOSE_CONNECTIONS;
}

/* WIFI_STATE_ERROR_ROUTE: the error is shown; once it is acknowledged, pick where to go back to. */
WifiState wifi_state_error_route(void)
{
    int code;
    DWCErrorType type;
    WifiState next_state;

    DWC_ProcessFriendsMatch();
    next_state = WIFI_STATE_ERROR_ROUTE;
    if (s_error.shown == 0) {
        DWC_GetLastErrorEx(&code, &type);
        DWC_ClearError();
        if (type == DWC_ETYPE_DISCONNECT) {
            next_state = WIFI_STATE_SHUTDOWN;
        } else if (type == DWC_ETYPE_FATAL) {
            next_state = WIFI_STATE_FATAL;
        } else if (type == DWC_ETYPE_SHUTDOWN_FM) {
            if (DWC_GetLinkLevel() > WM_LINK_LEVEL_1)
                next_state = WIFI_STATE_LOGOUT;
            else
                next_state = WIFI_STATE_SHUTDOWN;
        } else if (type == DWC_ETYPE_SHUTDOWN_GHTTP) {
            next_state = WIFI_STATE_RANK_STOP;
        } else {
            switch (s_request) {
            case WIFI_REQUEST_NONE:
                next_state = WIFI_STATE_IDLE;
                break;
            case WIFI_REQUEST_STARTED:
                next_state = WIFI_STATE_LOGGED_IN;
                break;
            case WIFI_REQUEST_UNK_2:
                next_state = WIFI_STATE_RANK_STOP;
                break;
            }
        }
        wifi_error_message_clear();
    }
    return next_state;
}

/* Any DWC error (or a disconnect) before WIFI_STATE_SHUTDOWN moves to WIFI_STATE_ERROR. */
void wifi_error_check(void)
{
    int code;
    DWCErrorType type;

    if (s_state >= WIFI_STATE_SHUTDOWN)
        return;
    if (DWC_GetLastErrorEx(&code, &type) != 0) {
        s_state = WIFI_STATE_ERROR;
        return;
    }
    if (s_error.unk_09 == 0 && !s_error.lost_host)
        return;
    s_state = WIFI_STATE_ERROR;
}

/* The message for DWC's last error, with the error code's five digits after it
 * for codes from 10000. */
void wifi_error_message_build(void)
{
    int code;
    DWCErrorType type;
    int value;
    WfcMessageId id;

    s_error.error = DWC_GetLastErrorEx(&code, &type);
    s_error.code = code;
    s_error.shown = 1;
    value = -code;
    if ((value >= WIFI_ECODE_NAS_STOP_SERVICE + 1 && value <= WIFI_ECODE_NAS_LAST) ||
        value == WIFI_ECODE_NAS_ERROR) {
        if (value == WIFI_ECODE_NAS_ACCOUNT_EXPIRED)
            id = MSG_WFC_ID_REMOVED;
        else if (value == WIFI_ECODE_NAS_OUT_OF_SERVICE)
            id = MSG_WFC_SERVICE_DISCONTINUED;
        else
            id = MSG_WFC_UNABLE_TO_CONNECT;
    } else if ((value >= WIFI_ECODE_AC_DHCP_SETTINGS_LAST + 1 &&
                value <= WIFI_ECODE_AC_DHCP_LAST) ||
               (value >= WIFI_ECODE_AC_NETCHECK_DNS_SETTINGS_LAST + 1 &&
                value <= WIFI_ECODE_AC_NETCHECK_DNS_LAST) ||
               (value >= WIFI_ECODE_AC_NETCHECK_1_SETTINGS_LAST + 1 &&
                value <= WIFI_ECODE_AC_NETCHECK_1_LAST)) {
        id = MSG_WFC_UNABLE_TO_CONNECT;
    } else if ((value >= WIFI_ECODE_AC_NETCHECK_2 && value <= WIFI_ECODE_AC_NETCHECK_2_LAST) ||
               (value >= WIFI_ECODE_AC_AUTH_1 && value <= WIFI_ECODE_AC_AUTH_3_LAST)) {
        id = MSG_WFC_UNABLE_TO_CONNECT;
    } else if (value == WIFI_ECODE_NAS_STOP_SERVICE ||
               (value >= WIFI_ECODE_NAS_HTTP && value <= WIFI_ECODE_NAS_HTTP_LAST)) {
        id = MSG_WFC_HIGH_TRAFFIC;
    } else if (value >= WIFI_ECODE_AC_OVER_CAPACITY && value <= WIFI_ECODE_AC_OVER_CAPACITY_LAST) {
        id = MSG_WFC_ACCESS_POINT_BUSY;
    } else if (value >= WIFI_ECODE_AC_DISCONNECTED && value <= WIFI_ECODE_AC_AP_NOT_FOUND) {
        id = MSG_WFC_NO_ACCESS_POINT;
    } else if ((value >= WIFI_ECODE_AC_SSID_MISMATCH && value <= WIFI_ECODE_AC_WEP_FAILURE_LAST) ||
               (value >= WIFI_ECODE_AC_NOT_CONNECTED &&
                value <= WIFI_ECODE_AC_NOT_CONNECTED_LAST)) {
        if (value == WIFI_ECODE_AC_USB_UNREACHABLE)
            id = MSG_WFC_USB_CONNECTOR_UNREACHABLE;
        else
            id = MSG_WFC_NO_COMPATIBLE_ACCESS_POINT;
    } else if ((value >= WIFI_ECODE_AC_DHCP && value <= WIFI_ECODE_AC_DHCP_SETTINGS_LAST) ||
               (value >= WIFI_ECODE_AC_NETCHECK_DNS &&
                value <= WIFI_ECODE_AC_NETCHECK_DNS_SETTINGS_LAST) ||
               (value >= WIFI_ECODE_AC_NETCHECK_1 &&
                value <= WIFI_ECODE_AC_NETCHECK_1_SETTINGS_LAST)) {
        id = MSG_WFC_CHECK_SETTINGS;
    } else if (value == WIFI_ECODE_MATCH_SC_CL_FAIL) {
        id = MSG_WFC_NO_RESPONSE;
    } else if (value >= WIFI_ECODE_SEQ_LOGIN ||
               (value >= WIFI_ECODE_SVL && value <= WIFI_ECODE_SVL_HTTP_LAST) ||
               (value >= WIFI_ECODE_ADDINS_ND && value <= WIFI_ECODE_ADDINS_ND_LAST) ||
               (value >= WIFI_ECODE_DISCONNECTED_AP && value <= WIFI_ECODE_DISCONNECTED_AP_LAST)) {
        id = MSG_WFC_COMMUNICATION_DISCONNECTED;
    } else if (type == DWC_ETYPE_LIGHT) {
        id = MSG_WFC_COMMUNICATION_ERROR;
    } else {
        id = MSG_WFC_COMMUNICATION_DISCONNECTED;
    }
    if (id >= MSG_WFC_ACCESS_POINT_BUSY && id <= MSG_WFC_CHECK_SETTINGS)
        wifi_silent_shutdown = 1;
    if (s_error.message != 0)
        delete[] s_error.message;
    s_error.message = new ("Wifisystem.cpp(2261)") char[WIFI_ERROR_MESSAGE_SIZE];
    MessageManager::instance()->copy_text(MSG_BANK_WFC, id, s_error.message,
                                          WIFI_ERROR_MESSAGE_SIZE);
    if (code > -WIFI_ERROR_CODE_TOP_PLACE)
        return;
    const char *texts[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "@nError Code ",
        /* LANGUAGE_FRENCH */ "@nCode d'erreur ",
        /* LANGUAGE_GERMAN */ "@nFehlercode ",
        /* LANGUAGE_ITALIAN */ "@nCodice errore ",
        /* LANGUAGE_SPANISH */ "@nCodigo de error ",
    };
    strcat(s_error.message, texts[LANGUAGE_ENGLISH]);
    int place;
    size_t len;
    int i;
    int digit;
    len = strlen(s_error.message);
    place = WIFI_ERROR_CODE_TOP_PLACE;
    for (i = 0; i < WIFI_ERROR_CODE_DIGITS; i++) {
        digit = value / place;
        s_error.message[len + i] = '0' + digit;
        value -= digit * place;
        place /= 10;
    }
    s_error.message[len + WIFI_ERROR_CODE_DIGITS] = 0;
}

char *wifi_error_message_get(void)
{
    return s_error.message;
}

void wifi_error_message_clear(void)
{
    if (s_error.message != 0)
        delete[] s_error.message;
    s_error.message = 0;
}

/* Whether the friend list changed since the login. Clears DWC's dirty flag; the callbacks' own flag
 * (s_friends_changed) stays set until the next login. */
bool wifi_friends_changed_take(void)
{
    bool changed = false;

    if (DWC_CheckDirtyFlag(FriendRoster::instance()->user_data_get()) != 0) {
        DWC_ClearDirtyFlag(FriendRoster::instance()->user_data_get());
        changed = true;
    }
    if (s_friends_changed)
        changed = true;
    return changed;
}

/* The login callback: install the friend, server and transport callbacks. */
void wifi_login_callback(DWCError error, int profile_id, void *param)
{
    if (error != 0)
        return;
    s_profile_id = profile_id;
    s_friends_changed = 0;
    DWC_SetBuddyFriendCallback(wifi_buddy_friend_callback, 0);
    DWC_UpdateServersAsync(0, wifi_servers_updated_callback, 0, wifi_friend_status_callback, 0,
                           wifi_friend_deleted_callback, 0);
    DWC_SetOwnStatusString(
        s_status_texts[GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) & 0xff]);
    DWC_SetConnectionClosedCallback(wifi_connection_closed_callback, 0);
    DWC_SetUserSendCallback(wifi_user_send_callback);
    DWC_SetUserRecvCallback(wifi_user_recv_callback);
}

/* The send callback. */
void wifi_user_send_callback(int size, u8 aid)
{
}

/* The receive callback: a "_NAM" packet carries the sender's name. */
void wifi_user_recv_callback(u8 aid, u8 *data, int size)
{
    int i;
    int same;
    unsigned char (*names)[FRIEND_ROSTER_NAME_SIZE];

    if (VCT_HandleData(aid, data, size) != 0)
        return;
    if (size <= 0)
        return;
    same = 0;
    for (i = 0; i < (int)sizeof(s_name_magic); i++) {
        if (s_name_magic[i] == data[i])
            same++;
    }
    if (same != sizeof(s_name_magic))
        return;
    same = 0;
    names = s_names;
    for (i = 0; i < FRIEND_ROSTER_NAME_SIZE - 1; i++) {
        if (data[i + sizeof(s_name_magic)] == names[aid][i])
            same++;
    }
    if (same == FRIEND_ROSTER_NAME_SIZE - 1)
        return;
    MI_CpuCopy8(data + sizeof(s_name_magic), names[aid], 12);
    s_name_changed[aid] = 1;
}

/* The connection-closed callback. */
void wifi_connection_closed_callback(DWCError error, BOOL is_local, BOOL is_server, u8 aid,
                                     int index, void *param)
{
    MI_CpuCopy8("            ", s_names[aid], 0xc);
    s_name_changed[aid] = 1;
    if (is_server != 0) {
        if (aid == 0)
            s_error.lost_host = 1;
    }
}

/* The servers-updated callback: the login is complete (s_logged_in). */
void wifi_servers_updated_callback(DWCError error, BOOL changed, void *param)
{
    if (error != 0)
        return;
    s_logged_in = 1;
    if (changed != 0)
        s_friends_changed = 1;
}

/* The buddy-friend callback. */
void wifi_buddy_friend_callback(int index, void *param)
{
    s_friends_changed = 1;
}

/* The friend-list-deleted callback. */
void wifi_friend_deleted_callback(int deleted_index, int src_index, void *param)
{
    s_friends_changed = 1;
}

/* The friend-status callback. */
void wifi_friend_status_callback(int index, u8 status, const char *status_string, void *param)
{
}

/* The match evaluation: every player is an equally good match. */
int wifi_eval_player_callback(int index, void *param)
{
    return WIFI_EVAL_EVERY_PLAYER;
}

/* The match callback. */
void wifi_matched_callback(DWCError error, BOOL cancel, void *param)
{
    if (error != 0)
        return;
    if (cancel == 0)
        s_connected = 1;
    else
        s_match_failed = 1;
}

/* The game server's callback. */
void wifi_game_server_matched_callback(DWCError error, BOOL cancel, BOOL is_self, BOOL is_server,
                                       int index, void *param)
{
    int i;

    if (error == 0) {
        if (cancel == 0) {
            s_connected = 1;
            for (i = 0; i < WIFI_PLAYERS; i++) {
                if (DWC_IsValidAID(i) != 0) {
                    DWC_SetUserRecvTimeoutCallback(wifi_recv_timeout_callback);
                    DWC_SetRecvTimeoutTime(i, WIFI_RECV_TIMEOUT_MS);
                }
            }
            wifi_name_packet_send();
        } else {
            if (is_self == 0 && is_server == 0)
                return;
            s_match_failed = 1;
        }
    } else {
        s_match_failed = 1;
    }
}

void wifi_new_client_callback(int index, void *param)
{
}

/* The receive-timeout callback. */
void wifi_recv_timeout_callback(u8 aid)
{
    unsigned int mask;

    if (s_state != WIFI_STATE_MATCH_WAIT && s_state != WIFI_STATE_MATCHED)
        return;
    mask = DWC_GetAIDBitmap();
    if ((mask & (1U << aid)) != 0) {
        if (aid != 0) {
            DWC_CloseConnectionHard(aid);
            return;
        }
        s_match_failed = 1;
    }
}

/* The half-width katakana codes and the Unicode characters they stand for (the European font's
 * accented letters). */
static const char *s_accent_codes =
    "\xA1\xA2\xA3\xA4\xA6\xA7\xA8\xA9\xAA\xAB\xAC\xAD\xAE\xAF\xB0\xB1\xB2\xB3\xB4\xB5\xB6\xB7\xB8"
    "\xB9\xBA\xBB\xBC\xBD\xBE\xBF\xC0\xC1\xC2\xC3\xC4\xC5\xC6\xC7\xC8\xC9\xCA\xCB\xCC\xCD\xCE\xCF"
    "\xD0\xD1\xD2\xD3\xD4\xD5\xD6\xD7\xD8\xD9\xDA\xDB\xDC\xDD\xDE\xDF";

static unsigned short s_accent_unicode[] = {
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8,
    0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5, 0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2,
    0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1,
    0x00BF, 0x00A1, 0x00C2, 0x00C0, 0x00CA, 0x00CB, 0x00C8, 0x00CE, 0x00CF, 0x00DF, 0x00D4,
    0x00DB, 0x00D9, 0x00CC, 0x00D2, 0x00E3, 0x00D3, 0x00D5, 0x00F0, 0x00F5, 0x00DA, 0x00CD,
    0x00C1, 0x0153, 0x0152, 0x00C3, 0x00AB, 0x00BB, 0x00BA,
};

/* The login name: six characters. A code from WIFI_LOGIN_NAME_MAPPED_FIRST on (an accented letter)
 * is looked up; those below, accented or not, go out as they are. */
void wifi_login_name_build(unsigned char *name, unsigned short *out)
{
    int i;
    int j;
    const char *kana;
    int count;
    unsigned char code;

    for (i = 0; i < FRIEND_ROSTER_NAME_SIZE; i++)
        out[i] = 0;
    static u8 kana_count = strlen(s_accent_codes);
    kana = s_accent_codes;
    count = kana_count;
    for (i = 0; i < WIFI_LOGIN_NAME_CHARS; i++) {
        code = name[i];
        if (code < WIFI_LOGIN_NAME_MAPPED_FIRST) {
            out[i] = code;
            continue;
        }
        /* BUG: the lookup never finds the letter, as `code` is unsigned and the table's letters are
         * signed. The letter stays 0 and ends the login name there. */
        for (j = 0; j < count; j++) {
            if (code == kana[j]) {
                out[i] = s_accent_unicode[j];
                break;
            }
        }
    }
}

/* Copy the first six bytes of a player's name and take its changed flag:
 * true when it changed since the last call. */
bool wifi_player_name_take_changed(int aid, char *dst)
{
    bool changed;

    MI_CpuCopy8(s_names[aid], dst, 6);
    if (s_name_changed[aid] != 0) {
        s_name_changed[aid] = 0;
        changed = true;
    } else {
        changed = false;
    }
    return changed;
}

/* The calendar of DWC's date (RTCDate: months 1..12). */
#define MONTHS_PER_YEAR 12
#define MONTH_FEBRUARY 2
#define LEAP_YEAR_INTERVAL 4

/* DWC's date and time moved to Japan's time (+9 hours). */
bool wifi_datetime_jst(RTCDate *date, RTCTime *time)
{
    unsigned char days[MONTHS_PER_YEAR] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    unsigned int hour;
    int leap;

    if (DWC_GetDateTime(date, time) != 0) {
        hour = time->hour + WIFI_JST_HOURS;
        time->hour = hour;
        if (hour > HOURS_PER_DAY - 1) {
            time->hour = hour - HOURS_PER_DAY;
            leap = 0;
            date->day = date->day + 1;
            if (date->month == MONTH_FEBRUARY && date->year % LEAP_YEAR_INTERVAL == 0)
                leap = 1;
            unsigned int last = days[date->month - 1];
            if (date->day > last + leap) {
                date->day = 1;
                date->month = date->month + 1;
                if (date->month > MONTHS_PER_YEAR) {
                    date->month = 1;
                    date->year = date->year + 1;
                }
            }
        }
        return true;
    }
    return false;
}

/* Send the player's name to every connected console. */
void wifi_name_packet_send(void)
{
    char *name;

    MI_CpuCopy8(s_name_magic, s_name_packet, sizeof(s_name_magic));
    MI_CpuCopy8("            ", s_name_packet + sizeof(s_name_magic), 12);
    name = FriendRoster::instance()->own_name_get();
    MI_CpuCopy8(name, s_name_packet + sizeof(s_name_magic), strlen(name));
    DWC_SendUnreliableBitmap(DWC_GetAIDBitmap(), s_name_packet, sizeof(s_name_packet));
}
