/* dwc_mov_mbp.c: the DS Download Play parent of the Wi-Fi settings transfer (overlay 6). Library code.
 *
 * DWCi_MOV_MBP_CopyState and DWCi_MOV_MBP_FindChildAddress are not in IoH. The file is NitroSDK's
 * multiboot demo parent (mbp.c) with a DWCi_MOV_ prefix and its state in a work area: the inline bitmap helpers
 * below follow that demo's MBP_AddBitmap, MBP_DisconnectChildFromBmp and MBP_DisconnectChild.
 *
 * A child connects, asks to join (accepted while the parent takes entries), is sent the program and reboots into it;
 * ParentStateCallback follows each child through one bitmap per step. MBP_STATE_LABELS and PARENT_EVENT_NAMES name
 * the states for a debug report the build leaves out. */
#include "dwc_mov_session.h"
#include "dwc_mov_wh.h"
#include "dwc_mov_mbp.h"
#include <nitro.h>
#include <dwc_report.h>

/* the parent's work area, handed to DWCi_MOV_MBP_MemInit; the wireless helper's follows it */
typedef struct
{
    DWCi_MOV_MBPState mbpState;
    DWCi_MOV_MBPChildInfo childInfo[1];
    u8 boot_seg_buf[65536]; /* the program's boot segment */
    u32 work_area_for_mb[11328] ATTRIBUTE_ALIGN(32); /* MB_Init's work area */
    u32 *sCWork;
    u8 *sFilebuf;
} DWCi_MOV_WPB_WORK;

static int DWCi_MOV_MBP_RegistFile(MBGameRegistry *gameInfo);
static void MBPi_CheckAllReboot(void);
static void ParentStateCallback(u16 child_aid, u32 status, void *arg);
static void DWCi_MOV_MBP_ChangeState(u16 state);

static DWCi_MOV_WPB_WORK *wb;

static inline void DWCi_MOV_MBP_AddBitmap(u16 *pBitmap, u16 aid)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    *pBitmap |= 1 << aid;
    (void)OS_RestoreInterrupts(enabled);
}

static inline void DWCi_MOV_MBP_DisconnectChildFromBmp(u16 aid)
{
    u16 aidMask = (u16)~(1 << aid);
    OSIntrMode enabled = OS_DisableInterrupts();

    wb->mbpState.connectChildBmp &= aidMask;
    wb->mbpState.requestChildBmp &= aidMask;
    wb->mbpState.entryChildBmp &= aidMask;
    wb->mbpState.downloadChildBmp &= aidMask;
    wb->mbpState.bootableChildBmp &= aidMask;
    wb->mbpState.rebootChildBmp &= aidMask;
    (void)OS_RestoreInterrupts(enabled);
}

static inline void DWCi_MOV_MBP_DisconnectChild(u16 aid)
{
    DWCi_MOV_MBP_DisconnectChildFromBmp(aid);
    MB_DisconnectChild(aid);
}

void DWCi_MOV_MBP_MemInit(void *workMemory)
{
    wb = workMemory;
    DWCi_MOV_WH_MemInit((u8 *)workMemory + sizeof(DWCi_MOV_WPB_WORK));
    wb->sCWork = NULL;
    wb->sFilebuf = NULL;
}

void DWCi_MOV_MBP_Init(u32 ggid, u16 tgid)
{
    MBUserInfo myUser;
    OSOwnerInfo info;

    OS_GetOwnerInfo(&info);
    myUser.favoriteColor = info.favoriteColor;
    myUser.nameLength = (u8)info.nickNameLength;
    MI_CpuCopy8(info.nickName, myUser.name, (u32)(info.nickNameLength * 2));
    myUser.playerNo = 0;

    wb->mbpState = (const DWCi_MOV_MBPState){ DWCi_MOV_MBP_STATE_STOP, 0, 0, 0, 0, 0, 0 };

    wb->sCWork = wb->work_area_for_mb;
    if (MB_Init(wb->sCWork, &myUser, ggid, tgid, DWCi_MOV_WH_DMA_NO) != MB_SUCCESS)
    {
        OS_Terminate();
    }
    MB_SetParentCommParam(MB_COMM_PARENT_SEND_MIN, 1);
    MB_CommSetParentStateCallback(ParentStateCallback);
    DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_IDLE);
}

void DWCi_MOV_MBP_Start(MBGameRegistry *gameInfo, u16 channel)
{
    DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_ENTRY);
    if (MB_StartParentFromIdle(channel) != MB_SUCCESS)
    {
        DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_ERROR);
        return;
    }
    if (!DWCi_MOV_MBP_RegistFile(gameInfo))
    {
        OS_Terminate();
    }
}

