/* aosslink.c: the AOSS link layer (overlay 6): Buffalo's AOSS client on the DS wireless driver. It runs the
 * access point client (apc.c) for the client: start and end it, list the access points around, join one with
 * its WEP key, and turn each step's callback into a message the waiting call receives. Library code, built
 * into Nintendo's DWC.
 *
 * The game's link dropped AOSSi_ConfigureIp and AOSS_SetProgressHandler. Built as Thumb code.
 *
 * The client's callback events (apc.c reports each WCM notice as one number): 1 any notice without a number of its
 * own, 2 an error, 4 a search round finished (the AtermStation client's), 5 an access point was found, 6 the start-up
 * finished, 8 a search began, 9 it could not begin, 10 the search ended, 11 it could not end, 12 the connection is
 * up, 13 the connection failed, 14 the link is down, 15 the disconnection failed, 20 the clean-up finished. The
 * alarms below post 18 and 19 when they run out.
 *
 * Each wait's switch compiles to a jump table that runs to its highest case, so the original named some failures
 * (case labels that share the default's code) besides the events it handles; which ones is not recoverable. The
 * labels 1, 2, 3 and 15 (plus 6 while ending) are ours: they give retail's tables. */
#include <nitroWiFi.h>

#include "apc.h"
#include "wireless_types.h"
#include "aoss_protocol.h"
#include "aosslink.h"

/* One supported-rate bit of WMBssDesc.rateSet and the same rate in 500 kbit/s units, as wlla_rateset lists it. */
typedef struct
{
    u16 apc;
    u8 wlla;
    u8 dummy;
} RATESET;

/* This order gives retail's .bss layout. */
void *(*AOSSi_Alloc)(unsigned long);
void (*AOSSi_Free)(void *);
static void (*progressHandler)(AossProgress);
static u8 *clientMemory;
static u8 wep_buf[96];
static WMBssDesc connect_bssdesc;
static void *aoss_msgArray[4];
static OSMessageQueue aoss_mq;

static RATESET rateset_table[12] = {
    {0x0001, 2, 0},   {0x0002, 4, 0},   {0x0004, 11, 0},  {0x0008, 12, 0},  {0x0010, 18, 0},   {0x0020, 22, 0},
    {0x0040, 24, 0},  {0x0080, 36, 0},  {0x0100, 48, 0},  {0x0200, 72, 0},  {0x0400, 96, 0},   {0x0800, 108, 0},
};

/* The access point's description as the AOSS client reads it. */
static void Set_WLLA_BSS_INFO(WMBssDesc *bd, WLLA_BSS_INFO *bi)
{
    int i;
    u32 support_rate_count;

    bi->Ssid.Len = bd->ssidLength;
    MI_CpuCopy16(bd->ssid, bi->Ssid.Ssid, 32);
    bi->Channel = bd->channel;
    MI_CpuCopy16(bd->bssid, bi->Bssid, 6);

    support_rate_count = 0;
    for (i = 0; i < 12; i++)
    {
        if (bd->rateSet.support & rateset_table[i].apc)
        {
            bi->SupportRates.RateCodes[support_rate_count] = rateset_table[i].wlla;
            if (bd->rateSet.basic & rateset_table[i].apc)
            {
                bi->SupportRates.RateCodes[support_rate_count] |= 0x80;
            }
            support_rate_count++;
        }
    }
    bi->SupportRates.RateCount = support_rate_count;
    bi->BeaconPeriod = bd->beaconPeriod;

    if ((bd->capaInfo & 3) == 1)
    {
        bi->Capability = 1;
    }
    else if ((bd->capaInfo & 3) == 2)
    {
        bi->Capability = 2;
    }
    else
    {
        bi->Capability = 0;
    }
}

/* The SSID the client asks for, into the description handed to APC_Connect. */
static void Get_WLLA_SSID_PARAM(WLLA_SSID *ssid, WMBssDesc *bd)
{
    MI_CpuClear16(bd->ssid, 32);
    bd->ssidLength = ssid->Len;
    MI_CpuCopy8(ssid->Ssid, bd->ssid, bd->ssidLength);
}

