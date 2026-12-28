/* wm_scene.hpp: the Wi-Fi menu's WM scene records. The WM local-wireless session itself is
 * NitroSDK's wireless helper, src/lib/wifi/wh/wh.c (common/wh.h). */
#ifndef IOH_WM_SCENE_HPP
#define IOH_WM_SCENE_HPP

#include <nitro/wm.h>

#include "common/types.h"

#define WM_SCENE_GGID 0x00400427     /* the game's GGID, WH_SetGgid */
#define WM_SCENE_PEER_COUNT 3        /* scan slots: the parents a child lists */
#define WM_SCENE_MEMBER_COUNT 2      /* the session's members: the parent and one child */
#define WM_SCENE_PEER_TIMEOUT 180    /* frames a scanned parent's slot lives without a beacon */
#define WM_SCENE_SHARE_WAIT_LIMIT 60 /* frames the data sharing may stall before the flow fails */
#define WM_SCENE_EVENT_BEACON_RECV 2 /* s_wm_event: WM_STATECODE_BEACON_RECV was indicated */

/* The Wi-Fi scene's flow state (WmSceneState::flow_state; wm_scene_step runs it). The menu reads it
 * with wm_scene_state_get: IDLE to offer parent / child, SHARING once connected, ERROR, CLOSED. */
enum WmFlowState {
    WM_FLOW_START,    /* start the WM session */
    WM_FLOW_STARTING, /* wait for the WM to be idle */
    /* ready: the menu becomes the parent (PARENT_MEASURE) or a child (CHILD_SCAN_START) */
    WM_FLOW_IDLE,
    WM_FLOW_PARENT_MEASURE,   /* measure the channels; the parent starts on the quietest */
    WM_FLOW_PARENT_WAIT,      /* the parent waits for a child to connect */
    WM_FLOW_CHILD_SCAN_START, /* start scanning for parents */
    WM_FLOW_CHILD_SCAN,       /* list the parents found; the menu takes the first */
    WM_FLOW_CHILD_CONNECT,    /* connect to the parent picked */
    /* a child has joined, or the child has started to connect: go on to sharing */
    WM_FLOW_CONNECTED,
    WM_FLOW_SHARING, /* data sharing */
    WM_FLOW_RESTART, /* finalize and start again */
    WM_FLOW_ERROR,   /* an error, a lost link or a stalled share */
    WM_FLOW_CLOSE,   /* end the session */
    WM_FLOW_CLOSED   /* the session has ended */
};

/* WmSceneState::role: the scene's role, its AID (the parent is AID 0, the child AID 1). */
enum WmSceneRole { WM_ROLE_PARENT, WM_ROLE_CHILD };

/* A row of the Wi-Fi menu's parent list: whether scan slot i holds a parent, and that parent's
 * beacon game info (the menu's exchange packet, copied byte for byte; wm_scene_row_get hands it
 * out). */
struct WmSceneRow {
    s32 found;
    u8 unk_04; /* no code touches it: wm_scene_step fills found and game_info only */
    u8 game_info[WM_SIZE_USER_GAMEINFO];
};

IOH_CHECK_OFFSET(WmSceneRow, game_info, 0x05);
IOH_CHECK_SIZE(WmSceneRow, 0x78);

/* WmSceneState: the Wi-Fi scene's data sharing, flow state and scan results. The data-sharing pump
 * copies the peers' records into shared_data and sends sharing_send_data; regions no code touches
 * stay unk_. */
struct WmSceneState {
    u8 shared_data[WM_SCENE_MEMBER_COUNT][0x24]; /* the records the pump copies per member */
    WmFlowState flow_state;
    u8 role;         /* a WmSceneRole: also its own shared_data row */
    s32 row_changes; /* parent-list changes the menu has not read yet */
    /* the scanned parents' game info, as the menu lists them */
    WmSceneRow rows[WM_SCENE_PEER_COUNT];
    u8 unk_1BC[0x24]; /* no code touches these bytes */
    WMBssDesc peer_scan_records[WM_SCENE_PEER_COUNT] ATTRIBUTE_ALIGN(
        32);                                         /* handed to WM_StartConnectEx */
    u8 unk_420[4];                                   /* no code touches these bytes */
    u8 shared_valid[WM_SCENE_MEMBER_COUNT];          /* shared_data[i] is fresh */
    u16 sharing_send_data[0x20] ATTRIBUTE_ALIGN(32); /* WH_StepDS's sendData */
};

IOH_CHECK_OFFSET(WmSceneState, flow_state, 0x48);
IOH_CHECK_OFFSET(WmSceneState, rows, 0x54);
IOH_CHECK_OFFSET(WmSceneState, peer_scan_records, 0x1E0);
IOH_CHECK_OFFSET(WmSceneState, shared_valid, 0x424);
IOH_CHECK_OFFSET(WmSceneState, sharing_send_data, 0x440);
IOH_CHECK_SIZE(WmSceneState, 0x480);

IOH_CHECK_SIZE(WMScanParam, 0x20);
IOH_CHECK_SIZE(WMParentParam, 0x40);
IOH_CHECK_SIZE(WMBssDesc, 0xC0);
IOH_CHECK_SIZE(WMDataSet, 0x200);
IOH_CHECK_SIZE(WMDataSharingInfo, 0x820);

#endif /* IOH_WM_SCENE_HPP */
