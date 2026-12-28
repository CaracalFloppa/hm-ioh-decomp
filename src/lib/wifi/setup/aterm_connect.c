/* aterm_connect.c: the AtermStation setup's network side (included by atermset.c): it runs aterm_wireless.c's client
 * from the setup thread (each client event goes through a four-entry ring), scans for an AtermStation that is in its
 * setup mode (the same one lost its encryption since the last scan, or one with the SSID "******" and no encryption
 * is new), joins it and starts the socket layer. */


static void *soAlloc(u32, s32 size);
static void soFree(u32, void *ptr, s32 size);


static void *soAlloc(u32, s32 size)
{
    void *ptr;

    if (size > 0)
    {
        OS_LockMutex(&AllocLock);
        ptr = gAtermAlloc(size);
        OS_UnlockMutex(&AllocLock);
        return ptr;
    }
    return NULL;
}

static void soFree(u32, void *ptr, s32 size)
{
    if (ptr != NULL && size > 0)
    {
        OS_LockMutex(&AllocLock);
        gAtermFree(ptr);
        OS_UnlockMutex(&AllocLock);
    }
}

static void AtermApc_InitEventBuf(void)
{
    int i;
    OSIntrMode enabled = OS_DisableInterrupts();

    event_set_ptr = 0;
    event_get_ptr = 0;
    for (i = 0; i < 4; i++)
    {
        event_buf[i] = 0;
    }
    OS_RestoreInterrupts(enabled);
}

static int AtermApc_GetEvent(void)
{
    OSIntrMode enabled = OS_DisableInterrupts();
    int event;

    if (event_set_ptr == event_get_ptr)
    {
        event = 0;
    }
    else
    {
        event = event_buf[event_get_ptr];
        event_get_ptr++;
        if (event_get_ptr >= 4)
        {
            event_get_ptr = 0;
        }
    }
    OS_RestoreInterrupts(enabled);
    return event;
}

static void AtermApc_callback(int event, void *)
{
    if (event_set_ptr + 1 == event_get_ptr || event_set_ptr == event_get_ptr + 3)
    {
        return;
    }
    event_buf[event_set_ptr] = event;
    event_set_ptr++;
    if (event_set_ptr >= 4)
    {
        event_set_ptr = 0;
    }
}

static void alarmCallback(void *event)
{
    AtermApc_callback((int)event, NULL);
}

static int InitAtermApcNetwork(int maxap)
{
    int loop_flag = TRUE;
    int retv;

    gMaxApList = maxap;
    AtermApc_InitEventBuf();
    clientAllocation = gAtermAlloc(0x24d0 + maxap * 0xd0 + maxap * sizeof(WMBssDesc));
    if (clientAllocation == NULL)
    {
        return -1;
    }
    /* 64-bit round-ups: the compiled code shows the width (the AND is lowered after instruction selection, so retail
     * keeps `ands` with -32 made from 31) */
    apc_work = (u8 *)WCM_ROUNDUP32((u64)clientAllocation);
    ap_list = (WMBssDesc *)WCM_ROUNDUP32((u64)apc_work + (0x2490 + maxap * 0xd0));
    if (APC_Init(AtermApc_callback, apc_work, 0x2490 + maxap * 0xd0) == FALSE)
    {
        return -2;
    }
    do
    {
        int event;

        OS_Sleep(10);
        while ((event = AtermApc_GetEvent()) != 0)
        {
            switch (event)
            {
            case 4:
            case 5:
                break;
            case 6:
                loop_flag = FALSE;
                retv = TRUE;
                break;
            default:
                loop_flag = FALSE;
                retv = -2;
                break;
            }
        }
    } while (loop_flag);
    return retv;
}

static int FreeAtermApcNetwork(void)
{
    int loop_flag = TRUE;

    if (APC_End())
    {
        do
        {
            int event;

            OS_Sleep(10);
            while ((event = AtermApc_GetEvent()) != 0)
            {
                switch (event)
                {
                case 4:
                case 5:
                    break;
                case 20:
                    loop_flag = FALSE;
                    break;
                default:
                    loop_flag = FALSE;
                    break;
                }
            }
        } while (loop_flag);
    }
    if (clientAllocation != NULL)
    {
        gAtermFree(clientAllocation);
        clientAllocation = NULL;
    }
    return TRUE;
}

