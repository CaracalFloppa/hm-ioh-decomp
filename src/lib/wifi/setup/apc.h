/* apc.h: the access point client under the AOSS link layer (overlay 6): a WCM state machine that starts the
 * wireless manager, searches, connects and disconnects, and reports each step to one callback. */
#ifndef AOSS_APC_H_
#define AOSS_APC_H_

#include <nitroWiFi.h>

/* The client's state. */
typedef enum
{
    APC_OFF,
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

int APC_GetAPList(WMBssDesc *WMBssdescBuf, int list_max);
int APC_SearchStart(u8 *bssid, u8 *essid, int essid_len, u32 option);
int APC_SearchEnd(void);
int APC_Disconnect(void);
int APC_End(void);
int APC_Connect(WMBssDesc *wmbssdesc, u8 *wep_buf, u32 option);
int APC_Init(void (*user_callback)(int, void *), void *workbuffer, int work_size);

#endif
