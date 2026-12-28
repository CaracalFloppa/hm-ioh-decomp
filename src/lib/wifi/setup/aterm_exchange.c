/* aterm_exchange.c: the AtermStation setup exchange (included by atermset.c). Once aterm_connect.c has joined the
 * access point in its setup mode, the DS answers its broadcast search (frame 1, answered with frame 2: version 1.1
 * and the encryption kinds the DS takes), receives the 8-byte key seed (frame 3, sealed with a key made from both
 * MAC addresses), sends back half of the MD5 of the time it got it (frame 4), receives the wireless profile
 * (frame 5, sealed with the seed and that half) and confirms it (frame 6). */


/* The UDP port of the exchange, in network byte order. */
#define AUTOCONFIG_PORT SOC_HtoNs(0xe601)


static int SendFrameViaInterface(int sock, SOCSockAddrIn *target, u8 *, u8 *lpdata, int cbdata)
{
    int ret = SOC_SendTo(sock, lpdata, cbdata, 0, target);

    if (ret < 0)
    {
        ret = -4;
    }
    return ret;
}

static int SendBroadcast(int sock, u8 *lpb, int size)
{
    int retv;
    SOCSockAddrIn target;
    u8 ipaddr[4];

    target.len = sizeof(SOCSockAddrIn);
    target.family = SOC_AF_INET;
    target.addr.addr = SOC_INADDR_BROADCAST;
    target.port = AUTOCONFIG_PORT;
    SOC_GetAddr(NULL, ipaddr);
    retv = SendFrameViaInterface(sock, &target, ipaddr, lpb, size);
    return retv;
}

static int SendFrame(int sock, SOCSockAddrIn *, u8 *lpb, int size)
{
    return SendBroadcast(sock, lpb, size);
}

static u8 *GetFrameData(u8 *lpframe, int *pid, int *psize)
{
    FRAMEHEADER *pfh = (FRAMEHEADER *)lpframe;
    u16 *psum;
    u32 dwsum = 0;
    u8 *lps;

    *pid = SOC_NtoHs(pfh->FrameID);
    *psize = SOC_NtoHs(pfh->DataLength);
    psum = (u16 *)(lpframe + sizeof(FRAMEHEADER) + *psize);
    for (lps = lpframe; lps < (u8 *)psum; lps++)
    {
        dwsum += *lps;
    }
    if ((u16)dwsum != SOC_NtoHs(*psum))
    {
        return NULL;
    }
    return lpframe + sizeof(FRAMEHEADER);
}

static u8 *GetElementData(u8 **lplpb, u8 *lplimit, int *pid, int *psize)
{
    u8 *lpb = *lplpb;
    ELEMENTINFO *pele;

    if (lpb >= lplimit)
    {
        return NULL;
    }
    pele = (ELEMENTINFO *)lpb;
    *pid = SOC_NtoHs(pele->ElementID);
    *psize = SOC_NtoHs(pele->ElementLength);
    lpb += sizeof(ELEMENTINFO);
    *lplpb = lpb + (((*psize + sizeof(ELEMENTINFO) + 7) & ~7) - sizeof(ELEMENTINFO));
    return lpb;
}

static u8 *GetFirstElement(u8 *lpelement, int *pid, int *psize)
{
    u8 *lpb = lpelement + sizeof(ELEMENTHEADER);

    return GetElementData(&lpb, lpb + SOC_NtoHs(((ELEMENTHEADER *)lpelement)->FullLength), pid, psize);
}

static int SetFrameData(u8 *lpframe, int id, u8 *pbody, int size, u8 *lpkey)
{
    FRAMEHEADER *pfh = (FRAMEHEADER *)lpframe;
    ELEMENTHEADER *peh = (ELEMENTHEADER *)pbody;
    u8 *lpb = lpframe;
    u8 *lps;
    u16 *psum;
    u32 dwsum = 0;

    memset(peh, 0, sizeof(ELEMENTHEADER));
    peh->FullLength = SOC_HtoNs(size - sizeof(ELEMENTHEADER));
    if (lpkey != NULL)
    {
        keywrap_encrypt((char *)lpb + sizeof(FRAMEHEADER), (char *)pbody, size, (char *)lpkey, 16);
        size += 8;
    }
    else
    {
        memcpy(lpb + sizeof(FRAMEHEADER), pbody, size);
    }
    memset(pfh, 0, sizeof(FRAMEHEADER));
    pfh->FrameID = SOC_HtoNs(id);
    pfh->DataLength = SOC_HtoNs(size);
    lpb += sizeof(FRAMEHEADER);
    lpb += size;
    for (lps = lpframe; lps < lpb; lps++)
    {
        dwsum += *lps;
    }
    psum = (u16 *)lpb;
    *psum = SOC_HtoNs(dwsum);
    return (u8 *)(psum + 1) - lpframe;
}

