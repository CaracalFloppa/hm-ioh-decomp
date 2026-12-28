/* wm_exchange_node.cpp: the wireless node of the Wi-Fi menu's friend exchange, and the wireless
 * functions WifiGame calls. The class is in game/wifi/wm_exchange_node.hpp. */
#include "game/wifi/wm_exchange_node.hpp"

#include <nitro/mi/memory.h>
#include <nitro/os/common/system.h>
#include <nitro/wm.h>

#include "common/wh.h"

#include "game/game_state/game_state.hpp"
#include "game/wifi/wm_scene.hpp"

// --------------------
// DATA
// --------------------

/* wm_scene_scan_start's BSSID: every parent (the broadcast address). */
static const u16 s_scan_bssid[] = {0xffff, 0xffff, 0xffff};

/* The scene's WM state, from here to s_game_info_packet. */
/* frames the data-sharing pump has waited; 0 again once a step went through or the pump is off */
static u16 s_wait;
static u16 s_tgid;        /* the parent's WMParentParam.tgid: the VBlank count / 4 when it starts */
static s32 s_wm_event;    /* the WM indication the callback latched; nothing reads it */
static s32 s_wm_in_use;   /* 1 while the WM menu owns the session; the link level reads 0xFF at 0 */
static s32 s_pump_enable; /* the data-sharing pump's gate; 0 = poll paused */
static s32 s_peer_index;  /* the scan slot the menu took */
static s32 s_child_connected[WM_SCENE_MEMBER_COUNT -
                             1]; /* the parent's child AID i + 1 is in the session */
static u16
    s_peer_timeouts[WM_SCENE_PEER_COUNT];      /* frames until a scanned parent's slot is dropped */
static s32 s_peer_in_use[WM_SCENE_PEER_COUNT]; /* the scan's slot i holds a parent */
static WmSceneState s_scene ATTRIBUTE_ALIGN(32);
static u8 s_game_info_packet[WM_SIZE_USER_GAMEINFO] ATTRIBUTE_ALIGN(
    32); /* the parent's beacon game info */

// --------------------
// FUNCTIONS
// --------------------

/* The menu owns the WM session; start the data-sharing pump and the flow. */
WmExchangeNode::WmExchangeNode()
{
    s_wm_in_use = 1;
    GameState::instance()->wireless_active = true;
    wm_pump_enable_set(1);
    wm_scene_state_set(WM_FLOW_START);
}

WmExchangeNode::~WmExchangeNode()
{
}

/* Step the WM driver; stop the pump once the flow has closed. */
bool WmExchangeNode::update()
{
    wm_scene_step();
    if (s_scene.flow_state == WM_FLOW_CLOSED)
        wm_pump_enable_set(0);
    return true;
}

/* While sharing (WM_FLOW_SHARING), step the data sharing; when it went through, copy each
 * member's shared record and mark it fresh, else count the frames waited. */
void WmExchangeNode::vblank()
{
    if (s_scene.flow_state != WM_FLOW_SHARING)
        return;
    if (WH_GetSystemState() != WH_SYSSTATE_DATASHARING)
        return;
    if (s_pump_enable == 0) {
        s_wait = 0;
        return;
    }
    if (WH_StepDS(s_scene.sharing_send_data) != 0) {
        for (int i = 0; i < WM_SCENE_MEMBER_COUNT; i++) {
            u16 *data = WH_GetSharedDataAdr(i);
            if (data != 0) {
                MI_CpuCopy8(data, s_scene.shared_data[i], sizeof(s_scene.shared_data[i]));
                s_scene.shared_valid[i] = 1;
            } else {
                s_scene.shared_valid[i] = 0;
            }
        }
        s_wait = 0;
        return;
    }
    s_wait++;
}

/* The menu lets go of the WM session. */
void wm_scene_flags_clear(void)
{
    s_wm_in_use = 0;
    GameState::instance()->wireless_active = false;
}

/* Gate the data-sharing pump (the node's constructor passes 1). */
void wm_pump_enable_set(bool value)
{
    s_pump_enable = value;
}

