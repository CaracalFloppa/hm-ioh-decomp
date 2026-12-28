/* aterm_wireless.h: NEC's access point client for the DS (aterm_wireless.c, included by atermset.c): its states and
 * calls. Internal to atermset.c only (distinct from the non-static APC_* declarations in apc.h). */
#ifndef ATERMSET_ATERM_WIRELESS_H_
#define ATERMSET_ATERM_WIRELESS_H_

#include <nitroWiFi.h>

typedef enum
{
    APC_OFF = 0,
    APC_READY,
    APC_SHUTTING_DOWN,
    APC_STANDBY,
    APC_ENTERING_STANDBY,
    APC_SCANNING,
    APC_STARTING_SCAN,
    APC_JOINED,
    APC_JOINING,
    APC_STATE_COUNT
} ApcState;

static int APC_GetAPList(WMBssDesc *outAps, int capacity);
static int APC_SearchStart(u8 *bssid, u8 *essid, int essid_len, u32 option);
static int APC_Disconnect(void);
static int APC_End(void);
static int APC_Connect(WMBssDesc *wmbssdesc, u8 *wep_buf, u32 option);
static int APC_Init(void (*user_callback)(int, void *), void *workbuffer, int work_size);
static ApcState APC_GetState(void);

#endif
