/* ChatLobby.hpp: the Wi-Fi mode's voice-chat lobby.
 *
 * The WifiGame scene creates it and polls result_get. Three rows of the friends hosting a chat
 * room, polled one roster index a frame (friend_poll), with each row's number, a face for each
 * member of the room and a red look while it is touched; scroll arrows and the Host Room button. */
#ifndef IOH_CHAT_LOBBY_H
#define IOH_CHAT_LOBBY_H

#include "common/types.h"

#include "game/wifi/friend_roster.hpp"
#include "game/wifi/Wifisystem.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

struct WifiGame;

struct Cell;

/* One friend hosting a room, in the lobby list. */
struct ChatLobbyFriend {
    s16 roster_index;   /* roster index, -1 none */
    s16 member_count;   /* the room's members, a face shown for each (WIFI_PLAYERS = full) */
    s16 pressed_frames; /* frames left of the row's red look */
};

#define CHAT_LOBBY_ROWS 3 /* the friend rows on screen */
#define CHAT_LOBBY_ROW_PRESSED                                                                     \
    CHAT_LOBBY_ROWS /* rows[]: the red look of a touched row, after the rows */
#define CHAT_LOBBY_ICON_HOST_ROOM                                                                  \
    CHAT_LOBBY_ROWS                 /* house_icons[]: the Host Room button's, after the rows' */
#define CHAT_LOBBY_NUMBER_DIGITS 2  /* a row's number */
#define CHAT_LOBBY_PRESSED_FRAMES 4 /* a touched row's or the Host Room button's pressed look */
#define CHAT_LOBBY_ARROW_PRESSED_FRAMES 9 /* an arrow's pressed look */
#define CHAT_LOBBY_SCROLL_REPEAT 8        /* frames between the scrolls of a held arrow */
#define CHAT_LOBBY_ARROW_LOOKS 2 /* an arrow's cell looks (plain, pressed) from arrow * 2 */

/* ChatLobby::list_flags' bits. */
enum ChatLobbyList {
    CHAT_LOBBY_LIST_SHOWN = 0x01, /* the friend rows are built and drawn */
    CHAT_LOBBY_UP_ARROW = 0x02,   /* rows above: the up arrow shows and scrolls */
    CHAT_LOBBY_DOWN_ARROW = 0x04, /* rows below: the down arrow shows and scrolls */
};

/* ChatLobby's touch keys (s_rects, WifiGame::touch_hit). */
enum ChatLobbyKey {
    CHAT_LOBBY_KEY_ROW_0, /* the three friend rows */
    CHAT_LOBBY_KEY_ROW_1,
    CHAT_LOBBY_KEY_ROW_2,
    CHAT_LOBBY_KEY_UP_ARROW,
    CHAT_LOBBY_KEY_DOWN_ARROW,
    CHAT_LOBBY_KEY_HOST_ROOM, /* the Host Room button */
    CHAT_LOBBY_KEY_RETURN,
    /* touch_hit: a touch on none (touch_hit also tests this key, past s_rects) */
    CHAT_LOBBY_KEY_MISS,
    CHAT_LOBBY_KEY_UNK_8, /* nothing uses it */
    CHAT_LOBBY_KEY_NONE,  /* scroll_update: no scroll */
};

/* ChatLobby::result (result_get): 0 while the lobby runs, then how it ended. */
enum ChatLobbyResult {
    CHAT_LOBBY_RUNNING,
    CHAT_LOBBY_QUIT,    /* the return button, and yes to MSG_WFC_DISCONNECT_PROMPT */
    CHAT_LOBBY_MATCHED, /* in the friend's room (WIFI_STATE_MATCHED) */
    CHAT_LOBBY_HOSTING, /* the Host Room button: wifi_room_host_begin */
    CHAT_LOBBY_ERROR,   /* WIFI_STATE_ERROR */
};