/* The WM link level, 0xFF while the menu does not own the session. */
int wm_scene_link_level_get(void)
{
    int result = 0xff;

    if (s_wm_in_use != 0)
        result = WH_ReadSignalLevel() & 0xff;
    return result;
}

WmFlowState wm_scene_state_get(void)
{
    return s_scene.flow_state;
}

/* While idle (WM_FLOW_IDLE), put `size` bytes of the exchange's packet in the parent's beacon
 * game info, then measure the channels to become the parent. */
bool wm_parent_game_info_send(const WifiExchangePacket *packet, u16 size)
{
    if (s_scene.flow_state != WM_FLOW_IDLE)
        return false;
    if (WH_GetSystemState() != WH_SYSSTATE_IDLE)
        return false;
    MI_CpuCopy8(packet, s_game_info_packet, size);
    WH_SetUserGameInfo((u16 *)s_game_info_packet, size);
    s_scene.role = WM_ROLE_PARENT;
    wm_scene_state_set(WM_FLOW_PARENT_MEASURE);
    return true;
}

/* While idle (WM_FLOW_IDLE), start scanning as a child. */
bool wm_child_begin(void)
{
    if (s_scene.flow_state != WM_FLOW_IDLE)
        return false;
    if (WH_GetSystemState() == WH_SYSSTATE_IDLE) {
        s_scene.role = WM_ROLE_CHILD;
        wm_scene_state_set(WM_FLOW_CHILD_SCAN_START);
        return true;
    }
    return false;
}

/* The parent-list changes not read yet, one less after it while there are any. */
int wm_scene_row_change_take(void)
{
    int value = s_scene.row_changes;

    if (value > 0)
        s_scene.row_changes = value - 1;
    return value;
}

unsigned char *wm_scene_row_get(int idx)
{
    return s_scene.rows[idx].game_info;
}

/* While scanning (WM_FLOW_CHILD_SCAN), connect to scanned parent `idx`. The test also accepts
 * WM_SCENE_PEER_COUNT, one past the last slot; the menu passes only 0 to 2. */
bool wm_scan_peer_select(int idx)
{
    if (idx < 0 || idx > WM_SCENE_PEER_COUNT)
        return false;
    if (s_scene.flow_state == WM_FLOW_CHILD_SCAN) {
        if (s_peer_in_use[idx] != 0) {
            s_peer_index = idx;
            wm_scene_state_set(WM_FLOW_CHILD_CONNECT);
        } else {
            return false;
        }
    }
    return true;
}

/* The menu's packet as the data-sharing send data. */
void wm_send_data_store(const WifiExchangePacket *packet, unsigned int size)
{
    MI_CpuCopy8(packet, s_scene.sharing_send_data, size);
}

/* The other console's shared record. */
unsigned char *wm_shared_data_row_get(void)
{
    return s_scene.shared_data[s_scene.role ^ 1];
}

void wm_scene_session_stop(void)
{
    wm_scene_state_set(WM_FLOW_RESTART);
}

void wm_scene_close(void)
{
    if (s_scene.flow_state < WM_FLOW_CLOSE)
        wm_scene_state_set(WM_FLOW_CLOSE);
}

/* The WM driver's per-frame step. The WM state first: an error or a lost link ends the flow, and
 * a finished channel measurement starts the parent. Then the flow state (WmFlowState): start the
 * session, run the parent until a child joins, or scan for parents and connect to the one the
 * menu takes, share data, start again or end the session. */
