/* wm_exchange_node.hpp: the Wi-Fi menu's WM node (wm_exchange_node.cpp). */
#ifndef IOH_WM_MENU_NODE_HPP
#define IOH_WM_MENU_NODE_HPP

#include <nitro/wm.h>

#include "common/types.h"

#include "game/wifi/wm_scene.hpp"

#include "system/objects/object_node.hpp"

/* WH_GetBitmap's connected AIDs: the parent is AID 0, the children AIDs 1-15. */
#define WM_SCENE_AID_PARENT 0x0001
#define WM_SCENE_AID_CHILDREN 0xFFFE

struct WifiExchangePacket;

/* The Wi-Fi menu's wireless (WM) session node: WifiGame::exchange_page_update creates it in its
 * pool (POOL_WM_EXCHANGE_NODE) when the player says yes to the local wireless exchange
 * (WIFI_EXCHANGE_OPEN) and keeps it in WifiGame::exchange_node. While it lives the WM session
 * belongs to the menu; update steps the WM driver, vblank pumps the data sharing. */
struct WmExchangeNode : ObjectNode {
    WmExchangeNode();
    virtual ~WmExchangeNode();
    virtual bool update(); /* returns 1 */
    virtual void vblank();
};

IOH_CHECK_SIZE(WmExchangeNode, 0x14);

/* The scene-side WM functions WifiGame's menu sends and reads its exchange packets with, and the
 * scene's own WM state machine (no object: they read and write the file's statics). */
bool wm_parent_game_info_send(const WifiExchangePacket *packet, u16 size);
void wm_send_data_store(const WifiExchangePacket *packet, unsigned int size);
bool wm_scan_result_get(unsigned int idx, u8 *game_info);
int wm_measure_begin(void);
void wm_pump_enable_set(bool value);
bool wm_scan_peer_select(int idx);
void wm_scene_close(void);
int wm_scene_row_change_take(void);
void wm_scene_flags_clear(void);
void wm_scene_ind_callback(void *arg);
int wm_scene_link_level_get(void);
bool wm_child_begin(void);
unsigned char *wm_scene_row_get(int idx);
void wm_scene_scan_callback(WMBssDesc *desc);
void wm_scene_scan_start(void);
void wm_scene_session_stop(void);
WmFlowState wm_scene_state_get(void);
void wm_scene_state_set(WmFlowState state);
bool wm_scene_step(void);
void wm_session_start(void);
unsigned char *wm_shared_data_row_get(void);

#endif