static int ConnectAP(void)
{
    int loop_flag = TRUE;
    WMBssDesc *wmbssdesc;
    int ret;
    int retv = -2;
    OSAlarm alarm;

    wmbssdesc = &ap_list[gAPId];
    if (wmbssdesc == NULL)
    {
        return 0;
    }
    if (APC_Connect(wmbssdesc, NULL, WCM_OPTION_POWER_ACTIVE) == FALSE)
    {
        return -2;
    }
    OS_CreateAlarm(&alarm);
    OS_SetAlarm(&alarm, OS_MilliSecondsToTicks(8000), alarmCallback, (void *)18);
    do
    {
        if (GetTickCount() >= gAtermApTimeout)
        {
            retv = -3;
            break;
        }
        if (bAtermApCanceled)
        {
            retv = -8;
            break;
        }
        OS_Sleep(10);
        while ((ret = AtermApc_GetEvent()) != 0)
        {
            switch (ret)
            {
            case 4:
            case 5:
            case 18:
            case 19:
                break;
            case 12:
                loop_flag = FALSE;
                retv = TRUE;
                break;
            case 13:
                if (bAtermApCanceled)
                {
                    loop_flag = FALSE;
                    retv = -8;
                }
                else if (APC_Connect(wmbssdesc, NULL, WCM_OPTION_POWER_ACTIVE) == FALSE)
                {
                    return retv;
                }
                break;
            default:
                loop_flag = FALSE;
                break;
            }
        }
    } while (loop_flag);
    OS_CancelAlarm(&alarm);
    while (AtermApc_GetEvent() != 0)
    {
    }
    if (retv > 0)
    {
        bApConnect = TRUE;
        if (SOC_Startup(&AtermSOConfig) < 0)
        {
            retv = -2;
        }
        else
        {
            bSO_Startup = TRUE;
        }
    }
    return retv;
}

static void DisconnectAP(void)
{
    int loop_flag = TRUE;

    if (bApConnect)
    {
        if (APC_Disconnect())
        {
            do
            {
                int event;

                OS_Sleep(10);
                while ((event = AtermApc_GetEvent()) != 0)
                {
                    switch (event)
                    {
                    case 4:
                    case 5:
                        break;
                    case 14:
                        loop_flag = FALSE;
                        break;
                    default:
                        loop_flag = FALSE;
                        break;
                    }
                }
            } while (loop_flag);
        }
        bApConnect = FALSE;
    }
    if (bSO_Startup)
    {
        bSO_Startup = FALSE;
        SOC_Cleanup();
    }
}

static int CheckAccessPoint(BSSID_LIST *pNewList, BSSID_LIST *pOldList, u32 *ApNo)
{
    u32 i, j;
    int flagDetect = FALSE;
    int Result = FALSE;

    WLAN_BSSID *pNewBss;
    WLAN_BSSID *pOldBss;

    pNewBss = pNewList->Bssid;
    pOldBss = pOldList->Bssid;

    for (i = 0; i < pNewList->NumberOfItems; i++)
    {
        char newSSID[34] = { 0 };

        memcpy(newSSID, pNewBss->Ssid.Ssid, 32);
        newSSID[pNewBss->Ssid.SsidLength] = '\0';
        for (j = 0; j < pOldList->NumberOfItems; j++)
        {
            if (pNewBss->Ssid.SsidLength == 0 || pNewBss->Ssid.SsidLength > 32)
            {
                break;
            }
            if (pNewBss->Ssid.SsidLength == 1 && (pNewBss->Ssid.Ssid[0] == '\0' || pNewBss->Ssid.Ssid[0] == ' '))
            {
                break;
            }
            if (memcmp(newSSID, pOldBss->Ssid.Ssid, strlen(newSSID)) == 0
                && memcmp(pNewBss->MacAddress, pOldBss->MacAddress, 6) == 0
                && pNewBss->Privacy != pOldBss->Privacy && pNewBss->Privacy == 0)
            {
                flagDetect = TRUE;
                break;
            }
            pOldBss++;
        }
        if (flagDetect)
        {
            break;
        }
        pNewBss++;
        pOldBss = pOldList->Bssid;
    }
    if (!flagDetect)
    {
        char newSSID[34] = { 0 };
        int flagNew = FALSE;
        int flagOld = FALSE;

        pNewBss = pNewList->Bssid;
        pOldBss = pOldList->Bssid;
        for (i = 0; i < pOldList->NumberOfItems; i++)
        {
            memcpy(newSSID, pOldBss->Ssid.Ssid, 32);
            newSSID[pOldBss->Ssid.SsidLength] = '\0';
            if (memcmp(newSSID, gszStealth, strlen(gszStealth)) == 0 && pOldBss->Privacy == 0)
            {
                flagOld = TRUE;
                break;
            }
            pOldBss++;
        }
        for (i = 0; i < pNewList->NumberOfItems; i++)
        {
            memcpy(newSSID, pNewBss->Ssid.Ssid, 32);
            newSSID[pNewBss->Ssid.SsidLength] = '\0';
            if (strlen(newSSID) == strlen(gszStealth) && memcmp(newSSID, gszStealth, strlen(gszStealth)) == 0
                && pNewBss->Privacy == 0)
            {
                flagNew = TRUE;
                break;
            }
            pNewBss++;
        }
        if (flagNew && !flagOld)
        {
            flagDetect = TRUE;
        }
    }
    if (flagDetect)
    {
        *ApNo = i;
        Result = TRUE;
    }
    return Result;
}

