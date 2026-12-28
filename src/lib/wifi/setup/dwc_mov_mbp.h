/* dwc_mov_mbp.h: the DS Download Play parent of the Wi-Fi settings transfer. The DWCi_MOV_MBP_STATE_* values are
 * the order of dwc_mov_mbp.c's MBP_STATE_LABELS, whose strings name them. */
#ifndef DWCUTIL_DWC_MOV_MBP_H_
#define DWCUTIL_DWC_MOV_MBP_H_

#include <nitro.h>

#define DWCi_MOV_MBP_STATE_STOP        0
#define DWCi_MOV_MBP_STATE_IDLE        1
#define DWCi_MOV_MBP_STATE_ENTRY       2
#define DWCi_MOV_MBP_STATE_DATASENDING 3
#define DWCi_MOV_MBP_STATE_REBOOTING   4
#define DWCi_MOV_MBP_STATE_COMPLETE    5
#define DWCi_MOV_MBP_STATE_CANCEL      6
#define DWCi_MOV_MBP_STATE_ERROR       7

/* the connection state: the state and one bitmap of children per DWCi_MOV_MBPBmpType */
typedef struct
{
    u16 state;
    u16 connectChildBmp;
    u16 requestChildBmp;
    u16 entryChildBmp;
    u16 downloadChildBmp;
    u16 bootableChildBmp;
    u16 rebootChildBmp;
} DWCi_MOV_MBPState;

/* a connected child */
typedef struct
{
    MBUserInfo user;
    u8 macAddress[6];
    u16 playerNo;
} DWCi_MOV_MBPChildInfo;

typedef enum
{
    DWCi_MOV_MBP_BMPTYPE_CONNECT,
    DWCi_MOV_MBP_BMPTYPE_REQUEST,
    DWCi_MOV_MBP_BMPTYPE_ENTRY,
    DWCi_MOV_MBP_BMPTYPE_DOWNLOADING,
    DWCi_MOV_MBP_BMPTYPE_BOOTABLE,
    DWCi_MOV_MBP_BMPTYPE_REBOOT,
    DWCi_MOV_MBP_BMPTYPE_COUNT
} DWCi_MOV_MBPBmpType;

typedef enum
{
    DWCi_MOV_MBP_CHILDSTATE_NONE,
    DWCi_MOV_MBP_CHILDSTATE_CONNECTING,
    DWCi_MOV_MBP_CHILDSTATE_REQUEST,
    DWCi_MOV_MBP_CHILDSTATE_ENTRY,
    DWCi_MOV_MBP_CHILDSTATE_DOWNLOADING,
    DWCi_MOV_MBP_CHILDSTATE_BOOTABLE,
    DWCi_MOV_MBP_CHILDSTATE_REBOOT,
    DWCi_MOV_MBP_CHILDSTATE_COUNT
} DWCi_MOV_MBPChildState;

void DWCi_MOV_MBP_MemInit(void *workMemory);
void DWCi_MOV_MBP_Init(u32 ggid, u16 tgid);
void DWCi_MOV_MBP_Start(MBGameRegistry *gameInfo, u16 channel);
void DWCi_MOV_MBP_AcceptChild(u16 aid);
void DWCi_MOV_MBP_KickChild(u16 child_aid);
void DWCi_MOV_MBP_StartDownload(u16 child_aid);
void DWCi_MOV_MBP_StartDownloadAll(void);
int DWCi_MOV_MBP_IsBootableAll(void);
void DWCi_MOV_MBP_StartRebootAll(void);
void DWCi_MOV_MBP_Cancel(void);
u16 DWCi_MOV_MBP_GetState(void);
void DWCi_MOV_MBP_CopyState(DWCi_MOV_MBPState *state);
u16 DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBPBmpType bmpType);
DWCi_MOV_MBPChildState DWCi_MOV_MBP_GetChildState(u16 aid);
DWCi_MOV_MBPChildInfo *DWCi_MOV_MBP_GetChildInfo(u16 child_aid);
u16 DWCi_MOV_MBP_GetPlayerNo(u8 *macAddress);
u8 *DWCi_MOV_MBP_FindChildAddress(u16 aid);

#endif