static void Set_WLLA_LINK_STAT(WLLA_LINK_STAT *linkInfo, WMBssDesc *bd, u32 joined)
{
    linkInfo->LinkStat = joined;
    Set_WLLA_BSS_INFO(bd, &linkInfo->BssInfo);
}

static void aoss_apc_callback(int event, void *)
{
    OS_SendMessage(&aoss_mq, (OSMessage)event, OS_MESSAGE_NOBLOCK);
}

static void alarmCallback(void *event)
{
    OS_SendMessage(&aoss_mq, event, OS_MESSAGE_NOBLOCK);
}

int AOSSi_InitLocal(void *(*alloc)(unsigned long), void (*free)(void *))
{
    void *msg;
    OSIntrMode enabled;
    int loop_flag = 1;

    OS_InitMessageQueue(&aoss_mq, aoss_msgArray, 4);

    if (alloc == NULL || free == NULL)
    {
        return -1;
    }

    enabled = OS_DisableInterrupts();
    AOSSi_Alloc = alloc;
    AOSSi_Free = free;
    OS_RestoreInterrupts(enabled);

    clientMemory = AOSSi_Alloc(0x5890);
    if (clientMemory == NULL)
    {
        return -1;
    }

    if (APC_Init(aoss_apc_callback, clientMemory, 0x5890) == 0)
    {
        loop_flag = 0;
    }

    while (loop_flag)
    {
        OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_BLOCK);
        switch ((int)msg)
        {
        case 6:
            return 0;
        case 4:
        case 5:
            break;
        case 1:
        case 2:
        case 3:
        case 15:
        default:
            loop_flag = 0;
            break;
        }
    }

    AOSSi_Free(clientMemory);
    return -1;
}

int AOSSi_EndLocal(void)
{
    void *msg;
    OSIntrMode enabled;
    int loop_flag = 1;
    int rc = -1;

    if (AOSSi_Free == NULL)
    {
        return rc;
    }

    if (APC_End() == 0)
    {
        return -1;
    }

    while (loop_flag)
    {
        OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_BLOCK);
        switch ((int)msg)
        {
        case 20:
            loop_flag = 0;
            rc = 0;
            AOSSi_Free(clientMemory);
            break;
        case 4:
        case 5:
            break;
        case 1:
        case 2:
        case 3:
        case 6:
        case 15:
        default:
            loop_flag = 0;
            break;
        }
    }

    enabled = OS_DisableInterrupts();
    AOSSi_Alloc = NULL;
    AOSSi_Free = NULL;
    OS_RestoreInterrupts(enabled);
    return rc;
}

int AOSSi_Disconnect(void)
{
    void *msg;
    int loop_flag = 1;
    int rc = -1;

    if (APC_Disconnect() != 0)
    {
        while (loop_flag)
        {
            OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_BLOCK);
            switch ((int)msg)
            {
            case 14:
                loop_flag = 0;
                rc = 0;
                break;
            default:
                loop_flag = 0;
                break;
            }
        }
    }
    return rc;
}

/* Searches every channel until access points were reported nine times (or until the 8-second alarm) and hands
 * the client a list it frees. */
