/* aoss_response.c: the AOSS client's replies (included by aoss.c): the access point's answer to each request is
 * checked (protocol version, fragment, the scrambled sequence ID), decrypted, and parsed: the product data
 * (InitRes), the security data for every kind the access point sends (SecureRes) and the restart's result. */

static int AstsSetInitRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID);
static int AstsSetSecureRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID);
static int AstsRestartRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID);
static int DecodePacket(unsigned char *tpkt);
static int CheckSeqID(unsigned short CMD, unsigned char *RecvSeqID);
static int CheckRecvSeqID(char *SendSeqID, unsigned char *RecvSeqID);
static int GetProductInfo(char *ProductData, PRODUCT_INFO_AOSS *ProductInfo);
static unsigned long aoss_get_bin(void *ptr, int num);
static int GetWEPData(tagASTSpktWEP40 *pWEP, ASTS_DATA_WEP *Info);
static int GetWPAData(tagASTSpktTKIP *pWPA, ASTS_DATA_TKIP *Info);
static int GetBssidData(tagASTSpktBssid *pBssid, char *BSSID);
static int GetSecurityData(int Mode, unsigned char *pData, int Length, ASTS_DATA_INFO *SecurityInfo,
                           PRODUCT_INFO_AOSS *Info);
static int GetSecurityType(unsigned short cipherBits);

static int RecvMessage(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *SendSeqID, int)
{
    tagASTSpktHeader *hdr;
    int ret;

    hdr = (tagASTSpktHeader *)recv_info->packet;
    if (AOSS_Ntohs(hdr->PktVersion) < 1)
    {
        (*Retry)++;
        return Mode;
    }
    if (hdr->Fragment != 0x11)
    {
        (*Retry)++;
        return Mode;
    }
    ret = DecodePacket(recv_info->packet);
    if (ret > 0)
    {
        (*Retry)++;
        return Mode;
    }
    switch (AOSS_Ntohs(hdr->cmd))
    {
    case 0x1010:
        Mode = AstsSetInitRes(Mode, recv_info, Retry, SendSeqID);
        break;
    case 0x2010:
        Mode = AstsSetSecureRes(Mode, recv_info, Retry, SendSeqID);
        break;
    case 0x3010:
        Mode = AstsRestartRes(Mode, recv_info, Retry, SendSeqID);
        break;
    }
    return Mode;
}

static int AstsSetInitRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID)
{
    tagASTSpktHeader *ptr;
    tagASTSpktInitRes *plv;
    int ret;

    if (Mode != 0)
    {
        (*Retry)++;
        return Mode;
    }
    ptr = (tagASTSpktHeader *)recv_info->packet;
    plv = (tagASTSpktInitRes *)(recv_info->packet + sizeof(tagASTSpktHeader));
    if (CheckRecvSeqID(pSeqID[0].SendSeqID, ptr->SeqID) < 0)
    {
        (*Retry)++;
        return Mode;
    }
    if (AOSS_Ntohs(plv->info.length) == 0)
    {
        (*Retry)++;
        return Mode;
    }
    if (plv->info.SubAttrNo == 7)
    {
        unsigned long *Ret = (unsigned long *)plv->ProductData;

        if (AOSS_Ntohl(*Ret) == -2)
        {
            aoss_set_error(20);
        }
        else if (AOSS_Ntohl(*Ret) == -3)
        {
            aoss_set_error(21);
        }
        else
        {
            aoss_set_error(24);
        }
        return -1;
    }
    if (plv->info.SubAttrNo != 1)
    {
        (*Retry)++;
        return Mode;
    }
    ret = GetProductInfo((char *)plv->ProductData, &ApDescription);
    if (ret < 0)
    {
        if (ret == -2)
        {
            aoss_set_error(22);
            return -1;
        }
        (*Retry)++;
        return Mode;
    }
    SecurityType = GetSecurityType(AOSS_Ntohs(ptr->CryptType));
    *Retry = 0;
    return 1;
}

