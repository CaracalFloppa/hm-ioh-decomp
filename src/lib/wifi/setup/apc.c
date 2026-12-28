/* apc.c: NEC's access point client for the DS, the AOSS link layer's copy (overlay 6): a small state machine
 * over NitroWiFi's WCM that starts the wireless manager, finds access points, connects and disconnects, and
 * reports each step to the caller's callback. Library code, Thumb.
 *
 * It is a later revision of atermset.c's aterm_wireless.c: the work memory is apci_WCMBuffer / apci_WCMConfig, the
 * WEP keys take WM_SIZE_WEPKEY bytes, a search can be ended (APC_SearchEnd), an SSID may use all 32 bytes, and the
 * search-round and terminate notices fall to the default report (1). */
#include <nitro.h>
#include <nitroWiFi.h>
#include "apc.h"

static int APCi_MoveIdleState(void);

static u32 apci_search_option;
static u32 apci_connect_option;
static u8 *apci_bssid_ptr;
static WCMConfig *apci_WCMConfig;
static u8 *apci_Wep;
static u8 *apci_WCMBuffer;
static u8 *apci_essid_ptr;
static ApcState apci_state;
static void (*apci_user_callback)(int, void *);
static WMBssDesc *apci_wmbssdesc;
static u8 apci_bssid_buf[6];
static u8 apci_essid_buf[32];