static u8 *SetElementData(u8 *lpb, int eid, u8 *pele, int esize)
{
    ELEMENTINFO *pei = (ELEMENTINFO *)lpb;
    int size;

    memset(pei, 0, sizeof(ELEMENTINFO));
    pei->ElementID = SOC_HtoNs(eid);
    size = ((esize + sizeof(ELEMENTINFO) + 7) & ~7) - sizeof(ELEMENTINFO);
    pei->ElementLength = SOC_HtoNs(esize);
    lpb = (u8 *)(pei + 1);
    memset(lpb, 0, size);
    memcpy(lpb, pele, esize);
    return lpb + size;
}

static int SetSingleElement(u8 *lpbuff, int eid, u8 *pele, int esize)
{
    ELEMENTHEADER *peh = (ELEMENTHEADER *)lpbuff;
    u8 *lpb;

    memset(peh, 0, sizeof(ELEMENTHEADER));
    lpb = SetElementData(lpbuff + sizeof(ELEMENTHEADER), eid, pele, esize);
    peh->FullLength = lpb - lpbuff - sizeof(ELEMENTHEADER);
    return lpb - lpbuff;
}

static int IsSearchCommand(u8 *lpframe, int *pdual)
{
    int id, size, eid, esize;
    u8 *lpb = GetFrameData(lpframe, &id, &size);
    u8 *lplimit;
    int iMajor = 0, iMinor = 0, iSP = 0;

    if (lpb == NULL)
    {
        return FALSE;
    }
    if (id != 1)
    {
        return FALSE;
    }
    lplimit = lpb + size;
    lpb += sizeof(ELEMENTHEADER);
    while ((lpframe = GetElementData(&lpb, lplimit, &eid, &esize)) != NULL)
    {
        switch (eid)
        {
        case 1:
            iMajor = SOC_NtoHs(*(u16 *)lpframe);
            break;
        case 2:
            iMinor = SOC_NtoHs(*(u16 *)lpframe);
            break;
        case 5:
            iSP = SOC_NtoHs(*(u16 *)lpframe);
            break;
        }
    }
    if (iMajor != 1 || iMinor != 1)
    {
        return FALSE;
    }
    if (iSP >= 1)
    {
        *pdual = TRUE;
    }
    else
    {
        *pdual = FALSE;
    }
    return TRUE;
}

static int GetCommandElement(u8 *lpframe, int cmdid, u8 *lpelement, u8 *lpkey)
{
    int id, size;
    u8 *lpb;

    lpb = GetFrameData(lpframe, &id, &size);
    if (lpb == NULL)
    {
        return 0;
    }
    if (id != cmdid)
    {
        return 0;
    }
    if (lpkey != NULL)
    {
        keywrap_decrypt((char *)lpelement, (char *)lpb, size, (char *)lpkey, 16);
        size -= 8;
    }
    else
    {
        memcpy(lpelement, lpb, size);
    }
    return size;
}

static int SetSearchRes(u8 *lpframe)
{
    u8 *lpb;
    u16 wd = SOC_HtoNs(1);
    u8 SupportEnc[7] = { 6, 0, 1, 2, 3, 4, 5 };

    lpb = SetElementData(lpElementData, 1, (u8 *)&wd, sizeof(wd));
    lpb = SetElementData(lpb, 2, (u8 *)&wd, sizeof(wd));
    if (bDualCfg)
    {
        lpb = SetElementData(lpb, 5, (u8 *)&wd, sizeof(wd));
    }
    lpb = SetElementData(lpb, 3, SupportEnc, sizeof(SupportEnc));
    if (bDualCfg)
    {
        lpb = SetElementData(lpb, 4, btAdapterMAC, sizeof(btAdapterMAC));
    }
    return SetFrameData(lpframe, 2, ElementData, lpb - lpElementData + sizeof(ELEMENTHEADER), NULL);
}

static int GetAdapterMac(u8 *macAddress)
{
    SOC_GetMacAddr(NULL, macAddress);
    return TRUE;
}