bool wm_scene_step(void)
{
    int i;

    if (s_wm_in_use == 0)
        return true;
    switch (WH_GetSystemState()) {
    case WH_SYSSTATE_CONNECT_FAIL:
    case WH_SYSSTATE_ERROR:
        if (s_scene.flow_state < WM_FLOW_ERROR)
            wm_scene_state_set(WM_FLOW_ERROR);
        break;
    case WH_SYSSTATE_MEASURECHANNEL: {
        u16 channel = WH_GetMeasureChannel();
        s_tgid = OS_GetVBlankCount() >> 2;
        WH_ParentConnect(WH_CONNECTMODE_DS_PARENT, s_tgid, channel);
        break;
    }
    }
    switch (s_scene.flow_state) {
    case WM_FLOW_START:
        wm_session_start();
        wm_scene_state_set(WM_FLOW_STARTING);
        break;
    case WM_FLOW_STARTING:
        if (WH_GetSystemState() == WH_SYSSTATE_IDLE)
            wm_scene_state_set(WM_FLOW_IDLE);
        break;
    case WM_FLOW_PARENT_MEASURE:
        if (wm_measure_begin() != 0) {
            MI_CpuFill8(s_scene.sharing_send_data, 0, sizeof(s_scene.shared_data[0]));
            MI_CpuFill8(s_scene.shared_data, 0, sizeof(s_scene.shared_data));
            wm_scene_state_set(WM_FLOW_PARENT_WAIT);
        } else {
            wm_scene_state_set(WM_FLOW_ERROR);
        }
        break;
    case WM_FLOW_PARENT_WAIT: {
        int aids = WH_GetBitmap();
        for (i = 0; i < WM_SCENE_MEMBER_COUNT - 1; i++) {
            if (aids & (1 << (i + 1)))
                s_child_connected[i] = 1;
            else
                s_child_connected[i] = 0;
        }
        for (i = 0; i < WM_SCENE_MEMBER_COUNT - 1; i++) {
            if (s_child_connected[i] != 0) {
                wm_entry_disable();
                wm_scene_state_set(WM_FLOW_CONNECTED);
                break;
            }
        }
        break;
    }
    case WM_FLOW_CHILD_SCAN_START:
        wm_scene_scan_start();
        MI_CpuFill8(s_scene.sharing_send_data, 0, sizeof(s_scene.shared_data[0]));
        MI_CpuFill8(s_scene.shared_data, 0, sizeof(s_scene.shared_data));
        s_scene.row_changes = 0;
        wm_scene_state_set(WM_FLOW_CHILD_SCAN);
        break;
    case WM_FLOW_CHILD_SCAN:
        for (i = 0; i < WM_SCENE_PEER_COUNT; i++) {
            if (s_peer_in_use[i] == 1) {
                s_peer_timeouts[i]--;
                if (s_peer_timeouts[i] == 0)
                    s_peer_in_use[i] = 0;
            }
        }
        for (i = 0; i < WM_SCENE_PEER_COUNT; i++) {
            bool found = wm_scan_result_get((u8)i, s_scene.rows[i].game_info);
            if (!found && s_scene.rows[i].found != 0)
                MI_CpuFill8(s_scene.rows[i].game_info, 0, sizeof(s_scene.rows[i].game_info));
            if (found != s_scene.rows[i].found) {
                s_scene.row_changes++;
                s_scene.rows[i].found = found;
            }
        }
        break;
    case WM_FLOW_CHILD_CONNECT:
        if (WH_GetSystemState() == WH_SYSSTATE_SCANNING) {
            WH_EndScan();
        } else if (WH_GetSystemState() == WH_SYSSTATE_IDLE) {
            WH_ChildConnect(WH_CONNECTMODE_DS_CHILD, &s_scene.peer_scan_records[s_peer_index]);
            wm_scene_state_set(WM_FLOW_CONNECTED);
        }
        break;
    case WM_FLOW_CONNECTED:
        /* parent and child alike */
        switch (s_scene.role) {
        case WM_ROLE_PARENT:
            wm_scene_state_set(WM_FLOW_SHARING);
            break;
        default:
            wm_scene_state_set(WM_FLOW_SHARING);
            break;
        }
        break;
    case WM_FLOW_SHARING:
        if (s_pump_enable != 0) {
            int aids = WH_GetBitmap();
            if (s_scene.role == WM_ROLE_PARENT) {
                if (!(aids & WM_SCENE_AID_CHILDREN))
                    wm_scene_state_set(WM_FLOW_ERROR);
            } else if (!(aids & WM_SCENE_AID_PARENT)) {
                wm_scene_state_set(WM_FLOW_ERROR);
            }
            if (s_wait > WM_SCENE_SHARE_WAIT_LIMIT)
                wm_scene_state_set(WM_FLOW_ERROR);
        }
        break;
    case WM_FLOW_RESTART:
        WH_Finalize();
        wm_scene_state_set(WM_FLOW_STARTING);
        break;
    case WM_FLOW_CLOSE:
        WH_Finalize();
        if (WH_GetSystemState() == WH_SYSSTATE_IDLE) {
            WH_End();
            s_wm_in_use = 0;
            GameState::instance()->wireless_active = false;
            wm_scene_state_set(WM_FLOW_CLOSED);
        }
        break;
    case WM_FLOW_CLOSED:
        break;
    }
    return false;
}