static void APCi_Notify(WCMNotice *notice)
{
    if (notice == NULL)
    {
        return;
    }
    switch (notice->notify)
    {
    case WCM_NOTIFY_STARTUP:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_ENTERING_STANDBY)
            {
                apci_state = APC_STANDBY;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(6, NULL);
                }
            }
            else if (apci_state == APC_STARTING_SCAN)
            {
                if (WCM_SearchAsync(apci_bssid_ptr, apci_essid_ptr, apci_search_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else if (apci_state == APC_JOINING)
            {
                if (WCM_ConnectAsync(apci_wmbssdesc, apci_Wep, apci_connect_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
        }
        else
        {
            apci_state = APC_READY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(2, NULL);
            }
        }
        break;
    case WCM_NOTIFY_BEGIN_SEARCH:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_STARTING_SCAN)
            {
                apci_state = APC_SCANNING;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(8, NULL);
                }
            }
        }
        else
        {
            apci_state = APC_STANDBY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(9, NULL);
            }
        }
        break;
    case WCM_NOTIFY_CONNECT:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_JOINING)
            {
                apci_state = APC_JOINED;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(12, NULL);
                }
            }
        }
        else
        {
            apci_state = APC_STANDBY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(13, NULL);
            }
        }
        break;
    case WCM_NOTIFY_END_SEARCH:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_ENTERING_STANDBY)
            {
                apci_state = APC_STANDBY;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(10, NULL);
                }
            }
            else if (apci_state == APC_STARTING_SCAN)
            {
                if (WCM_SearchAsync(apci_bssid_ptr, apci_essid_ptr, apci_search_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else if (apci_state == APC_SHUTTING_DOWN)
            {
                if (WCM_CleanupAsync() != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else if (apci_state == APC_JOINING)
            {
                if (WCM_ConnectAsync(apci_wmbssdesc, apci_Wep, apci_connect_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
        }
        else
        {
            apci_state = APC_STANDBY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(11, NULL);
            }
        }
        break;
    case WCM_NOTIFY_DISCONNECT:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_ENTERING_STANDBY)
            {
                apci_state = APC_STANDBY;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(14, NULL);
                }
            }
            else if (apci_state == APC_STARTING_SCAN)
            {
                if (WCM_SearchAsync(apci_bssid_ptr, apci_essid_ptr, apci_search_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else if (apci_state == APC_SHUTTING_DOWN)
            {
                if (WCM_CleanupAsync() != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else if (apci_state == APC_JOINING)
            {
                if (WCM_ConnectAsync(apci_wmbssdesc, apci_Wep, apci_connect_option) != WCM_RESULT_ACCEPT)
                {
                    apci_state = APC_STANDBY;
                    if (apci_user_callback != NULL)
                    {
                        apci_user_callback(2, NULL);
                    }
                }
            }
            else
            {
                apci_state = APC_STANDBY;
            }
        }
        else
        {
            apci_state = APC_STANDBY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(15, NULL);
            }
        }
        break;
    case WCM_NOTIFY_CLEANUP:
        if (notice->result == WCM_RESULT_SUCCESS)
        {
            if (apci_state == APC_SHUTTING_DOWN)
            {
                WCM_Finish();
                apci_state = APC_OFF;
                if (apci_user_callback != NULL)
                {
                    apci_user_callback(20, NULL);
                }
            }
        }
        else
        {
            apci_state = APC_STANDBY;
            if (apci_user_callback != NULL)
            {
                apci_user_callback(2, NULL);
            }
        }
        break;
    case WCM_NOTIFY_FOUND_AP:
        if (apci_state == APC_SCANNING)
        {
            if (apci_user_callback != NULL)
            {
                apci_user_callback(5, NULL);
            }
        }
        break;
    default:
        if (apci_user_callback != NULL)
        {
            apci_user_callback(1, NULL);
        }
        break;
    }
}

static int APCi_MoveIdleState(void)
{
    switch (apci_state)
    {
    case APC_SCANNING:
        if (WCM_SearchAsync(NULL, NULL, 0) != WCM_RESULT_ACCEPT)
        {
            return FALSE;
        }
        break;
    case APC_JOINED:
        if (WCM_DisconnectAsync() != WCM_RESULT_ACCEPT)
        {
            return FALSE;
        }
        break;
    case APC_READY:
        if (WCM_StartupAsync(apci_WCMConfig, APCi_Notify) != WCM_RESULT_ACCEPT)
        {
            return FALSE;
        }
        break;
    case APC_OFF:
    case APC_SHUTTING_DOWN:
    case APC_STANDBY:
    case APC_ENTERING_STANDBY:
    case APC_STARTING_SCAN:
    case APC_JOINING:
    default:
        return FALSE;
    }
    return TRUE;
}

int APC_GetAPList(WMBssDesc *WMBssdescBuf, int list_max)
{
    int ap_count;
    int ap_index;
    WMBssDesc *wmbssdesc;
    WMBssDesc *dest;

    WCM_LockApList(WCM_APLIST_LOCK);
    ap_count = WCM_CountApList();
    if (ap_count > 0)
    {
        dest = WMBssdescBuf;
        for (ap_index = 0; ap_index < ap_count; ap_index++)
        {
            if (ap_index >= list_max)
            {
                break;
            }
            wmbssdesc = WCM_PointApList((u16)ap_index);
            MI_CpuCopy32(wmbssdesc, dest, sizeof(WMBssDesc));
            dest++;
        }
    }
    WCM_LockApList(WCM_APLIST_UNLOCK);
    return ap_count;
}

int APC_SearchStart(u8 *bssid, u8 *essid, int essid_len, u32 option)
{
    int i;
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_search_option = option;
    if (bssid != NULL)
    {
        for (i = 0; i < 6; i++)
        {
            apci_bssid_buf[i] = *bssid++;
        }
        apci_bssid_ptr = apci_bssid_buf;
    }
    else
    {
        MI_CpuFill8(apci_bssid_buf, 0xff, 6);
        apci_bssid_ptr = (u8 *)WCM_Bssid_Any;
    }
    if (essid != NULL && essid_len > 0 && essid_len <= 32)
    {
        for (i = 0; i < essid_len; i++)
        {
            apci_essid_buf[i] = *essid++;
        }
        for (; i < 32; i++)
        {
            apci_essid_buf[i] = 0;
        }
        apci_essid_ptr = apci_essid_buf;
    }
    else
    {
        MI_CpuFill8(apci_essid_buf, 0xff, 32);
        apci_essid_ptr = (u8 *)WCM_Essid_Any;
    }
    if (apci_state == APC_STANDBY)
    {
        if (WCM_SearchAsync(apci_bssid_ptr, apci_essid_ptr, apci_search_option) == WCM_RESULT_ACCEPT)
        {
            apci_state = APC_STARTING_SCAN;
            OS_RestoreInterrupts(enabled);
            return TRUE;
        }
    }
    else if (APCi_MoveIdleState() == TRUE)
    {
        apci_state = APC_STARTING_SCAN;
        OS_RestoreInterrupts(enabled);
        return TRUE;
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}

int APC_SearchEnd(void)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    if (apci_state == APC_SCANNING)
    {
        if (WCM_SearchAsync(NULL, NULL, 0) == WCM_RESULT_ACCEPT)
        {
            apci_state = APC_ENTERING_STANDBY;
            OS_RestoreInterrupts(enabled);
            return TRUE;
        }
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}

int APC_Disconnect(void)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    if (apci_state == APC_JOINED)
    {
        if (WCM_DisconnectAsync() == WCM_RESULT_ACCEPT)
        {
            apci_state = APC_ENTERING_STANDBY;
            OS_RestoreInterrupts(enabled);
            return TRUE;
        }
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}

int APC_End(void)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    if (apci_state == APC_STANDBY)
    {
        if (WCM_CleanupAsync() != WCM_RESULT_ACCEPT)
        {
            OS_RestoreInterrupts(enabled);
            return FALSE;
        }
        apci_state = APC_SHUTTING_DOWN;
        OS_RestoreInterrupts(enabled);
        return TRUE;
    }
    if (APCi_MoveIdleState() == TRUE)
    {
        apci_state = APC_SHUTTING_DOWN;
        OS_RestoreInterrupts(enabled);
        return TRUE;
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}

int APC_Connect(WMBssDesc *wmbssdesc, u8 *wep_buf, u32 option)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_connect_option = option;
    if (wep_buf != NULL)
    {
        MI_CpuCopy8(wep_buf, apci_Wep, WM_SIZE_WEPKEY);
    }
    else
    {
        MI_CpuFill8(apci_Wep, 0, WM_SIZE_WEPKEY);
    }
    MI_CpuCopy32(wmbssdesc, apci_wmbssdesc, sizeof(WMBssDesc));
    if (APCi_MoveIdleState() == TRUE)
    {
        apci_state = APC_JOINING;
        OS_RestoreInterrupts(enabled);
        return TRUE;
    }
    if (apci_state == APC_STANDBY)
    {
        if (WCM_ConnectAsync(apci_wmbssdesc, apci_Wep, apci_connect_option) == WCM_RESULT_ACCEPT)
        {
            apci_state = APC_JOINING;
            OS_RestoreInterrupts(enabled);
            return TRUE;
        }
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}

int APC_Init(void (*user_callback)(int, void *), void *workbuffer, int work_size)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_Wep = workbuffer;
    apci_WCMConfig = (WCMConfig *)WCM_ROUNDUP4((u32)workbuffer + WM_SIZE_WEPKEY);
    apci_WCMBuffer = (u8 *)WCM_ROUNDUP32((u32)apci_WCMConfig + sizeof(WCMConfig));
    apci_wmbssdesc = (WMBssDesc *)WCM_ROUNDUP32((u32)apci_WCMBuffer + WCM_WORK_SIZE);
    apci_WCMConfig->pbdbuffer = (void *)WCM_ROUNDUP32((u32)apci_wmbssdesc + sizeof(WMBssDesc));
    apci_WCMConfig->nbdbuffer = (u8 *)workbuffer + work_size - (u8 *)apci_WCMConfig->pbdbuffer;
    apci_WCMConfig->nbdmode = WCM_APLIST_MODE_IGNORE;
    apci_WCMConfig->dmano = 3;
    apci_user_callback = user_callback;
    if (apci_state == APC_OFF)
    {
        if (WCM_Init(apci_WCMBuffer, WCM_WORK_SIZE) != WCM_RESULT_SUCCESS)
        {
            OS_RestoreInterrupts(enabled);
            return FALSE;
        }
        apci_state = APC_READY;
    }
    if (apci_state == APC_READY)
    {
        if (WCM_StartupAsync(apci_WCMConfig, APCi_Notify) != WCM_RESULT_ACCEPT)
        {
            OS_RestoreInterrupts(enabled);
            return FALSE;
        }
        apci_state = APC_ENTERING_STANDBY;
        OS_RestoreInterrupts(enabled);
        return TRUE;
    }
    OS_RestoreInterrupts(enabled);
    return FALSE;
}
