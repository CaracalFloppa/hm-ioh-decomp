/* dwc_moveid.c: the transfer of the Wi-Fi settings to another DS over DS Download Play (overlay 6). Library
 * code.
 *
 * DWCi_MOVStopAdmitting, DWCi_MOVDropChildAndReadmit and DWCi_MOV_GetSentUserData are not in IoH.
 *
 * The parent sends the setup utility to the other DS with Download Play (dwc_mov_mbp.c), then shares data with
 * it over the wireless helper (dwc_mov_wh.c): first the language, then the settings map 64 bytes a step, until
 * the child reports how it went. mov_stt is the transfer's state (MOV_STATE_*), which move.c polls with
 * DWCi_MOVGetStatus; reset_kind says where a reset goes back to. */
#include <stdbool.h>
#include "setting.h"
#include "dwc_ac_internal.h"
#include "dwc_mov_mbp.h"
#include "dwc_mov_wh.h"
#include "dwc_mov_session.h"
#include <bm/dwc_backup.h>
#include "dwc_moveid.h"
#include <nitro.h>

/* GShareData.kind: what the DS that takes the settings answers, unless it says otherwise */
enum
{
    MOV_KIND_NONE = 0x00,               /* nothing yet */
    MOV_KIND_TAKING = 0x10,             /* takes the settings, asks for the next part */
    MOV_KIND_TAKING_20 = 0x20,          /* as TAKING, but the part is not counted */
    MOV_KIND_TAKEN = 0x40,              /* has them all */
    MOV_KIND_ENDED = 0x50,              /* broke off */
    MOV_KIND_FAILED_60 = 0x60,
    MOV_KIND_FAILED_70 = 0x70,
    MOV_KIND_LANGUAGE = 0xbc,           /* the parent's: data[0] is the language */
    MOV_KIND_LANGUAGE_TAKEN = 0xbd,     /* the child's answer */
    MOV_KIND_FAILED_FF = 0xff,
};

/* one machine's shared data a frame */
typedef struct
{
    u16 kind;
    u16 counter;
    u8 data[64];
} GShareData;

typedef struct
{
    u8 sSendBuf[256] ATTRIBUTE_ALIGN(32);
    u8 sRecvBuf[256];
    u16 data_seq_num;
    u16 send_data_kind;
    u32 parent_step_data_share_error_cnt;
    int sRecvFlag[16];
    u8 parent_recvd_userinfo_buf[1024];
    u16 moveid_tgid;
    u16 moveid_sChannel;
    DWCMemMap dummy_userinfo;
    GShareData dummy_gShareData;
    u8 mov_stt;
    u8 mov_stt_old;
    u8 language;
    u8 language_send_f;
    u32 data_send_cnt;
    u32 start_wait_child_cnt;
    u32 cnt;
    DWCi_MOV_MBPChildInfo *sChildInfo[1];
    DWCMemMap *p_user_info;
    MoverProgram *p_mov_data;
    u8 reset_kind;              /* after a reset: 1 waits for a DS again, 2 ends */
    GShareData *sShareDataPtr;
    MBGameRegistry game_registry;
} MoverWork;

static void _DWCi_MOVPrepare(void);
static void _DWCi_MOVSearchChannel(void);
static void _DWCi_MOVStartWaitChild(void);
static void _DWCi_MOV_WaitandDownloadandBoot_Child(void);
static void _DWCi_MOV_ReadyMovUserID(void);
static void _DWCi_MOV_MovUserID(void);
static void _DWCi_MOV_EraseFlashData(void);
static int _DWCi_MOVEnd(void);
static int JudgeConnectableChild(WMStartParentCallback *cb);
static void Parent_InitDataShare(void);
static void Parent_StepDataShare(u16 kind, u16 counter, u8 *data);
static void Parent_data_receive_progress(void);
static u16 Parent_get_child_data_kind(void);

static MoverWork *wk;