static int AstsSetSecureRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID)
{
    tagASTSpktHeader *ptr;
    unsigned char *pData;
    tagASTSpktResult *temp;

    if (Mode != 1)
    {
        (*Retry)++;
        return Mode;
    }
    ptr = (tagASTSpktHeader *)recv_info->packet;
    pData = recv_info->packet + sizeof(tagASTSpktHeader);
    if (CheckRecvSeqID(pSeqID[1].SendSeqID, ptr->SeqID) < 0)
    {
        (*Retry)++;
        return Mode;
    }
    temp = (tagASTSpktResult *)pData;
    if (AOSS_Ntohs(temp->hdr.length) == 0)
    {
        (*Retry)++;
        return Mode;
    }
    if (temp->hdr.SubAttrNo == 7)
    {
        if (AOSS_Ntohl(temp->Result) == -2)
        {
            aoss_set_error(20);
        }
        else if (AOSS_Ntohl(temp->Result) == -3)
        {
            aoss_set_error(21);
        }
        else
        {
            aoss_set_error(24);
        }
        return -1;
    }
    AOSS_Memset(SecurityInfo, 0, sizeof(SecurityInfo));
    if (GetSecurityData(0, pData, AOSS_Ntohs(ptr->size), SecurityInfo, &ApDescription) < 0)
    {
        (*Retry)++;
        return Mode;
    }
    if ((gData.aLevel & gData.sLevel) == 0)
    {
        return Mode;
    }
    *Retry = 0;
    return 2;
}

static int AstsRestartRes(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *pSeqID)
{
    tagASTSpktResult *rslt;

    if (Mode != 2)
    {
        (*Retry)++;
        return Mode;
    }
    rslt = (tagASTSpktResult *)(recv_info->packet + sizeof(tagASTSpktHeader));
    if (CheckRecvSeqID(pSeqID[2].SendSeqID, ((tagASTSpktHeader *)recv_info->packet)->SeqID) < 0)
    {
        (*Retry)++;
        return Mode;
    }
    if (rslt->hdr.SubAttrNo != 7)
    {
        (*Retry)++;
        return Mode;
    }
    if (AOSS_Ntohs(rslt->hdr.length) == 0)
    {
        (*Retry)++;
        return Mode;
    }
    if (AOSS_Ntohl(rslt->Result) == 0)
    {
        return 100;
    }
    if (AOSS_Ntohl(rslt->Result) == -2)
    {
        aoss_set_error(20);
        return -1;
    }
    if (AOSS_Ntohl(rslt->Result) == -3)
    {
        aoss_set_error(21);
        return -1;
    }
    aoss_set_error(24);
    return -1;
}

static int DecodePacket(unsigned char *tpkt)
{
    tagASTSpktHeader *hdr;
    tagASTSpktCryptData *pRc4;
    unsigned char *DecodeData;
    unsigned char wrkSeqID[8];
    int size;

    hdr = (tagASTSpktHeader *)tpkt;
    pRc4 = (tagASTSpktCryptData *)(tpkt + sizeof(tagASTSpktHeader));
    AOSS_Memcpy(wrkSeqID, hdr->SeqID, 8);
    if (CryptSeqNo(wrkSeqID, 8, "MELCO", AOSS_Strlen("MELCO")) == -1)
    {
        aoss_set_error(2);
        return -100;
    }
    size = CheckSeqID(AOSS_Ntohs(hdr->cmd), wrkSeqID);
    if (size != 0)
    {
        return size;
    }
    if (AOSS_Ntohs(hdr->cmd) == 0x1000)
    {
        AOSS_Memcpy(gSeqID, wrkSeqID, 8);
    }
    if ((AOSS_Ntohs(hdr->CryptType) & 0xf) == 0)
    {
        return 0;
    }
    size = AOSS_Ntohs(pRc4->size);
    DecodeData = AOSS_MALLOC(size);
    if (DecodeData == NULL)
    {
        aoss_set_error(2);
        return 100;
    }
    if (DecodeRC4(pRc4->Data, DecodeData, size, hdr->crc8, pRc4->iv, gSeqID, 8) < 0)
    {
        AOSS_FREE(DecodeData);
        if (aoss_get_error() == 2)
        {
            return 100;
        }
        return 200;
    }
    AOSS_Memcpy(pRc4, DecodeData, size);
    hdr->size = AOSS_Htons(size);
    AOSS_FREE(DecodeData);
    return 0;
}