static int DWCi_MOV_MBP_RegistFile(MBGameRegistry *gameInfo)
{
    FSFile file, *p_file;
    u32 bufferSize;
    int ret = FALSE;

    if (!gameInfo->romFilePathp)
    {
        p_file = NULL;
    }
    else
    {
        FS_InitFile(&file);
        if (!FS_OpenFile(&file, gameInfo->romFilePathp))
        {
            return ret;
        }
        p_file = &file;
    }

    bufferSize = MB_GetSegmentLength(p_file);
    if (bufferSize != 0)
    {
        wb->sFilebuf = wb->boot_seg_buf;
        if (wb->sFilebuf != NULL)
        {
            if (MB_ReadSegment(p_file, wb->sFilebuf, sizeof(wb->boot_seg_buf)))
            {
                if (MB_RegisterFile(gameInfo, wb->sFilebuf))
                {
                    ret = TRUE;
                }
            }
        }
    }

    if (p_file == &file)
    {
        FS_CloseFile(&file);
    }
    return ret;
}

void DWCi_MOV_MBP_AcceptChild(u16 aid)
{
    if (!MB_CommResponseRequest(aid, MB_COMM_RESPONSE_REQUEST_ACCEPT))
    {
        DWCi_MOV_MBP_DisconnectChild(aid);
        return;
    }
}

void DWCi_MOV_MBP_KickChild(u16 child_aid)
{
    if (!MB_CommResponseRequest(child_aid, MB_COMM_RESPONSE_REQUEST_KICK))
    {
        DWCi_MOV_MBP_DisconnectChild(child_aid);
        return;
    }
    {
        OSIntrMode enabled = OS_DisableInterrupts();

        wb->mbpState.requestChildBmp &= ~(1 << child_aid);
        wb->mbpState.connectChildBmp &= ~(1 << child_aid);
        (void)OS_RestoreInterrupts(enabled);
    }
}

void DWCi_MOV_MBP_StartDownload(u16 child_aid)
{
    if (!MB_CommStartSending(child_aid))
    {
        DWCi_MOV_MBP_DisconnectChild(child_aid);
        return;
    }
    {
        OSIntrMode enabled = OS_DisableInterrupts();

        wb->mbpState.entryChildBmp &= ~(1 << child_aid);
        wb->mbpState.downloadChildBmp |= 1 << child_aid;
        (void)OS_RestoreInterrupts(enabled);
    }
}

void DWCi_MOV_MBP_StartDownloadAll(void)
{
    u16 i;

    DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_DATASENDING);
    for (i = 1; i < 16; i++)
    {
        if (!(wb->mbpState.connectChildBmp & (1 << i)))
        {
            continue;
        }
        if (wb->mbpState.requestChildBmp & (1 << i))
        {
            continue;
        }
        if (!(wb->mbpState.entryChildBmp & (1 << i)))
        {
            DWCi_MOV_MBP_DisconnectChild(i);
            continue;
        }
        DWCi_MOV_MBP_StartDownload(i);
    }
}

int DWCi_MOV_MBP_IsBootableAll(void)
{
    u16 i;

    if (wb->mbpState.connectChildBmp == 0)
    {
        return FALSE;
    }
    for (i = 1; i < 16; i++)
    {
        if (!(wb->mbpState.connectChildBmp & (1 << i)))
        {
            continue;
        }
        if (!MB_CommIsBootable(i))
        {
            return FALSE;
        }
    }
    return TRUE;
}

void DWCi_MOV_MBP_StartRebootAll(void)
{
    u16 i;
    u16 sentChild = 0;

    for (i = 1; i < 16; i++)
    {
        if (!(wb->mbpState.bootableChildBmp & (1 << i)))
        {
            continue;
        }
        if (!MB_CommBootRequest(i))
        {
            DWCi_MOV_MBP_DisconnectChild(i);
            continue;
        }
        sentChild |= 1 << i;
    }
    if (sentChild == 0)
    {
        DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_ERROR);
    }
    else
    {
        DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_REBOOTING);
    }
}

void DWCi_MOV_MBP_Cancel(void)
{
    DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_CANCEL);
    MB_EndToIdle();
}

static void MBPi_CheckAllReboot(void)
{
    if (wb->mbpState.state == DWCi_MOV_MBP_STATE_REBOOTING &&
        wb->mbpState.connectChildBmp == wb->mbpState.rebootChildBmp)
    {
        MB_EndToIdle();
    }
}