int AOSSi_WLANGetBSSList(WLLA_BSS_LIST **bssList)
{
    int i;
    void *msg;
    OSAlarm alarm;
    int rc = -1;
    int loop_flag = 1;
    int search_end_flag = 0;
    WLLA_BSS_LIST *ptr;
    WMBssDesc *bssdesc_array;
    WMBssDesc *bssdesc_org;
    int num_bss_info = 0;
    int ap_found_event_count = 0;

    if (AOSSi_Alloc == NULL || AOSSi_Free == NULL)
    {
        return -1;
    }

    bssdesc_array = AOSSi_Alloc(sizeof(WMBssDesc) * 64);
    if (bssdesc_array == NULL)
    {
        return -1;
    }
    bssdesc_org = bssdesc_array;

    if (APC_SearchStart(NULL, NULL, 0, WCM_OPTION_CHANNEL_ALL | WCM_OPTION_SCANTYPE_ACTIVE) != 0)
    {
        OS_CreateAlarm(&alarm);
        OS_SetAlarm(&alarm, OS_MilliSecondsToTicks(8000), alarmCallback, (void *)19);

        while (loop_flag)
        {
            OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_BLOCK);
            switch ((int)msg)
            {
            case 19:
                if (search_end_flag == 0)
                {
                    if (ap_found_event_count)
                    {
                        num_bss_info = APC_GetAPList(bssdesc_array, 64);
                    }
                    if (APC_SearchEnd() == 0)
                    {
                        goto exit;
                    }
                    search_end_flag = 1;
                }
                break;
            case 5:
                if (search_end_flag == 0)
                {
                    if (ap_found_event_count < 8)
                    {
                        ap_found_event_count++;
                    }
                    else
                    {
                        num_bss_info = APC_GetAPList(bssdesc_array, 64);
                        if (APC_SearchEnd() == 0)
                        {
                            goto exit;
                        }
                        search_end_flag = 1;
                    }
                }
                break;
            case 4:
            case 8:
            case 18:
                break;
            case 10:
                loop_flag = 0;
                rc = 0;
                break;
            case 1:
            case 2:
            case 3:
            case 15:
            default:
                goto exit;
            }
        }

        if (num_bss_info)
        {
            ptr = AOSSi_Alloc(sizeof(WLLA_BSS_LIST) + (num_bss_info - 1) * sizeof(WLLA_BSS_INFO));
            if (ptr == NULL)
            {
                /* A debug print stood here (OS_TPrintf is ((void)0) in a FINALROM build): without a statement the
                 * goto folds into the test and the bytes differ. The wording is ours. */
                OS_TPrintf("AOSSi_WLANGetBSSList: no memory for the list\n");
                goto exit;
            }
        }
        else
        {
            ptr = AOSSi_Alloc(sizeof(WLLA_BSS_LIST));
            if (ptr == NULL)
            {
                goto exit;
            }
        }
        *bssList = ptr;
        ptr->Num = num_bss_info;
        for (i = 0; i < num_bss_info; i++)
        {
            Set_WLLA_BSS_INFO(bssdesc_array, &ptr->BssInfo[i]);
            bssdesc_array++;
        }

    /* Every failed step jumps here, past the list's allocation: the alarm and the queued messages still go. */
    exit:
        OS_CancelAlarm(&alarm);
        while (OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_NOBLOCK) == TRUE)
        {
        }
    }

    AOSSi_Free(bssdesc_org);
    return rc;
}

/* Finds the access point by its SSID (8-second alarm) and joins it with the client's WEP key, trying the
 * connection three times at most. Built at optimization level 2 without propagation: at the file's level mwcc
 * deletes the empty loop over the found SSID (the OS_TPrintf below, compiled out) that retail keeps. */