void wm_scene_state_set(WmFlowState state)
{
    if (s_scene.flow_state != state)
        s_scene.flow_state = state;
}

/* Start the WM session with every peer slot clear. */
void wm_session_start(void)
{
    int i;

    WH_Initialize();
    WM_SetIndCallback(wm_scene_ind_callback);
    WH_SetGgid(WM_SCENE_GGID);
    for (i = 0; i < WM_SCENE_PEER_COUNT; i++) {
        s_peer_in_use[i] = 0;
        s_peer_timeouts[i] = WM_SCENE_PEER_TIMEOUT;
    }
    s_child_connected[0] = 0;
    s_wait = 0;
}

int wm_measure_begin(void)
{
    return WH_StartMeasureChannel();
}

/* Clear the scanned peers and start a scan reporting to the scan callback. */
void wm_scene_scan_start(void)
{
    int i;

    MI_CpuFill8(s_scene.peer_scan_records, 0, sizeof(s_scene.peer_scan_records));
    for (i = 0; i < WM_SCENE_PEER_COUNT; i++) {
        s_peer_in_use[i] = 0;
        s_peer_timeouts[i] = WM_SCENE_PEER_TIMEOUT;
    }
    WH_StartScan(wm_scene_scan_callback, (const u8 *)s_scan_bssid, 0);
}

/* The beacon game info of scanned peer `idx` (0..2): the packet its parent sent with
 * wm_parent_game_info_send, into the menu's row. */
bool wm_scan_result_get(unsigned int idx, u8 *game_info)
{
    if (idx < WM_SCENE_PEER_COUNT && s_peer_in_use[idx] != 0) {
        WMBssDesc *desc = &s_scene.peer_scan_records[idx];

        MI_CpuCopy8(desc->gameInfo.userGameInfo, game_info, desc->gameInfo.userGameInfoLength);
        return true;
    }
    return false;
}

/* Latch a received beacon's indication. */
void wm_scene_ind_callback(void *arg)
{
    WMIndCallback *indication = (WMIndCallback *)arg;

    if (indication->state == WM_STATECODE_BEACON_RECV)
        s_wm_event = WM_SCENE_EVENT_BEACON_RECV;
}

/* The scan's result callback: a peer already in a slot has its timeout renewed; a new one takes
 * the lowest free slot (its record and a fresh timeout) and is logged (WH_LogParent, empty in this
 * build). */
void wm_scene_scan_callback(WMBssDesc *desc)
{
    WMBssDesc *records;
    s32 *in_use;
    int i;
    int free_slot;

    /* Starts one past the slots: that index left in free_slot means no slot is free. It is read
     * from the word after the table. */
    i = WM_SCENE_PEER_COUNT;
    records = s_scene.peer_scan_records;
    in_use = s_peer_in_use;
    while (i >= 0) {
        if (in_use[i] == 1) {
            if (WM_IsBssidEqual(records[i].bssid, desc->bssid) == TRUE) {
                s_peer_timeouts[i] = WM_SCENE_PEER_TIMEOUT;
                return;
            }
        } else {
            free_slot = i;
        }
        i--;
    }
    if (free_slot == WM_SCENE_PEER_COUNT)
        return;
    s_peer_in_use[free_slot] = 1;
    s_peer_timeouts[free_slot] = WM_SCENE_PEER_TIMEOUT;
    MI_CpuCopy8(desc, &s_scene.peer_scan_records[free_slot], sizeof(WMBssDesc));
    WH_LogParent(desc);
}