static void ParentStateCallback(u16 child_aid, u32 status, void *arg)
{
    static const char *PARENT_EVENT_NAMES[] = {
        "MB_COMM_PSTATE_NONE",
        "MB_COMM_PSTATE_INIT_COMPLETE",
        "MB_COMM_PSTATE_CONNECTED",
        "MB_COMM_PSTATE_DISCONNECTED",
        "MB_COMM_PSTATE_KICKED",
        "MB_COMM_PSTATE_REQ_ACCEPTED",
        "MB_COMM_PSTATE_SEND_PROCEED",
        "MB_COMM_PSTATE_SEND_COMPLETE",
        "MB_COMM_PSTATE_BOOT_REQUEST",
        "MB_COMM_PSTATE_BOOT_STARTABLE",
        "MB_COMM_PSTATE_REQUESTED",
        "MB_COMM_PSTATE_MEMBER_FULL",
        "MB_COMM_PSTATE_END",
        "MB_COMM_PSTATE_ERROR",
        "MB_COMM_PSTATE_WAIT_TO_SEND",
    };

    DWC_Printf(DWC_REPORTFLAG_UTIL, "%s\n", PARENT_EVENT_NAMES[status]);

    switch (status)
    {
    case MB_COMM_PSTATE_CONNECTED:
        if (DWCi_MOV_MBP_GetState() != DWCi_MOV_MBP_STATE_ENTRY)
        {
            break;
        }
        DWCi_MOV_MBP_AddBitmap(&wb->mbpState.connectChildBmp, child_aid);
        WM_CopyBssid(((WMStartParentCallback *)arg)->macAddress, wb->childInfo[child_aid - 1].macAddress);
        wb->childInfo[child_aid - 1].playerNo = child_aid;
        break;

    case MB_COMM_PSTATE_DISCONNECTED:
        if (DWCi_MOV_MBP_GetChildState(child_aid) != DWCi_MOV_MBP_CHILDSTATE_REBOOT)
        {
            DWCi_MOV_MBP_DisconnectChildFromBmp(child_aid);
            MBPi_CheckAllReboot();
        }
        break;

    case MB_COMM_PSTATE_REQUESTED:
        {
            MBUserInfo *userInfo;

            if (DWCi_MOV_MBP_GetState() != DWCi_MOV_MBP_STATE_ENTRY)
            {
                DWCi_MOV_MBP_KickChild(child_aid);
                break;
            }
            wb->mbpState.requestChildBmp |= 1 << child_aid;
            DWCi_MOV_MBP_AcceptChild(child_aid);
            userInfo = (MBUserInfo *)MB_CommGetChildUser(child_aid);
            if (userInfo != NULL)
            {
                MI_CpuCopy8(userInfo, &wb->childInfo[child_aid - 1].user, sizeof(MBUserInfo));
            }
        }
        break;

    case MB_COMM_PSTATE_WAIT_TO_SEND:
        wb->mbpState.requestChildBmp &= ~(1 << child_aid);
        wb->mbpState.entryChildBmp |= 1 << child_aid;
        if (DWCi_MOV_MBP_GetState() == DWCi_MOV_MBP_STATE_DATASENDING)
        {
            DWCi_MOV_MBP_StartDownload(child_aid);
        }
        break;

    case MB_COMM_PSTATE_SEND_COMPLETE:
        wb->mbpState.downloadChildBmp &= ~(1 << child_aid);
        wb->mbpState.bootableChildBmp |= 1 << child_aid;
        break;

    case MB_COMM_PSTATE_BOOT_STARTABLE:
        wb->mbpState.bootableChildBmp &= ~(1 << child_aid);
        wb->mbpState.rebootChildBmp |= 1 << child_aid;
        MBPi_CheckAllReboot();
        break;

    case MB_COMM_PSTATE_END:
        if (DWCi_MOV_MBP_GetState() == DWCi_MOV_MBP_STATE_REBOOTING)
        {
            DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_COMPLETE);
        }
        else
        {
            DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_STOP);
        }
        if (wb->sFilebuf != NULL)
        {
            wb->sFilebuf = NULL;
        }
        if (wb->sCWork != NULL)
        {
            wb->sCWork = NULL;
        }
        break;

    case MB_COMM_PSTATE_ERROR:
        switch (((MBErrorStatus *)arg)->errcode)
        {
        case MB_ERRCODE_INVALID_PARAM:
        case MB_ERRCODE_INVALID_STATE:
        case MB_ERRCODE_FATAL:
            DWCi_MOV_MBP_ChangeState(DWCi_MOV_MBP_STATE_ERROR);
            break;
        case MB_ERRCODE_WM_FAILURE:
            break;
        }
        break;

    case MB_COMM_PSTATE_INIT_COMPLETE:
        break;
    case MB_COMM_PSTATE_KICKED:
        break;
    case MB_COMM_PSTATE_REQ_ACCEPTED:
        break;
    case MB_COMM_PSTATE_SEND_PROCEED:
        break;
    case MB_COMM_PSTATE_BOOT_REQUEST:
        break;
    case MB_COMM_PSTATE_MEMBER_FULL:
        break;
    case MB_COMM_PSTATE_NONE:
    default:
        OS_Terminate();
        break;
    }
}