#pragma push
#pragma optimization_level 2
#pragma opt_propagation off
int AOSSi_WLANConnect(WLLA_CONNECT_PARAM *conParam, WLLA_LINK_STAT *linkStat)
{
    void *msg;
    OSAlarm alarm;
    int loop_flag = 1;
    int ret_code = -1;
    int connect_retry_count;
    int connect_lock = 0;
    u32 link_status;
    u32 connect_option;
    u8 wep_id = 0;

    if (conParam->AuthAlgo == 0)
    {
        connect_option = WCM_OPTION_AUTH_OPENSYSTEM;
    }
    else if (conParam->AuthAlgo == 1)
    {
        connect_option = WCM_OPTION_AUTH_SHAREDKEY;
    }
    connect_option |= WCM_OPTION_POWER_ACTIVE;

    MI_CpuFill8(wep_buf, 0, sizeof(wep_buf));
    if (conParam->Key.Len == 5)
    {
        wep_buf[0] = WCM_WEPMODE_40;
    }
    else if (conParam->Key.Len == 13)
    {
        wep_buf[0] = WCM_WEPMODE_104;
    }
    else if (conParam->Key.Len == 16)
    {
        wep_buf[0] = WCM_WEPMODE_128;
    }
    else
    {
        return -1;
    }
    wep_buf[1] = wep_id;
    MI_CpuCopy8(conParam->Key.Key, &wep_buf[2 + wep_id * 20], conParam->Key.Len);

    WCM_ClearApList();
    if (APC_SearchStart(NULL, conParam->Ssid.Ssid, conParam->Ssid.Len,
                        WCM_OPTION_CHANNEL_ALL | WCM_OPTION_SCANTYPE_ACTIVE) != 0)
    {
        connect_retry_count = 0;
        OS_CreateAlarm(&alarm);
        OS_SetAlarm(&alarm, OS_MilliSecondsToTicks(8000), alarmCallback, (void *)18);

        while (loop_flag)
        {
            OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_BLOCK);
            switch ((int)msg)
            {
            case 18:
                if (connect_lock == 0)
                {
                    loop_flag = 0;
                }
                /* fall through */
            case 19:
                if (connect_lock != 0)
                {
                    OS_TPrintf("scan timeout while connecting\n"); /* ours: the print's text is not known */
                }
                break;
            case 5:
                if (connect_lock == 0)
                {
                    int i;

                    OS_CancelAlarm(&alarm);
                    if (APC_GetAPList(&connect_bssdesc, 1) != 1)
                    {
                        loop_flag = 0;
                        break;
                    }
                    Get_WLLA_SSID_PARAM(&conParam->Ssid, &connect_bssdesc);
                    for (i = 0; i < connect_bssdesc.ssidLength; i++)
                    {
                        OS_TPrintf("%c", connect_bssdesc.ssid[i]); /* ours: the print's text is not known */
                    }
                    if (APC_Connect(&connect_bssdesc, wep_buf, connect_option) == 0)
                    {
                        loop_flag = 0;
                        break;
                    }
                    connect_lock = 1;
                }
                break;
            case 10:
                Get_WLLA_SSID_PARAM(&conParam->Ssid, &connect_bssdesc);
                if (APC_Connect(&connect_bssdesc, wep_buf, connect_option) == 0)
                {
                    loop_flag = 0;
                }
                break;
            case 12:
                loop_flag = 0;
                ret_code = 0;
                break;
            case 13:
                connect_retry_count++;
                if (connect_retry_count < 3)
                {
                    if (APC_Connect(&connect_bssdesc, wep_buf, connect_option) == 0)
                    {
                        loop_flag = 0;
                    }
                }
                else
                {
                    loop_flag = 0;
                }
                break;
            case 4:
            case 8:
                break;
            default:
                loop_flag = 0;
                break;
            }
        }

        OS_CancelAlarm(&alarm);
        while (OS_ReceiveMessage(&aoss_mq, &msg, OS_MESSAGE_NOBLOCK) == TRUE)
        {
        }
    }

    if (ret_code == 0)
    {
        link_status = 1;
    }
    else
    {
        link_status = 0;
    }
    Set_WLLA_LINK_STAT(linkStat, &connect_bssdesc, link_status);
    return ret_code;
}

#pragma pop

void AOSSi_Sleep(unsigned long time)
{
    OS_Sleep(time);
}

int AOSSi_ConfigureIp(unsigned long ip, unsigned long netmask, unsigned long gateway)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    CPSMyIp = ip;
    CPSNetMask = netmask;
    CPSGatewayIp = gateway;
    SOCLi_SetMyIPinConfig(ip, netmask, gateway);
    OS_RestoreInterrupts(enabled);
    return 0;
}

int AOSSi_Status(AossProgress stat)
{
    if (progressHandler != NULL)
    {
        progressHandler(stat);
    }
    return 0;
}

void AOSS_SetProgressHandler(void (*callback)(AossProgress))
{
    OSIntrMode enabled = OS_DisableInterrupts();

    progressHandler = callback;
    OS_RestoreInterrupts(enabled);
}
