/* aterm_wireless.c: NEC's access point client for the DS (included by atermset.c): a small state machine over
 * NitroWiFi's WCM that finds access points, connects and disconnects, and reports each step to the caller's
 * callback. (apc.c is a later revision of the same client.) */


static int APCi_MoveIdleState(void);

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
            else if (apci_state == APC_JOINED)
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
    case WCM_NOTIFY_SEARCH_AROUND:
        if (apci_user_callback != NULL)
        {
            apci_user_callback(4, NULL);
        }
        break;
    case WCM_NOTIFY_TERMINATE:
        apci_state = APC_OFF;
        if (apci_user_callback != NULL)
        {
            apci_user_callback(3, NULL);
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
        if (WCM_StartupAsync(apci_IWConfig, APCi_Notify) != WCM_RESULT_ACCEPT)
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

static int APC_GetAPList(WMBssDesc *outAps, int capacity)
{
    int foundCount;
    int i;
    WMBssDesc *found;
    WMBssDesc *dest;

    WCM_LockApList(WCM_APLIST_LOCK);
    foundCount = WCM_CountApList();
    if (foundCount > 0)
    {
        dest = outAps;
        for (i = 0; i < foundCount; i++)
        {
            if (i >= capacity)
            {
                break;
            }
            found = WCM_PointApList((u16)i);
            MI_CpuCopy32(found, dest, sizeof(WMBssDesc));
            dest++;
        }
    }
    WCM_LockApList(WCM_APLIST_UNLOCK);
    return foundCount;
}

static int APC_SearchStart(u8 *bssid, u8 *essid, int essid_len, u32 option)
{
    int i;
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_search_option = option;
    apci_bssid_ptr = apci_bssid_buf;
    if (bssid != NULL)
    {
        for (i = 0; i < 6; i++)
        {
            apci_bssid_buf[i] = *bssid++;
        }
    }
    else
    {
        MI_CpuFill8(apci_bssid_buf, 0xff, 6);
        apci_bssid_ptr = (u8 *)WCM_Bssid_Any;
    }
    apci_essid_ptr = apci_essid_buf;
    if (essid != NULL && essid_len > 0 && essid_len < 32)
    {
        for (i = 0; i < essid_len; i++)
        {
            apci_essid_buf[i] = *essid++;
        }
        for (; i < 32; i++)
        {
            apci_essid_buf[i] = 0;
        }
    }
    else
    {
        MI_CpuFill8(apci_essid_buf, 0xff, 32);
        apci_essid_ptr = (u8 *)WCM_Essid_Any;
    }
    if (apci_state == APC_STANDBY)
    {
        if (WCM_SearchAsync(apci_bssid_buf, apci_essid_ptr, apci_search_option) == WCM_RESULT_ACCEPT)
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

static int APC_Disconnect(void)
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

static int APC_End(void)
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

static int APC_Connect(WMBssDesc *wmbssdesc, u8 *wep_buf, u32 option)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_connect_option = option;
    if (wep_buf != NULL)
    {
        MI_CpuCopy8(wep_buf, apci_Wep, 0x60);
    }
    else
    {
        MI_CpuFill8(apci_Wep, 0, 0x60);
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

static int APC_Init(void (*user_callback)(int, void *), void *workbuffer, int work_size)
{
    OSIntrMode enabled = OS_DisableInterrupts();

    apci_Wep = workbuffer;
    apci_IWConfig = (WCMConfig *)WCM_ROUNDUP4((u32)workbuffer + 0x60);
    apci_IWBuffer = (u8 *)WCM_ROUNDUP32((u32)apci_IWConfig + sizeof(WCMConfig));
    apci_wmbssdesc = (WMBssDesc *)WCM_ROUNDUP32((u32)apci_IWBuffer + WCM_WORK_SIZE);
    apci_IWConfig->pbdbuffer = (void *)WCM_ROUNDUP32((u32)apci_wmbssdesc + sizeof(WMBssDesc));
    apci_IWConfig->nbdbuffer = (u8 *)workbuffer + work_size - (u8 *)apci_IWConfig->pbdbuffer;
    apci_IWConfig->nbdmode = WCM_APLIST_MODE_IGNORE;
    apci_IWConfig->dmano = 3;
    apci_user_callback = user_callback;
    if (apci_state == APC_OFF)
    {
        if (WCM_Init(apci_IWBuffer, WCM_WORK_SIZE) != WCM_RESULT_SUCCESS)
        {
            OS_RestoreInterrupts(enabled);
            return FALSE;
        }
        apci_state = APC_READY;
    }
    if (apci_state == APC_READY)
    {
        if (WCM_StartupAsync(apci_IWConfig, APCi_Notify) != WCM_RESULT_ACCEPT)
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

static ApcState APC_GetState(void)
{
    return apci_state;
}