void DWCi_MOVInit(MoverMemory *wm, MoverProgram *md)
{
    wk = (MoverWork *)wm;
    DWCi_MOV_MBP_MemInit((u8 *)wm + sizeof(MoverWork));

    wk->moveid_tgid = 0;
    wk->moveid_sChannel = 0;
    wk->mov_stt = MOV_STATE_IDLE;
    wk->mov_stt_old = MOV_STATE_IDLE;
    wk->cnt = 0;
    Parent_InitDataShare();

    wk->game_registry.romFilePathp = md->romPath;
    wk->game_registry.gameNamep = md->title;
    wk->game_registry.gameIntroductionp = md->description;
    wk->game_registry.iconCharPathp = md->iconImagePath;
    wk->game_registry.iconPalettePathp = md->iconPalettePath;
    wk->game_registry.ggid = md->gameGroupId;
    wk->language = md->language;
    wk->game_registry.maxPlayerNum = 2;

    /* the ticks around the read time it for a report the build leaves out */
    OS_GetTick();
    DWCi_BACKUPlRead(&wk->dummy_userinfo);
    OS_GetTick();
    wk->p_user_info = DWCi_SETTINGlGetMemMap();
}

int DWCi_MOVFinalize(void)
{
    if (wk->mov_stt == MOV_STATE_IDLE || wk->mov_stt == MOV_STATE_UNUSED_20 || wk->mov_stt == MOV_STATE_CHILD_ENDED
        || wk->mov_stt == MOV_STATE_CHILD_FAILED || wk->mov_stt == MOV_STATE_ERROR_ENDED)
    {
        wk->mov_stt = MOV_STATE_END;
        wk->reset_kind = 0;
        return 1;
    }
    if (wk->mov_stt == MOV_STATE_WAIT_CHILD || wk->mov_stt == MOV_STATE_CHILD_ASKS
        || wk->mov_stt == MOV_STATE_SEND_PROGRAM || wk->mov_stt == MOV_STATE_CHILD_LEFT)
    {
        if (wk->mov_stt == MOV_STATE_WAIT_CHILD && wk->start_wait_child_cnt < 6)
        {
            return 0;
        }
        MB_EndToIdle();
        wk->mov_stt = MOV_STATE_RESET;
        wk->reset_kind = 2;
        return 1;
    }
    if (wk->mov_stt == MOV_STATE_LANGUAGE_TAKEN || wk->mov_stt == MOV_STATE_SEND_SETTINGS)
    {
        wk->mov_stt = MOV_STATE_CANCEL;
        return 1;
    }
    if (wk->mov_stt == MOV_STATE_DONE)
    {
        wk->mov_stt = MOV_STATE_END;
        return 1;
    }
    return 0;
}

static void _DWCi_MOVPrepare(void)
{
    DWCi_MOV_WH_SetGgid(wk->game_registry.ggid);
    wk->mov_stt = MOV_STATE_IDLE;
    wk->moveid_tgid = WM_GetNextTgid();
    MI_CpuCopy8(wk->p_user_info, wk->dummy_gShareData.data, sizeof(wk->dummy_gShareData.data));
    wk->language_send_f = 0;
    wk->parent_step_data_share_error_cnt = 0;
    wk->moveid_tgid++;
}

int DWCi_MOVStopAdmitting(void)
{
    if (wk->mov_stt == MOV_STATE_WAIT_CHILD || wk->mov_stt == MOV_STATE_UNUSED_20)
    {
        MB_EndToIdle();
        wk->mov_stt = MOV_STATE_RESET;
        wk->reset_kind = 0;
        return 1;
    }
    return 0;
}

int DWCi_MOVDropChildAndReadmit(void)
{
    if (wk->mov_stt == MOV_STATE_CHILD_ASKS || wk->mov_stt == MOV_STATE_CHILD_LEFT
        || wk->mov_stt == MOV_STATE_SEND_PROGRAM || wk->mov_stt == MOV_STATE_CHILD_BOOTED)
    {
        MB_EndToIdle();
        wk->mov_stt = MOV_STATE_RESET;
        wk->reset_kind = 1;
        return 1;
    }
    return 0;
}

int DWCi_MOVStartAdmitChild(void)
{
    if (wk->mov_stt == MOV_STATE_IDLE || wk->mov_stt == MOV_STATE_CHILD_FAILED || wk->mov_stt == MOV_STATE_ERROR_ENDED)
    {
        _DWCi_MOVPrepare();
        DWCi_MOV_WH_Initialize();
        wk->mov_stt = MOV_STATE_MEASURE_CHANNEL;
        return 1;
    }
    return 0;
}