static int GetMacEncKey(u8 *lpkey, SOCSockAddrIn *)
{
    u8 ap_mac[6];
    u8 sta_mac[6];
    int ret;

    memcpy(lpkey + 12, "WARP", 4);
    memcpy(ap_mac, gAPMac, 6);
    ap_mac[0] &= 0xfd;
    GetAdapterMac(sta_mac);
    memcpy(btAdapterMAC, sta_mac, 6);
    ret = memcmp(ap_mac, sta_mac, 6);
    if (ret <= 0)
    {
        memcpy(lpkey, sta_mac, 6);
        memcpy(lpkey + 6, ap_mac, 6);
    }
    else
    {
        memcpy(lpkey, ap_mac, 6);
        memcpy(lpkey + 6, sta_mac, 6);
    }
    if (bDebug)
    {
        char strmac[32];
        char strap[32];

        PutMac(strmac, (char *)sta_mac);
        PutMac(strap, (char *)ap_mac);
    }
    return TRUE;
}

static int GetWLanSetElement(u8 *lpelement)
{
    u8 *lpb = lpelement + sizeof(ELEMENTHEADER);
    u8 *lpe, *elementsEnd;
    int eid, esize, i;
    int retv = FALSE;

    elementsEnd = lpb + SOC_NtoHs(((ELEMENTHEADER *)lpelement)->FullLength);
    while ((lpe = GetElementData(&lpb, elementsEnd, &eid, &esize)) != NULL)
    {
        switch (eid)
        {
        case 0x201:
            memset(AutoProfile.Ssid, 0, sizeof(AutoProfile.Ssid));
            memcpy(AutoProfile.Ssid, lpe, esize);
            retv = TRUE;
            break;
        case 0x202:
            AutoProfile.EncryptData.EncryptMode = SOC_NtoHs(*(u16 *)lpe);
            break;
        case 0x203:
        {
            u16 keyType = SOC_NtoHs(*(u16 *)lpe);

            for (i = 0; i < 4; i++)
            {
                AutoProfile.EncryptData.SharedKey[i].KeyType = keyType;
            }
            break;
        }
        case 0x204:
        {
            u16 keyLength = SOC_NtoHs(*(u16 *)lpe);

            for (i = 0; i < 4; i++)
            {
                AutoProfile.EncryptData.SharedKey[i].KeyLength = keyLength;
            }
            break;
        }
        case 0x205:
            AutoProfile.EncryptData.KeyIndex = SOC_NtoHs(*(u16 *)lpe);
            break;
        case 0x206:
        case 0x207:
        case 0x208:
        case 0x209:
            memset(AutoProfile.EncryptData.SharedKey[eid - 0x206].KeyData, 0, 32);
            if (AutoProfile.EncryptData.SharedKey[0].KeyType == 1)
            {
                char *lpw = AutoProfile.EncryptData.SharedKey[eid - 0x206].KeyData;

                for (i = 0; i < esize; i++)
                {
                    lpw += PutHex(lpw, *lpe++);
                }
            }
            else
            {
                memcpy(AutoProfile.EncryptData.SharedKey[eid - 0x206].KeyData, lpe, esize);
            }
            break;
        case 0x20a:
            memset(AutoProfile.EncryptData.Passphrase, 0, sizeof(AutoProfile.EncryptData.Passphrase));
            memcpy(AutoProfile.EncryptData.Passphrase, lpe, esize);
            break;
        }
    }
    return retv;
}

static int AsciiToHex(u8 *byDest, char *szStr, int nLen)
{
    int ch, b = 0, i;

    for (i = 0; i < nLen; i++)
    {
        ch = szStr[i];
        switch (ch)
        {
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            b += ch - '0';
            break;
        case 'a':
        case 'b':
        case 'c':
        case 'd':
        case 'e':
        case 'f':
            b += ch - 'a' + 10;
            break;
        case 'A':
        case 'B':
        case 'C':
        case 'D':
        case 'E':
        case 'F':
            b += ch - 'A' + 10;
            break;
        default:
            return FALSE;
        }
        if (i % 2 == 0)
        {
            b <<= 4;
        }
        else
        {
            byDest[i / 2] = b;
            b = 0;
        }
    }
    return TRUE;
}