static int CheckSeqID(unsigned short CMD, unsigned char *RecvSeqID)
{
    int ret = 0, i, flag = 0;

    for (i = 0; i < 6; i++)
    {
        if (gSeqID[i] != 0)
        {
            flag = 1;
            break;
        }
    }
    if (flag)
    {
        if (AOSS_Memcmp(gSeqID, RecvSeqID, 6) != 0)
        {
            ret = 1;
        }
    }
    else if (CMD != 0x1000)
    {
        ret = 2;
    }
    return ret;
}

static int CheckRecvSeqID(char *SendSeqID, unsigned char *RecvSeqID)
{
    int ret = 0;

    CryptSeqNo(RecvSeqID, 8, "MELCO", AOSS_Strlen("MELCO"));
    if (AOSS_Memcmp(SendSeqID, RecvSeqID, 6) != 0)
    {
        ret = -1;
    }
    else if (AOSS_Ntohs(*(unsigned short *)&SendSeqID[6]) + 1 != AOSS_Ntohs(*(unsigned short *)&RecvSeqID[6]))
    {
        ret = -2;
    }
    return ret;
}

static int GetProductInfo(char *ProductData, PRODUCT_INFO_AOSS *ProductInfo)
{
    char *items;
    VariableData *Data;
    int length;

    AOSS_Memset(ProductInfo, 0, sizeof(PRODUCT_INFO));
    items = ProductData;
    Data = (VariableData *)items;
    for (;;)
    {
        length = AOSS_Ntohs(Data->length);
        if (length <= 0)
        {
            return -1;
        }
        switch (Data->DataID)
        {
        case 0:
            AOSS_Memcpy(ProductInfo->ProductInfo[0], Data->Data, length);
            break;
        case 1:
            AOSS_Memcpy(ProductInfo->ProductInfo[1], Data->Data, length);
            break;
        case 2:
            AOSS_Memcpy(ProductInfo->ProductInfo[2], Data->Data, length);
            break;
        case 3:
        case 4:
        {
            int Num = AOSS_Ntohs(Data->Data[0]);

            if (Num <= 0)
            {
                return -2;
            }
            break;
        }
        case 5:
            gData.apAddr = AOSS_Ntohl(aoss_get_bin(Data->Data, length));
            break;
        case 6:
            gData.apMask = AOSS_Ntohl(aoss_get_bin(Data->Data, length));
            break;
        default:
            return -1;
        }
        if (Data->offset == 0)
        {
            break;
        }
        Data = (VariableData *)(items + AOSS_Ntohs(Data->offset));
    }
    return 0;
}

static unsigned long aoss_get_bin(void *ptr, int num)
{
    unsigned long ret = 0;
    int i;
    unsigned char *p;

    p = &((unsigned char *)ptr)[num - 1];
    for (i = 0; i < num; i++)
    {
        ret <<= 8;
        ret += *p--;
    }
    return ret;
}

static int GetWEPData(tagASTSpktWEP40 *pWEP, ASTS_DATA_WEP *Info)
{
    char *items;
    VariableData *Data;
    unsigned int length;

    Data = (VariableData *)pWEP->WEP.Items;
    for (;;)
    {
        length = AOSS_Ntohs(Data->length);
        switch (Data->DataID)
        {
        case 0x10:
        case 0x11:
        case 0x12:
        case 0x13:
            if (length > 5)
            {
                return -1;
            }
            break;
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x23:
            if (length > 13)
            {
                return -1;
            }
            break;
        case 0x15:
        case 0x25:
            if (length > 33)
            {
                return -1;
            }
            break;
        }
        switch (Data->DataID)
        {
        case 0x10:
        case 0x20:
            AOSS_Memcpy(Info->Data[0], Data->Data, length);
            Info->KeyLen = length;
            break;
        case 0x11:
        case 0x21:
            AOSS_Memcpy(Info->Data[1], Data->Data, length);
            Info->KeyLen = length;
            break;
        case 0x12:
        case 0x22:
            AOSS_Memcpy(Info->Data[2], Data->Data, length);
            Info->KeyLen = length;
            break;
        case 0x13:
        case 0x23:
            AOSS_Memcpy(Info->Data[3], Data->Data, length);
            Info->KeyLen = length;
            break;
        case 0x15:
        case 0x25:
            if (length != 0 && Data->Data[length - 1] != '\0')
            {
                return -1;
            }
            AOSS_Memcpy(Info->SSID, Data->Data, length);
            break;
        default:
            return -1;
        }
        if (Data->offset == 0)
        {
            break;
        }
        items = (char *)pWEP->WEP.Items;
        Data = (VariableData *)(items + AOSS_Ntohs(Data->offset));
    }
    return 0;
}