int DWCi_MOVStartDownloadandBootChild(void)
{
    if (wk->mov_stt != MOV_STATE_CHILD_ASKS)
    {
        return 0;
    }
    wk->mov_stt = MOV_STATE_SEND_PROGRAM;
    DWCi_MOV_MBP_StartDownloadAll();
    return 1;
}

void DWCi_MOVFramework(void)
{
    switch (wk->mov_stt)
    {
    case MOV_STATE_IDLE:
        if (wk->reset_kind == 1)
        {
            wk->reset_kind = 0;
            DWCi_MOVStartAdmitChild();
        }
        else if (wk->reset_kind == 2)
        {
            wk->reset_kind = 0;
            wk->mov_stt = MOV_STATE_END;
        }
        break;
    case MOV_STATE_MEASURE_CHANNEL:
        _DWCi_MOVSearchChannel();
        break;
    case MOV_STATE_START_PARENT:
        _DWCi_MOVStartWaitChild();
        wk->mov_stt = MOV_STATE_WAIT_CHILD;
        break;
    case MOV_STATE_WAIT_CHILD:
        wk->start_wait_child_cnt++;
        _DWCi_MOV_WaitandDownloadandBoot_Child();
        break;
    case MOV_STATE_CHILD_ASKS:
    case MOV_STATE_SEND_PROGRAM:
        _DWCi_MOV_WaitandDownloadandBoot_Child();
        break;
    case MOV_STATE_CHILD_BOOTED:
        _DWCi_MOV_ReadyMovUserID();
        break;
    case MOV_STATE_WAIT_CONNECT:
    case MOV_STATE_LANGUAGE_TAKEN:
    case MOV_STATE_SEND_SETTINGS:
        _DWCi_MOV_MovUserID();
        break;
    case MOV_STATE_SETTINGS_TAKEN:
        _DWCi_MOV_EraseFlashData();
        break;
    case 0:
        break;
    case MOV_STATE_DONE:
        break;
    case MOV_STATE_CHILD_LEFT:
        break;
    case MOV_STATE_UNUSED_14:
        break;
    case MOV_STATE_UNUSED_15:
        break;
    case MOV_STATE_RESET:
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_RESET_WAIT;
        break;
    case MOV_STATE_RESET_WAIT:
        if (wk->cnt++ > 30)
        {
            _DWCi_MOVEnd();
        }
        break;
    case MOV_STATE_PROGRAM_CUT_OFF:
        MB_EndToIdle();
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_CHILD_END_WAIT;
        break;
    case MOV_STATE_UNUSED_19:
        if (wk->cnt++ > 30)
        {
            if (DWCi_MOV_WH_GetSystemState() == DWCi_MOV_WH_SYSSTATE_IDLE)
            {
                DWCi_MOV_WH_End();
                wk->mov_stt = MOV_STATE_UNUSED_20;
            }
        }
        break;
    case MOV_STATE_UNUSED_20:
        break;
    case MOV_STATE_CHILD_END:
        DWCi_MOV_WH_Finalize();
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_CHILD_END_WAIT;
        break;
    case MOV_STATE_CHILD_END_WAIT:
        if (wk->cnt++ > 30)
        {
            if (DWCi_MOV_WH_GetSystemState() == DWCi_MOV_WH_SYSSTATE_IDLE)
            {
                DWCi_MOV_WH_End();
                wk->mov_stt = MOV_STATE_CHILD_ENDED;
            }
        }
        break;
    case MOV_STATE_CHILD_ENDED:
        break;
    case MOV_STATE_CHILD_FAIL:
        DWCi_MOV_WH_Finalize();
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_CHILD_FAIL_WAIT;
        break;
    case MOV_STATE_CHILD_FAIL_WAIT:
        if (wk->cnt++ > 30)
        {
            if (DWCi_MOV_WH_GetSystemState() == DWCi_MOV_WH_SYSSTATE_IDLE)
            {
                DWCi_MOV_WH_End();
                wk->mov_stt = MOV_STATE_CHILD_FAILED;
            }
        }
        break;
    case MOV_STATE_CHILD_FAILED:
        break;
    case MOV_STATE_ERROR:
        DWCi_MOV_WH_Finalize();
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_ERROR_WAIT;
        break;
    case MOV_STATE_ERROR_WAIT:
        if (wk->cnt++ > 30)
        {
            if (DWCi_MOV_WH_GetSystemState() == DWCi_MOV_WH_SYSSTATE_IDLE)
            {
                DWCi_MOV_WH_End();
                wk->mov_stt = MOV_STATE_ERROR_ENDED;
            }
            else if (wk->cnt % 30 == 1 && wk->cnt > 55)
            {
                DWCi_MOV_WH_Finalize();
            }
        }
        break;
    case MOV_STATE_ERROR_ENDED:
        break;
    case MOV_STATE_CANCEL:
        DWCi_MOV_WH_Finalize();
        wk->cnt = 0;
        wk->mov_stt = MOV_STATE_CANCEL_WAIT;
        break;
    case MOV_STATE_CANCEL_WAIT:
        if (wk->cnt++ > 30)
        {
            if (DWCi_MOV_WH_GetSystemState() == DWCi_MOV_WH_SYSSTATE_IDLE)
            {
                DWCi_MOV_WH_End();
                wk->mov_stt = MOV_STATE_END;
            }
        }
        break;
    case MOV_STATE_UNUSED_30:
        DWCi_MOV_WH_Finalize();
        break;
    case MOV_STATE_STUCK:
        break;
    case MOV_STATE_END:
        break;
    }
}