static int StoreNetParam(void)
{
    int ret = TRUE;
    char *lpwep;
    int defkey;
    int i;

    strcpy(gAtermApConfigParam.ssid, AutoProfile.Ssid);
    switch (AutoProfile.EncryptData.EncryptMode)
    {
    case 0:
        gAtermApConfigParam.auth_mode = 0;
        break;
    case 1:
        defkey = AutoProfile.EncryptData.KeyIndex;
        if (defkey == 0)
        {
            ret = -7;
            break;
        }
        gAtermApConfigParam.wepkeyid = defkey;
        for (i = 0; i < 4; i++)
        {
            char szwep[36];

            memcpy(szwep, AutoProfile.EncryptData.SharedKey[i].KeyData, 32);
            szwep[32] = '\0';
            lpwep = szwep;
            switch (strlen(lpwep))
            {
            case 5:
                gAtermApConfigParam.auth_mode = 1;
                memcpy(gAtermApConfigParam.wepkey[i], lpwep, 5);
                break;
            case 10:
                gAtermApConfigParam.auth_mode = 1;
                AsciiToHex((u8 *)gAtermApConfigParam.wepkey[i], lpwep, 10);
                break;
            case 13:
                gAtermApConfigParam.auth_mode = 2;
                memcpy(gAtermApConfigParam.wepkey[i], lpwep, 13);
                break;
            case 26:
                gAtermApConfigParam.auth_mode = 2;
                AsciiToHex((u8 *)gAtermApConfigParam.wepkey[i], lpwep, 26);
                break;
            case 16:
                gAtermApConfigParam.auth_mode = 3;
                memcpy(gAtermApConfigParam.wepkey[i], lpwep, 16);
                break;
            case 32:
                gAtermApConfigParam.auth_mode = 3;
                AsciiToHex((u8 *)gAtermApConfigParam.wepkey[i], lpwep, 32);
                break;
            case 0:
                break;
            default:
                ret = -7;
                break;
            }
        }
        break;
    case 2:
        gAtermApConfigParam.auth_mode = 4;
        memcpy(gAtermApConfigParam.wpakey, AutoProfile.EncryptData.Passphrase, 64);
        break;
    case 3:
        gAtermApConfigParam.auth_mode = 5;
        memcpy(gAtermApConfigParam.wpakey, AutoProfile.EncryptData.Passphrase, 64);
        break;
    default:
        ret = -7;
        break;
    }
    return ret;
}

