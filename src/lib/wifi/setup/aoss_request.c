/* aoss_request.c: the AOSS client's requests (included by aoss.c): the station's product data (InitReq), its
 * security capability (SecureReq) and a restart, each behind the protocol header with its sequence ID scrambled,
 * sent by UDP to the access point (or broadcast). */

static int AstsSetInitReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd);
static int AstsSetSecureReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd);
static int AstsRestartReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd);
static short SetStaData(char *StaData);
static void PacketDataSet(int Type, unsigned char *pData, unsigned char *pPlaneData, short *packet_size,
                          short *CryptType, unsigned char *crc8);
static void SetPacketHeader(tagASTSpktHeader *Hdr, short cmd, short size, short CryptType, char crc8,
                            char Fragment, unsigned char *SeqID);
static int SendPacketUDP(unsigned char *packet, int size, unsigned char Mac, int port);

static int SendMessage(int SendReq, SEND_INFO *send_info, SEQID_INFO *SendSeqID, int sFd)
{
    int ret;

    switch (SendReq)
    {
    case 0:
        AOSS_StatusExclusion(AOSS_PROGRESS_SENDING_PRODUCT);
        ret = AstsSetInitReq(send_info, SendSeqID, sFd);
        break;
    case 1:
        AOSS_StatusExclusion(AOSS_PROGRESS_SENDING_CAPABILITY);
        ret = AstsSetSecureReq(send_info, SendSeqID, sFd);
        break;
    case 2:
        AOSS_StatusExclusion(AOSS_PROGRESS_RESTARTING_AP);
        ret = AstsRestartReq(send_info, SendSeqID, sFd);
        break;
    default:
        ret = -1;
        break;
    }
    return ret;
}

static int AstsSetInitReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd)
{
    unsigned char *pData;
    unsigned char crc8 = 0;
    char *ptr;
    unsigned char wrkSeqID[8];
    tagASTSpktRequest *PlaneData;
    short packet_size = 0, CryptType = 0;
    struct UdpIpMsg *send_msg;

    send_msg = s_buf;
    AOSS_Memset(send_msg, 0, sizeof(struct UdpIpMsg));
    PlaneData = AOSS_MALLOC(528);
    if (PlaneData == NULL)
    {
        aoss_set_error(2);
        return -1;
    }
    AOSS_Memset(PlaneData, 0, 528);
    pData = send_msg->udpipmsg + sizeof(tagASTSpktHeader);
    AOSS_Memcpy(gSeqID, pSeqID->SendSeqID, 8);
    AOSS_Memcpy(wrkSeqID, gSeqID, 8);
    packet_size = SetStaData((char *)PlaneData->StaData);
    if (packet_size < 0)
    {
        aoss_set_error(3);
        if (PlaneData != NULL)
        {
            AOSS_FREE(PlaneData);
        }
        return -1;
    }
    PlaneData->info.SubAttrNo = 0;
    PlaneData->info.length = AOSS_Htons(packet_size);
    packet_size += sizeof(tagASTSsubAttrHeader);
    PacketDataSet(0, pData, (unsigned char *)PlaneData, &packet_size, &CryptType, &crc8);
    CryptType |= 0x10;
    if (CryptSeqNo(wrkSeqID, 8, "MELCO", sizeof("MELCO")) != 0)
    {
        aoss_set_error(2);
        if (PlaneData != NULL)
        {
            AOSS_FREE(PlaneData);
        }
        return -1;
    }
    SetPacketHeader((tagASTSpktHeader *)send_msg, 0x1000, packet_size, CryptType, crc8, 0x11, wrkSeqID);
    packet_size += sizeof(tagASTSpktHeader);
    SendPacketUDP(send_msg->udpipmsg, packet_size, 0xff, sFd);
    if (PlaneData != NULL)
    {
        AOSS_FREE(PlaneData);
    }
    return 0;
}