void DWCi_MOVGetStatus(u8 *stt, u8 *change_f)
{
    *stt = wk->mov_stt;
    if (wk->mov_stt != wk->mov_stt_old)
    {
        *change_f = 1;
    }
    else
    {
        *change_f = 0;
    }
    wk->mov_stt_old = wk->mov_stt;
}

MBUserInfo *DWCi_GetChildInfo(void)
{
    return (MBUserInfo *)MB_CommGetChildUser(1);
}

static void _DWCi_MOVSearchChannel(void)
{
    switch (DWCi_MOV_WH_GetSystemState())
    {
    case DWCi_MOV_WH_SYSSTATE_IDLE:
        DWCi_MOV_WH_StartMeasureChannel();
        break;
    case DWCi_MOV_WH_SYSSTATE_MEASURECHANNEL:
        wk->moveid_sChannel = DWCi_MOV_WH_GetMeasureChannel();
        wk->start_wait_child_cnt = 0;
        wk->mov_stt = MOV_STATE_START_PARENT;
        break;
    case DWCi_MOV_WH_SYSSTATE_STOP:
        wk->start_wait_child_cnt = 0;
        wk->mov_stt = MOV_STATE_START_PARENT;
        break;
    case DWCi_MOV_WH_SYSSTATE_ERROR:
        DWCi_MOV_WH_Reset();
        break;
    case DWCi_MOV_WH_SYSSTATE_BUSY:
        break;
    case DWCi_MOV_WH_SYSSTATE_SCANNING:
    case DWCi_MOV_WH_SYSSTATE_CONNECTED:
    case DWCi_MOV_WH_SYSSTATE_DATASHARING:
    case DWCi_MOV_WH_SYSSTATE_KEYSHARING:
    case DWCi_MOV_WH_SYSSTATE_CONNECT_FAIL:
    default:
        OS_Terminate();
        break;
    }
}

static void _DWCi_MOVStartWaitChild(void)
{
    DWCi_MOV_MBP_Init(wk->game_registry.ggid, wk->moveid_tgid);
}