static int AutoConfigThreadEx(void)
{
    int sock = 0;
    int ret = -5;
    SOCSockAddrIn server;
    SOCSockAddrIn target;
    int n;
    u32 dwSendTick = 0;
    u8 *lpe;
    int eid, esize;
    int iretry = 0;
    BOOL bfinish = FALSE;

    AutoPhase = ATERM_PHASE_FIND_AP;
    while (!bfinish && !bAtermApCanceled)
    {
        OS_Sleep(500);
        switch (AutoPhase)
        {
        case ATERM_PHASE_START:
            break;
        case ATERM_PHASE_FIND_AP:
            ret = ScanAP();
            if (ret != TRUE)
            {
                bfinish = TRUE;
                break;
            }
            gAtermApState = 3;
            SendNotify();
            AutoPhase = ATERM_PHASE_JOIN_AP;
            break;
        case ATERM_PHASE_JOIN_AP:
            ret = ConnectAP();
            if (ret != TRUE)
            {
                bfinish = TRUE;
                break;
            }
            AutoPhase = ATERM_PHASE_OPEN_SOCKET;
            break;
        case ATERM_PHASE_OPEN_SOCKET:
            sock = SOC_Socket(SOC_PF_INET, SOC_SOCK_DGRAM, 0);
            if (sock < 0)
            {
                ret = -2;
                bfinish = TRUE;
                break;
            }
            memset(&server, 0, sizeof(server));
            server.len = sizeof(SOCSockAddrIn);
            server.family = SOC_AF_INET;
            server.port = AUTOCONFIG_PORT;
            server.addr.addr = SOC_INADDR_ANY;
            ret = SOC_Bind(sock, &server);
            if (ret < 0)
            {
                ret = -2;
                bfinish = TRUE;
                break;
            }
            AutoPhase = ATERM_PHASE_AWAIT_SEARCH;
            break;
        case ATERM_PHASE_AWAIT_SEARCH:
            if (GetTickCount() >= gAtermApTimeout)
            {
                SOC_Close(sock);
                ret = -3;
                bfinish = TRUE;
                break;
            }
            target.len = sizeof(SOCSockAddrIn);
            GetMacEncKey(aMacEncKey, &target);
            n = SOC_RecvFrom(sock, FrameData, sizeof(FrameData), SOC_MSG_DONTWAIT, &target);
            if (n > 0 && IsSearchCommand(FrameData, &bDualCfg))
            {
                gAtermApTimeout = GetTickCount() + 30000;
                AutoPhase = ATERM_PHASE_ANSWER_SEARCH;
                gAtermApState = 4;
                SendNotify();
            }
            break;
        case ATERM_PHASE_ANSWER_SEARCH:
            cbFrameData = SetSearchRes(FrameData);
            SendFrame(sock, &target, FrameData, cbFrameData);
            dwSendTick = GetTickCount();
            AutoPhase = ATERM_PHASE_AWAIT_KEY_SEED;
            break;
        case ATERM_PHASE_AWAIT_KEY_SEED:
            if (GetTickCount() >= gAtermApTimeout)
            {
                SOC_Close(sock);
                ret = -4;
                bfinish = TRUE;
                break;
            }
            n = SOC_RecvFrom(sock, FrameData, sizeof(FrameData), SOC_MSG_DONTWAIT, &target);
            if (n > 0 && GetCommandElement(FrameData, 3, ElementData, aMacEncKey))
            {
                lpe = GetFirstElement(ElementData, &eid, &esize);
                if (eid == 0x101)
                {
                    u32 dw = GetTickCount();

                    memcpy(aKeySource, lpe, 8);
                    MD5Encode(aKeySource + 8, (u8 *)&dw, sizeof(dw));
                    iretry = 0;
                    AutoPhase = ATERM_PHASE_CONFIRM_KEY_SEED;
                    gAtermApState = 5;
                    gAtermApTimeout = 0xffffffff;
                    SendNotify();
                }
                else if (bDebug)
                {
                    OS_TPrintf("unexpected element %d\n", eid); /* ours: the print's text is not known */
                }
                break;
            }
            if (GetTickCount() >= dwSendTick + 1000)
            {
                AutoPhase = ATERM_PHASE_ANSWER_SEARCH;
            }
            break;
        case ATERM_PHASE_CONFIRM_KEY_SEED:
            cbElementData = SetSingleElement(ElementData, 0x102, aKeySource + 8, 8);
            cbFrameData = SetFrameData(FrameData, 4, ElementData, cbElementData, aMacEncKey);
            SendFrame(sock, &target, FrameData, cbFrameData);
            dwSendTick = GetTickCount();
            memset(&AutoProfile, 0, sizeof(AutoProfile));
            AutoPhase = ATERM_PHASE_AWAIT_PROFILE;
            break;
        case ATERM_PHASE_AWAIT_PROFILE:
            n = SOC_RecvFrom(sock, FrameData, sizeof(FrameData), SOC_MSG_DONTWAIT, &target);
            if (n > 0 && (cbElementData = GetCommandElement(FrameData, 5, ElementData, aKeySource)) != 0
                && GetWLanSetElement(ElementData))
            {
                if (AutoProfile.Ssid[0] != '\0')
                {
                    btAutoResult = 1;
                }
                else
                {
                    btAutoResult = 0;
                }
                iretry = 0;
                AutoPhase = ATERM_PHASE_CONFIRM_PROFILE;
                break;
            }
            if (GetTickCount() >= dwSendTick + 1000)
            {
                if (++iretry >= 10)
                {
                    SOC_Close(sock);
                    ret = -2;
                    bfinish = TRUE;
                }
                else
                {
                    AutoPhase = ATERM_PHASE_CONFIRM_KEY_SEED;
                }
            }
            break;
        case ATERM_PHASE_CONFIRM_PROFILE:
            cbElementData = SetSingleElement(ElementData, 0x301, &btAutoResult, 1);
            cbFrameData = SetFrameData(FrameData, 6, ElementData, cbElementData, aKeySource);
            {
                ApcState state = APC_GetState();

                if (state != APC_JOINED)
                {
                    dwSendTick = GetTickCount() + 1000;
                    AutoPhase = ATERM_PHASE_DONE;
                    iretry = 10;
                }
                else
                {
                    SendFrame(sock, &target, FrameData, cbFrameData);
                    dwSendTick = GetTickCount();
                    AutoPhase = ATERM_PHASE_DONE;
                }
            }
            break;
        case ATERM_PHASE_DONE:
            if (GetTickCount() >= dwSendTick + 1000)
            {
                if (++iretry >= 10)
                {
                    bfinish = TRUE;
                    ret = StoreNetParam();
                }
                else
                {
                    AutoPhase = ATERM_PHASE_CONFIRM_PROFILE;
                }
            }
            break;
        }
    }
    if (sock != 0)
    {
        SOC_Close(sock);
    }
    if (bAtermApCanceled)
    {
        ret = -8;
    }
    return ret;
}

static void AutoConfigThread(void *arg)
{
    int ret = AutoConfigThreadEx();

    gAtermApResult = ret;
    DisconnectAP();
    if (ret == TRUE)
    {
        gAtermApState = 6;
    }
    else
    {
        gAtermApState = 7;
    }
    gAtermApTimeout = 0xffffffff;
    SendNotify();
}