static int GetWPAData(tagASTSpktTKIP *pWPA, ASTS_DATA_TKIP *Info)
{
    char *items;
    VariableData *Data;
    unsigned int length;

    Data = (VariableData *)pWPA->WpaPsk.WpaPsk;
    for (;;)
    {
        length = AOSS_Ntohs(Data->length);
        switch (Data->DataID)
        {
        case 0x30:
        case 0x40:
            if (length > 64)
            {
                return -1;
            }
            break;
        case 0x35:
        case 0x45:
            if (length > 33)
            {
                return -1;
            }
            break;
        }
        switch (Data->DataID)
        {
        case 0x30:
        case 0x40:
            AOSS_Memcpy(Info->Data, Data->Data, length);
            Info->KeyLen = length;
            break;
        case 0x35:
        case 0x45:
            if (length != 0 && Data->Data[length - 1] != '\0')
            {
                return -1;
            }
            AOSS_Memcpy(Info->SSID, Data->Data, length);
            break;
        default:
            return -1;
        }
        if (Data->offset == 0)
        {
            break;
        }
        items = (char *)pWPA->WpaPsk.WpaPsk;
        Data = (VariableData *)(items + AOSS_Ntohs(Data->offset));
    }
    return 0;
}

static int GetBssidData(tagASTSpktBssid *pBssid, char *BSSID)
{
    VariableData *Data;
    int length;

    Data = (VariableData *)pBssid->Bssid.Bssid;
    length = AOSS_Ntohs(Data->length);
    if (length <= 0)
    {
        return -1;
    }
    if (Data->DataID != 0x70)
    {
        return -1;
    }
    AOSS_Memcpy(BSSID, Data->Data, length);
    return 0;
}

static int GetSecurityData(int Mode, unsigned char *pData, int Length, ASTS_DATA_INFO *SecurityInfo,
                           PRODUCT_INFO_AOSS *Info)
{
    static unsigned char AttrNo[2] = { 9, 8 };
    unsigned char *ptr;
    int size, wLen, ret, Level = 0, Len;
    tagASTSsubAttrHeader *pSec;

    if (Length <= 0)
    {
        return -2;
    }
    for (;;)
    {
        pSec = (tagASTSsubAttrHeader *)pData;
        if (pSec->SubAttrNo == AttrNo[Mode])
        {
            break;
        }
        size = AOSS_Ntohs(pSec->length) + sizeof(tagASTSsubAttrHeader);
        pData += size;
        Length -= size;
        if (Length <= 0)
        {
            return -4;
        }
    }
    pData += sizeof(tagASTSsubAttrHeader);
    wLen = AOSS_Ntohs(pSec->length);
    do
    {
        ptr = pData;
        switch (*ptr)
        {
        case 3:
            ret = GetWEPData((tagASTSpktWEP40 *)ptr, &SecurityInfo[Mode].WepData_40);
            Level |= 1;
            break;
        case 4:
            ret = GetWEPData((AossWep104Packet *)ptr, &SecurityInfo[Mode].WepData_104);
            Level |= 2;
            break;
        case 5:
            ret = GetWPAData((tagASTSpktTKIP *)ptr, &SecurityInfo[Mode].TkipData);
            Level |= 4;
            break;
        case 6:
            ret = GetWPAData((AossAesPacket *)ptr, &SecurityInfo[Mode].AesData);
            Level |= 8;
            break;
        case 10:
            ret = GetBssidData((tagASTSpktBssid *)ptr, Info->ProductInfo[Mode + 3]);
            break;
        default:
            ret = -3;
            break;
        }
        if (ret != 0)
        {
            return ret;
        }
        Len = AOSS_Ntohs(((tagASTSsubAttrHeader *)ptr)->length) + sizeof(tagASTSsubAttrHeader);
        pData += Len;
        wLen -= Len;
    } while (wLen > 0);
    gData.aLevel |= Level;
    return 0;
}

static int GetSecurityType(unsigned short cipherBits)
{
    int packetCipher = 0;

    if (cipherBits & 0x10)
    {
        packetCipher = 1;
    }
    return packetCipher;
}