static void _DWCi_MOV_WaitandDownloadandBoot_Child(void)
{
    switch (DWCi_MOV_MBP_GetState())
    {
    case DWCi_MOV_MBP_STATE_IDLE:
        DWCi_MOV_MBP_Start(&wk->game_registry, wk->moveid_sChannel);
        break;
    case DWCi_MOV_MBP_STATE_ENTRY:
        if (DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBP_BMPTYPE_ENTRY))
        {
            wk->mov_stt = MOV_STATE_CHILD_ASKS;
        }
        else if (DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBP_BMPTYPE_DOWNLOADING) ||
                 DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBP_BMPTYPE_BOOTABLE))
        {
            wk->mov_stt = MOV_STATE_SEND_PROGRAM;
        }
        else if (wk->mov_stt == MOV_STATE_CHILD_ASKS && !DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBP_BMPTYPE_ENTRY))
        {
            wk->mov_stt = MOV_STATE_CHILD_LEFT;
        }
        break;
    case DWCi_MOV_MBP_STATE_DATASENDING:
        if (DWCi_MOV_MBP_IsBootableAll())
        {
            DWCi_MOV_MBP_StartRebootAll();
        }
        else if ((wk->mov_stt == MOV_STATE_SEND_PROGRAM || wk->mov_stt == MOV_STATE_CHILD_BOOTED) &&
                 !DWCi_MOV_MBP_GetChildBmp(DWCi_MOV_MBP_BMPTYPE_DOWNLOADING))
        {
            wk->mov_stt = MOV_STATE_PROGRAM_CUT_OFF;
        }
        break;
    case DWCi_MOV_MBP_STATE_COMPLETE:
        wk->mov_stt = MOV_STATE_CHILD_BOOTED;
        break;
    case DWCi_MOV_MBP_STATE_ERROR:
        DWCi_MOV_MBP_Cancel();
        wk->mov_stt = MOV_STATE_IDLE;
        break;
    case DWCi_MOV_MBP_STATE_STOP:
        switch (DWCi_MOV_WH_GetSystemState())
        {
        case DWCi_MOV_WH_SYSSTATE_IDLE:
            DWCi_MOV_WH_End();
            break;
        case DWCi_MOV_WH_SYSSTATE_STOP:
            wk->mov_stt = MOV_STATE_STUCK;
            break;
        case DWCi_MOV_WH_SYSSTATE_BUSY:
            break;
        default:
            wk->mov_stt = MOV_STATE_STUCK;
            break;
        }
        break;
    }
}

static void _DWCi_MOV_ReadyMovUserID(void)
{
    Parent_InitDataShare();
    DWCi_MOV_WH_SetJudgeAcceptFunc(JudgeConnectableChild);
    wk->mov_stt = MOV_STATE_WAIT_CONNECT;
}

static void _DWCi_MOV_MovUserID(void)
{
    switch (DWCi_MOV_WH_GetSystemState())
    {
    case DWCi_MOV_WH_SYSSTATE_IDLE:
        DWCi_MOV_WH_ParentConnect(DWCi_MOV_WH_CONNECTMODE_DS_PARENT, (u16)(wk->moveid_tgid + 1), wk->moveid_sChannel);
        break;
    case DWCi_MOV_WH_SYSSTATE_CONNECTED:
    case DWCi_MOV_WH_SYSSTATE_DATASHARING:
    case DWCi_MOV_WH_SYSSTATE_KEYSHARING:
        Parent_StepDataShare(MOV_KIND_NONE, wk->data_seq_num,
                             (u8 *)wk->p_user_info + wk->data_seq_num % 16 * sizeof(wk->dummy_gShareData.data));
        Parent_data_receive_progress();
        if (wk->mov_stt == MOV_STATE_ERROR)
        {
            break;
        }
        if (wk->parent_step_data_share_error_cnt > 480)
        {
            wk->mov_stt = MOV_STATE_ERROR;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_TAKING || Parent_get_child_data_kind() == MOV_KIND_TAKING_20)
        {
            Parent_get_child_data_kind();
            wk->mov_stt = MOV_STATE_SEND_SETTINGS;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_TAKEN)
        {
            wk->mov_stt = MOV_STATE_SETTINGS_TAKEN;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_FAILED_FF)
        {
            wk->mov_stt = MOV_STATE_ERROR;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_ENDED)
        {
            wk->mov_stt = MOV_STATE_CHILD_END;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_FAILED_60)
        {
            wk->mov_stt = MOV_STATE_CHILD_FAIL;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_FAILED_70)
        {
            wk->mov_stt = MOV_STATE_ERROR;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_NONE)
        {
            wk->mov_stt = MOV_STATE_WAIT_CONNECT;
        }
        else if (Parent_get_child_data_kind() == MOV_KIND_LANGUAGE_TAKEN)
        {
            wk->mov_stt = MOV_STATE_LANGUAGE_TAKEN;
        }
        else
        {
            wk->mov_stt = MOV_STATE_STUCK;
        }
        break;
    }
}