static void DWCi_MOV_MBP_ChangeState(u16 state)
{
    static const char *MBP_STATE_LABELS[] = {
        "DWCi_MOV_MBP_STATE_STOP",
        "DWCi_MOV_MBP_STATE_IDLE",
        "DWCi_MOV_MBP_STATE_ENTRY",
        "DWCi_MOV_MBP_STATE_DATASENDING",
        "DWCi_MOV_MBP_STATE_REBOOTING",
        "DWCi_MOV_MBP_STATE_COMPLETE",
        "DWCi_MOV_MBP_STATE_CANCEL",
        "DWCi_MOV_MBP_STATE_ERROR",
    };

    DWC_Printf(DWC_REPORTFLAG_UTIL, "%s -> %s\n", MBP_STATE_LABELS[wb->mbpState.state], MBP_STATE_LABELS[state]);
    wb->mbpState.state = state;
}

u16 DWCi_MOV_MBP_GetState(void)
{
    return wb->mbpState.state;
}

void DWCi_MOV_MBP_CopyState(DWCi_MOV_MBPState *state)
{
    MI_CpuCopy8(&wb->mbpState, state, sizeof(DWCi_MOV_MBPState));
}

u16 DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBPBmpType bmpType)
{
    /* retail keeps this table in .data, zero-filled: the one table is built with explicit_zero_data (without it the
     * zero initializer goes to .bss) */
#pragma push
#pragma explicit_zero_data on
    static u16 *BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_COUNT] = { NULL };
#pragma pop

    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_CONNECT] = &wb->mbpState.connectChildBmp;
    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_REQUEST] = &wb->mbpState.requestChildBmp;
    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_ENTRY] = &wb->mbpState.entryChildBmp;
    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_DOWNLOADING] = &wb->mbpState.downloadChildBmp;
    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_BOOTABLE] = &wb->mbpState.bootableChildBmp;
    BITMAPS_BY_TYPE[DWCi_MOV_MBP_BMPTYPE_REBOOT] = &wb->mbpState.rebootChildBmp;

    return *BITMAPS_BY_TYPE[bmpType];
}

DWCi_MOV_MBPChildState DWCi_MOV_MBP_GetChildState(u16 aid)
{
    DWCi_MOV_MBPState tmpState;
    OSIntrMode enabled = OS_DisableInterrupts();

    if (!(wb->mbpState.connectChildBmp & (u16)(1 << aid)))
    {
        (void)OS_RestoreInterrupts(enabled);
        return DWCi_MOV_MBP_CHILDSTATE_NONE;
    }
    MI_CpuCopy8(&wb->mbpState, &tmpState, sizeof(DWCi_MOV_MBPState));
    (void)OS_RestoreInterrupts(enabled);

    if (tmpState.requestChildBmp & (u16)(1 << aid))
    {
        return DWCi_MOV_MBP_CHILDSTATE_REQUEST;
    }
    if (tmpState.entryChildBmp & (u16)(1 << aid))
    {
        return DWCi_MOV_MBP_CHILDSTATE_ENTRY;
    }
    if (tmpState.downloadChildBmp & (u16)(1 << aid))
    {
        return DWCi_MOV_MBP_CHILDSTATE_DOWNLOADING;
    }
    if (tmpState.bootableChildBmp & (u16)(1 << aid))
    {
        return DWCi_MOV_MBP_CHILDSTATE_BOOTABLE;
    }
    if (tmpState.rebootChildBmp & (u16)(1 << aid))
    {
        return DWCi_MOV_MBP_CHILDSTATE_REBOOT;
    }
    return DWCi_MOV_MBP_CHILDSTATE_CONNECTING;
}

DWCi_MOV_MBPChildInfo *DWCi_MOV_MBP_GetChildInfo(u16 child_aid)
{
    if (!(wb->mbpState.connectChildBmp & (1 << child_aid)))
    {
        return NULL;
    }
    return &wb->childInfo[child_aid - 1];
}

u16 DWCi_MOV_MBP_GetPlayerNo(u8 *macAddress)
{
    u16 i;

    for (i = 1; i < 2; i++)
    {
        if (!(wb->mbpState.connectChildBmp & (1 << i)))
        {
            continue;
        }
        if (WM_IsBssidEqual(macAddress, wb->childInfo[i - 1].macAddress))
        {
            return wb->childInfo[i - 1].playerNo;
        }
    }
    return 0;
}

u8 *DWCi_MOV_MBP_FindChildAddress(u16 aid)
{
    if (!(wb->mbpState.connectChildBmp & (1 << aid)))
    {
        return NULL;
    }
    return wb->childInfo[aid - 1].macAddress;
}