static int ScanAP(void)
{
    int retv = -1;
    int retry;
    int n, i;
    u32 ApNo = 0;
    u32 BssListSize;
    BSSID_LIST *pBssList;
    BSSID_LIST *pOldList = NULL;
    WLAN_BSSID *pBssid;
    char apBSSID[32];
    int loop_flag;
    OSAlarm alarm;
    int ap_count;
    int nfound;
    WMBssDesc *wmbssdesc;

    BssListSize = sizeof(BSSID_LIST) + gMaxApList * sizeof(WLAN_BSSID);
    pBssList = Calloc(1, BssListSize);
    if (pBssList == NULL)
    {
        goto exit;
    }
    pOldList = Calloc(1, BssListSize);
    if (pOldList == NULL)
    {
        goto exit;
    }
    for (retry = 0; retry < 30 && !bAtermApCanceled; retry++)
    {
        if (GetTickCount() >= gAtermApTimeout)
        {
            break;
        }
        if (APC_SearchStart(NULL, NULL, 0, WCM_OPTION_CHANNEL_ALL | WCM_OPTION_SCANTYPE_ACTIVE) == FALSE)
        {
            retv = -2;
            goto exit;
        }
        OS_CreateAlarm(&alarm);
        OS_SetAlarm(&alarm, OS_MilliSecondsToTicks(2000), alarmCallback, (void *)19);
        loop_flag = TRUE;
        nfound = 0;
        while (loop_flag)
        {
            int event;

            OS_Sleep(10);
            if (GetTickCount() >= gAtermApTimeout)
            {
                break;
            }
            if (bAtermApCanceled)
            {
                break;
            }
            while ((event = AtermApc_GetEvent()) != 0)
            {
                switch (event)
                {
                case 19:
                    loop_flag = FALSE;
                    break;
                case 5:
                    ap_count = APC_GetAPList(ap_list, gMaxApList);
                    if (ap_count > nfound)
                    {
                        nfound = ap_count;
                        OS_CancelAlarm(&alarm);
                        OS_SetAlarm(&alarm, OS_MilliSecondsToTicks(2000), alarmCallback, (void *)19);
                    }
                    break;
                case 4:
                case 8:
                case 18:
                    break;
                case 10:
                    loop_flag = FALSE;
                    break;
                case 2:     /* retail's table runs from 0 to 19: the source named more of the client's events here */
                case 9:     /* than the ones with their own code; 2 (a failure) and 9 (the search failed) are ours */
                default:
                    loop_flag = FALSE;
                    break;
                }
            }
        }
        OS_CancelAlarm(&alarm);
        while (AtermApc_GetEvent() != 0)
        {
        }
        if (bAtermApCanceled)
        {
            break;
        }
        i = 0;
        if (nfound >= gMaxApList)
        {
            retv = -6;
            goto exit;
        }
        for (n = 0, wmbssdesc = ap_list; n < nfound; n++, wmbssdesc++)
        {
            memcpy(pBssList->Bssid[i].Ssid.Ssid, wmbssdesc->ssid, 32);
            pBssList->Bssid[i].Ssid.SsidLength = wmbssdesc->ssidLength;
            pBssList->Bssid[i].Ssid.Ssid[wmbssdesc->ssidLength] = '\0';
            pBssList->Bssid[i].Privacy = (wmbssdesc->capaInfo & 0x0010) ? 1 : 0;
            memcpy(pBssList->Bssid[i].MacAddress, wmbssdesc->bssid, 6);
            i++;
        }
        pBssList->NumberOfItems = nfound;
        if (gAtermApState != 1 && CheckAccessPoint(pBssList, pOldList, &ApNo))
        {
            pBssid = &pBssList->Bssid[ApNo];
            gAPId = ApNo;
            strcpy((char *)gAPSSID, (char *)pBssid->Ssid.Ssid);
            memcpy(gAPMac, pBssid->MacAddress, 6);
            PutMac(apBSSID, (char *)gAPMac);
            break;
        }
        memcpy(pOldList, pBssList, BssListSize);
        gAtermApState = 2;
        SendNotify();
    }
    if (retry >= 30 || GetTickCount() > gAtermApTimeout)
    {
        retv = -3;
        goto exit;
    }
    if (bAtermApCanceled)
    {
        retv = -8;
        goto exit;
    }
    retv = TRUE;
exit:
    if (pBssList != NULL)
    {
        Free(pBssList);
    }
    if (pOldList != NULL)
    {
        Free(pOldList);
    }
    return retv;
}