static void _DWCi_MOV_EraseFlashData(void)
{
    wk->mov_stt = MOV_STATE_DONE;
}

static int _DWCi_MOVEnd(void)
{
    if (DWCi_MOV_WH_GetSystemState() != DWCi_MOV_WH_SYSSTATE_IDLE)
    {
        return 0;
    }
    DWCi_MOV_WH_End();
    wk->mov_stt = MOV_STATE_IDLE;
    return 1;
}

static int JudgeConnectableChild(WMStartParentCallback *cb)
{
    u16 playerNo;

    playerNo = DWCi_MOV_MBP_GetPlayerNo(cb->macAddress);
    if (playerNo == 0)
    {
        return FALSE;
    }
    wk->sChildInfo[playerNo - 1] = DWCi_MOV_MBP_GetChildInfo(playerNo);
    return TRUE;
}

static void Parent_InitDataShare(void)
{
    MI_CpuFill8(wk->sRecvBuf, 0, sizeof(wk->sRecvBuf));
    MI_CpuFill8(wk->sSendBuf, 0, sizeof(wk->sSendBuf));
    wk->sShareDataPtr = (GShareData *)wk->sSendBuf;
}

static void Parent_StepDataShare(u16 kind, u16 counter, u8 *data)
{
    if (wk->language_send_f == 1)
    {
        wk->sShareDataPtr->kind = kind;
        wk->sShareDataPtr->counter = counter;
        MI_CpuCopy8(data, wk->sShareDataPtr->data, sizeof(wk->sShareDataPtr->data));
    }
    else
    {
        wk->parent_step_data_share_error_cnt++;
        wk->sShareDataPtr->kind = MOV_KIND_LANGUAGE;
        wk->sShareDataPtr->data[0] = wk->language;
    }

    if (DWCi_MOV_WH_GetSystemState() != DWCi_MOV_WH_SYSSTATE_DATASHARING)
    {
        return;
    }
    if (!DWCi_MOV_WH_StepDS(wk->sSendBuf))
    {
        wk->parent_step_data_share_error_cnt += 4;
        return;
    }
    if (wk->language_send_f == 0)
    {
        wk->parent_step_data_share_error_cnt++;
    }
    else
    {
        wk->parent_step_data_share_error_cnt = 0;
        if (DWCi_MOV_WH_GetBitmap() != 3)
        {
            wk->mov_stt = MOV_STATE_ERROR;
            return;
        }
    }

    {
        u16 i;
        u8 *adr;

        for (i = 0; i < 2; i++)
        {
            adr = (u8 *)DWCi_MOV_WH_GetSharedDataAdr(i);
            if (adr != NULL)
            {
                MI_CpuCopy8(adr, &wk->sRecvBuf[i * sizeof(GShareData)], sizeof(GShareData));
                wk->sRecvFlag[i] = TRUE;
            }
            else
            {
                wk->sRecvFlag[i] = FALSE;
            }
        }
    }
}

static void Parent_data_receive_progress(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
    {
        if (wk->sRecvFlag[i])
        {
            GShareData *sd;

            sd = (GShareData *)&wk->sRecvBuf[i * sizeof(GShareData)];
            if (i == 1)
            {
                if (wk->language_send_f == 1)
                {
                    if (sd->kind != MOV_KIND_TAKING)
                    {
                        return;
                    }
                    wk->data_send_cnt++;
                    if ((wk->data_send_cnt & 1) == 0)
                    {
                        wk->data_seq_num++;
                        if (wk->data_seq_num >= 36)
                        {
                            wk->data_seq_num = 0;
                        }
                    }
                }
                else
                {
                    wk->send_data_kind = MOV_KIND_LANGUAGE;
                    if (sd->kind == MOV_KIND_LANGUAGE_TAKEN)
                    {
                        wk->language_send_f = 1;
                        wk->data_seq_num = 0;
                        wk->data_send_cnt = 0;
                    }
                }
            }
        }
    }
}

static u16 Parent_get_child_data_kind(void)
{
    return ((GShareData *)wk->sRecvBuf)[1].kind;
}

u8 *DWCi_MOV_GetSentUserData(void)
{
    return (u8 *)wk->p_user_info;
}