static int AstsSetSecureReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd)
{
    unsigned char crc8 = 0;
    unsigned char wrkSeqID[8];
    short packet_size = 0, CryptType = 0;
    tagASTSpktCapability CapData;
    struct UdpIpMsg *send_msg;

    send_msg = s_buf;
    AOSS_Memset(&CapData, 0, sizeof(CapData));
    AOSS_Memset(send_msg, 0, sizeof(struct UdpIpMsg));
    CapData.info.SubAttrNo = 2;
    CapData.info.SubAttrVer = 0;
    CapData.info.length = AOSS_Htons(4);
    CapData.EncryptLevel = gData.sLevel;
    CapData.EncryptLevel = AOSS_Htonl(CapData.EncryptLevel);
    packet_size = sizeof(CapData);
    PacketDataSet(SecurityType, send_msg->udpipmsg + sizeof(tagASTSpktHeader), (unsigned char *)&CapData,
                  &packet_size, &CryptType, &crc8);
    AOSS_Memcpy(wrkSeqID, pSeqID[1].SendSeqID, 8);
    if (CryptSeqNo(wrkSeqID, 8, "MELCO", sizeof("MELCO")) != 0)
    {
        aoss_set_error(2);
        return -1;
    }
    SetPacketHeader((tagASTSpktHeader *)send_msg, 0x2000, packet_size, CryptType, crc8, 0x11, wrkSeqID);
    packet_size += sizeof(tagASTSpktHeader);
    SendPacketUDP(send_msg->udpipmsg, packet_size, 0, sFd);
    return 0;
}

static int AstsRestartReq(SEND_INFO *, SEQID_INFO *pSeqID, int sFd)
{
    unsigned char wrkSeqID[8];
    struct UdpIpMsg *send_msg;

    send_msg = s_buf;
    AOSS_Memset(send_msg, 0, sizeof(struct UdpIpMsg));
    AOSS_Memcpy(wrkSeqID, pSeqID[2].SendSeqID, 8);
    CryptSeqNo(wrkSeqID, 8, "MELCO", AOSS_Strlen("MELCO"));
    SetPacketHeader((tagASTSpktHeader *)send_msg, 0x3000, 0, 0, 0, 0x11, wrkSeqID);
    SendPacketUDP(send_msg->udpipmsg, sizeof(tagASTSpktHeader), 0, sFd);
    return 0;
}

static short SetStaData(char *StaData)
{
    VariableData *Data;
    short size = 0, Len;
    int Option;

    Data = (VariableData *)StaData;
    Data->DataID = gData.p_type;
    Data->DataType = 1;
    Len = gData.p_name_len;
    AOSS_Memcpy(Data->Data, gData.p_name, Len);
    Data->length = AOSS_Htons(Len);
    Len += 6;
    Len = (Len + 1) / 2 * 2;
    Data->offset = AOSS_Htons(Len);
    size += Len;
    Data = (VariableData *)(StaData + Len);
    Data->DataID = 0x60;
    Data->DataType = 0;
    Data->offset = AOSS_Htons(0);
    Option = AOSS_Htonl(14);
    AOSS_Memcpy(Data->Data, &Option, sizeof(Option));
    Data->length = AOSS_Htons(sizeof(Option));
    size += 6 + sizeof(Option);
    return size;
}

static void PacketDataSet(int Type, unsigned char *pData, unsigned char *pPlaneData, short *packet_size,
                          short *CryptType, unsigned char *crc8)
{
    if (Type == 1)
    {
        tagASTSpktCryptData *pcpt = (tagASTSpktCryptData *)pData;

        *CryptType = 1;
        EncodeRC4(pPlaneData, pcpt->Data, *packet_size, crc8, pcpt->iv, gSeqID, 8);
        pcpt->size = AOSS_Htons(*packet_size);
        *packet_size += 4;
    }
    else
    {
        AOSS_Memcpy(pData, pPlaneData, *packet_size);
    }
}

static void SetPacketHeader(tagASTSpktHeader *Hdr, short cmd, short size, short CryptType, char crc8,
                            char Fragment, unsigned char *SeqID)
{
    Hdr->PktVersion = AOSS_Htons(1);
    Hdr->PktID = 0;
    Hdr->PktSubID = 0;
    Hdr->cmd = AOSS_Htons(cmd);
    Hdr->type = 0;
    Hdr->size = AOSS_Htons(size);
    Hdr->CryptType = AOSS_Htons(CryptType);
    Hdr->crc8 = crc8;
    Hdr->Fragment = Fragment;
    AOSS_Memcpy(Hdr->SeqID, SeqID, 8);
}

static int SendPacketUDP(unsigned char *packet, int size, unsigned char Mac, int port)
{
    int byte;
    struct SOCSockAddrIn server;

    AOSS_Memset(&server, 0, sizeof(server));
    server.family = 2;
    server.port = AOSS_Htons(0x5790);
    server.addr.addr = AOSS_Htonl(gData.apAddr);
    if (Mac == 0xff || gData.ip_chg == 0)
    {
        server.addr.addr = 0xffffffff;
    }
    byte = AOSS_Sendto(port, packet, size, 0, (struct SOCSockAddr *)&server, sizeof(server));
    return byte;
}