/* ChatLobby::state: update's state machine. */
enum ChatLobbyState {
    CHAT_LOBBY_STATE_OPEN,       /* empty list */
    CHAT_LOBBY_STATE_FIRST_POLL, /* poll the whole roster once, then show the list */
    CHAT_LOBBY_STATE_LIST, /* keep polling; a row, the Host Room button, the arrows or return */
    CHAT_LOBBY_STATE_ROWS_BUILD,  /* the three rows' text */
    CHAT_LOBBY_STATE_QUIT_PROMPT, /* MSG_WFC_DISCONNECT_PROMPT */
    CHAT_LOBBY_STATE_QUIT_PROMPT_WAIT,
    CHAT_LOBBY_STATE_JOIN,             /* "Connecting": call the touched friend */
    CHAT_LOBBY_STATE_JOIN_WAIT,        /* matched, or back to logged in: no response */
    CHAT_LOBBY_STATE_NO_RESPONSE,      /* MSG_LABEL_NO_RESPONSE */
    CHAT_LOBBY_STATE_NO_RESPONSE_WAIT, /* then the list again */
    CHAT_LOBBY_STATE_MATCHED,          /* end: CHAT_LOBBY_MATCHED */
    CHAT_LOBBY_STATE_HOST,             /* the Host Room button */
    CHAT_LOBBY_STATE_HOST_DONE,        /* end: CHAT_LOBBY_HOSTING */
    CHAT_LOBBY_STATE_QUIT,             /* end: CHAT_LOBBY_QUIT */
    CHAT_LOBBY_STATE_ERROR,            /* end: CHAT_LOBBY_ERROR */
};

struct ChatLobby : ObjectNode {
    ChatLobby(WifiGame *scene);
    virtual ~ChatLobby();
    virtual bool update();
    virtual void render();
    virtual void vblank(); /* none */

    int result_get(); /* WifiGame */
    int joined_friend_get();
    void rows_refresh();
    bool row_text_build();
    void scroll_update();
    int touch_hit();
    bool friend_poll(int index);

    WifiGame *scene;
    XbbTable *gfx_table; /* the pictures in gfx, by name */
    u8 *gfx;             /* rom/console/vchatlobby_Eng.bin */
    CellSprite *background;
    CellSprite *rows[CHAT_LOBBY_ROWS +
                     1]; /* three row frames, then the red one drawn while a row is touched */
    CellSprite *host_button[2]; /* the Host Room button, then its pressed look */
    struct Cell *arrows[2];     /* up, down */
    struct Cell
        *member_faces[CHAT_LOBBY_ROWS][WIFI_PLAYERS]; /* each row's players in the friend's room */
    struct Cell *digits[CHAT_LOBBY_ROWS][CHAT_LOBBY_NUMBER_DIGITS]; /* each row's number */
    struct Cell
        *house_icons[CHAT_LOBBY_ROWS + 1]; /* each row's house, then the Host Room button's */
    int result;                            /* ChatLobbyResult */
    int state;                             /* ChatLobbyState */
    int unk_A4;                            /* -1 */
    int arrow_pressed_frames[2];           /* frames left of an arrow's pressed look */
    int joined_friend; /* the roster index of the friend whose room is joined, -1 none */
    u32 list_flags;    /* ChatLobbyList bits */
    ChatLobbyFriend friends[FRIEND_ROSTER_FRIENDS];
    int first_row;                 /* the first row's position in the list */
    int count;                     /* friends in the list */
    int host_pressed_frames;       /* frames left of the Host Room button's pressed look */
    int poll_index;                /* the roster index friend_poll reads next */
    u8 changed;                    /* the list changed during this poll round */
    int row_text[CHAT_LOBBY_ROWS]; /* the scene's text slots of the row names */
    int scroll;                    /* CHAT_LOBBY_KEY_UP_ARROW / _DOWN_ARROW, _NONE */
    int repeat_frames;             /* frames until a held arrow scrolls again */
    int rows_left;                 /* row names left to rebuild (one a frame) */
    u8 unk_198[0x3C];              /* no code touches these bytes */
};

IOH_CHECK_OFFSET(ChatLobby, scene, 0x14);
IOH_CHECK_OFFSET(ChatLobby, arrows, 0x3C);
IOH_CHECK_OFFSET(ChatLobby, house_icons, 0x8C);
IOH_CHECK_OFFSET(ChatLobby, friends, 0xB8);
IOH_CHECK_OFFSET(ChatLobby, first_row, 0x16C);
IOH_CHECK_OFFSET(ChatLobby, row_text, 0x180);
IOH_CHECK_OFFSET(ChatLobby, rows_left, 0x194);
IOH_CHECK_SIZE(ChatLobby, 0x1D4);

#endif /* IOH_CHAT_LOBBY_H */
