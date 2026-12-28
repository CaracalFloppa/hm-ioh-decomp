/* aoss.c: the AOSS client (Buffalo's AirStation One-Touch Secure System) of the Wi-Fi setup utility (overlay
 * 6). Library code: Buffalo's AOSS library for the DS, built into Nintendo's DWC as one unit: this file
 * includes aoss_platform.h, aoss_response.c, aoss_request.c, aoss_cipher.c and aoss_platform.c.
 *
 * The game's link dropped AOSSi_version, which this file therefore leaves out. Built with the SDK's `-char signed`.
 *
 * AOSSi_Init runs the whole exchange: find the access point that beacons "ESSID-AOSS", join it with the AOSS
 * WEP key, take the address AOSS hands out, send the station's product data, then its security capability (each
 * reply carries the next sequence ID), and copy the access point's keys and SSIDs for every security kind both
 * sides support into the caller's aoss_info. */
#include "aoss.h"
#include "aoss_protocol.h"
#include "aoss_wireless.h"
#include "aoss_platform.h"

/* A connect call that succeeded but whose link is not up yet. Each of the three connect loops tests ret against 0
 * twice before it reads LinkStat (the second branch dead), so the loops share a test that carries its own result
 * check. */
#define AOSS_CONNECT_PENDING(result, link) ((result) == 0 && (link)->LinkStat != 1)

/* This order gives retail's layout of .bss and .data. */
static struct wlla_bss_list *bssList;
static int s_sFd = -1;
static struct _AOSS_INFO gData;
static struct wlla_link_stat *linkInfo;
static unsigned int gError;
static void *s_buf;
static ASTS_DATA_INFO SecurityInfo[2];
static PRODUCT_INFO_AOSS ApDescription;
static int SecurityType;
static unsigned char gSeqID[8];

static int AOSS_Init_old(struct aoss_info *aossInfo);
static unsigned long aoss_IP_sta(unsigned long ipAp, unsigned long nMask);
static void aoss_release(void);
static void aoss_data_init(struct aoss_info *aossInfo);
static void aoss_set_error(unsigned int type);
static unsigned int aoss_get_error(void);
static int AOSS_seq_data_copy(struct aoss_info *aossInfo);
static int aoss_check_str(char *ptr, int count);
static int checkAP(struct wlla_bss_list *list);
static int AOSS_set_APInfo(struct wlla_connect_param *ap);
static void MakeSendSeqID(int Cnt, SEQID_INFO *SeqID, char *Mymacaddr);
static int AOSS_StatusExclusion(AossProgress stat);
static int RecvMessage(int Mode, RECV_INFO *recv_info, int *Retry, SEQID_INFO *SendSeqID, int);
static int SendMessage(int SendReq, SEND_INFO *send_info, SEQID_INFO *SendSeqID, int sFd);
static int EncodeRC4(unsigned char *srcData, unsigned char *EncodeData, int SizeOfData, unsigned char *CRC,
                     unsigned char *iv, unsigned char *key, int keylen);
static int DecodeRC4(unsigned char *srcData, unsigned char *DecodeData, int SizeOfData, unsigned char CRC,
                     unsigned char *iv, unsigned char *key, int keylen);
static int CryptSeqNo(unsigned char *Data, int Datalen, char *KeyData, int Keylen);

int AOSSi_Init(struct aoss_info *aossInfo)
{
    int ret;

    if (aossInfo->retryCount_Scan == 0 || aossInfo->retryCount_Scan < -1 || aossInfo->retryInterval_Scan < -1
        || aossInfo->retryCount_Comu == 0 || aossInfo->retryCount_Comu < -1 || aossInfo->retryInterval_Comu < -1
        || aossInfo->selectInterval < -1 || aossInfo->productInfo.dataLen == 0
        || aossInfo->productInfo.dataLen > 256
        || aossInfo->productInfo.productName[aossInfo->productInfo.dataLen - 1] != '\0')
    {
        ret = -1;
    }
    else
    {
        ret = 0;
    }
    if (AOSSi_Alloc == NULL || AOSSi_Free == NULL)
    {
        ret = -1;
    }
    if (ret == -1)
    {
        aossInfo->aossResult = 15;
        aoss_release();
        return -1;
    }
    s_buf = AOSS_MALLOC(sizeof(RECV_INFO));
    if (s_buf == NULL)
    {
        aossInfo->aossResult = 15;
        aoss_release();
        return -1;
    }
    AOSS_StatusExclusion(-1);
    ret = AOSS_Init_old(aossInfo);
    AOSS_FREE(s_buf);
    aoss_release();
    if (s_sFd != -1)
    {
        AOSS_Close(s_sFd);
    }
    return ret;
}

/* The exchange AOSSi_Init runs (see the top of the file), once its buffers are allocated. */
static int AOSS_Init_old(struct aoss_info *aossInfo)
{
    struct _retry retry1 = { -1, -1 }, retry2 = { 0, 0 };
    short selectTime;
    int ret;
    int optV = 1;
    int Retry1 = 0;
    int SendReq = 0;
    int RetSendReq;
    int eRet;
    struct SOCSockAddrIn clientAddr;
    int sockAddrSize;
    struct SOCPollFD sockFd;
    struct timeval wait;
    short retry_counter;
    SEQID_INFO SendSeqID[3];
    int apList;
    struct wlla_connect_param comAP;
    struct SOCSockAddrIn aoss_src_addr;
    unsigned long newIP = 0;

    AOSS_Memset(SendSeqID, 0, sizeof(SendSeqID));
    retry1.count = aossInfo->retryCount_Scan;
    if (retry1.count == -1)
    {
        retry1.count = 10;
    }
    retry2.count = aossInfo->retryCount_Comu;
    if (retry2.count == -1)
    {
        retry2.count = 10;
    }
    retry1.time = aossInfo->retryInterval_Scan;
    if (retry1.time == -1)
    {
        retry1.time = 100;
    }
    retry2.time = aossInfo->retryInterval_Comu;
    if (retry2.time == -1)
    {
        retry2.time = 100;
    }
    selectTime = aossInfo->selectInterval;
    if (selectTime == -1)
    {
        selectTime = 2000;
    }
    aoss_data_init(aossInfo);
    if ((gData.sLevel & 1) != 1)
    {
        aoss_set_error(19);
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }

    /* search for the access point */
    retry_counter = 0;
    AOSS_StatusExclusion(AOSS_PROGRESS_FINDING_AP);
    for (;;)
    {
        if (bssList != NULL)
        {
            AOSS_FREE(bssList);
            bssList = NULL;
        }
        ret = AOSSi_WLANGetBSSList(&bssList);
        if (ret == -1)
        {
            aossInfo->aossResult = 15; aoss_release(); return -1;
        }
        ret = checkAP(bssList);
        if (ret == 4)
        {
            aossInfo->aossResult = 2; aoss_release(); return -1;
        }
        if (ret == 0)
        {
            break;
        }
        if (retry_counter >= retry1.count)
        {
            aossInfo->aossResult = 1; aoss_release(); return -1;
        }
        AOSSi_Sleep(retry1.time);
        retry_counter++;
    }

    /* join it */
    AOSS_StatusExclusion(AOSS_PROGRESS_JOINING_AP);
    AOSS_Memset(&comAP, 0, sizeof(comAP));
    ret = AOSS_set_APInfo(&comAP);
    if (ret != 0)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    linkInfo = AOSS_MALLOC(sizeof(struct wlla_link_stat));
    if (linkInfo == NULL)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    AOSS_Memset(linkInfo, 0, sizeof(struct wlla_link_stat));
    for (retry_counter = 0; retry_counter < retry1.count; retry_counter++)
    {
        ret = AOSSi_WLANConnect(&comAP, linkInfo);
        if (ret == -1)
        {
            aossInfo->aossResult = 15; aoss_release(); return -1;
        }
        if (ret == 0 && !AOSS_CONNECT_PENDING(ret, linkInfo))
        {
            break;
        }
        AOSSi_Sleep(retry1.time);
    }
    if (retry_counter == retry1.count)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    ret = AOSS_SetIPAddr(0xc0a80b65, 0xffffff00, 0xc0a80b65);
    if (ret != 0)
    {
        aoss_set_error(12);
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    aoss_release();

    MakeSendSeqID(3, SendSeqID, aossInfo->macAddress);
    s_sFd = AOSS_Socket(2, 2, 0);
    if (s_sFd < 0)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    if (AOSS_Setsockopt(s_sFd, 0xffff, 1, &optV, sizeof(optV)) < 0)
    {
        aoss_set_error(11);
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    AOSS_Memset(&aoss_src_addr, 0, sizeof(aoss_src_addr));
    aoss_src_addr.family = 2;
    aoss_src_addr.addr.addr = AOSS_Htonl(0xc0a80b65);
    aoss_src_addr.port = AOSS_Htons(0x5790);
    ret = AOSS_Bind(s_sFd, (struct SOCSockAddr *)&aoss_src_addr, sizeof(aoss_src_addr));
    if (ret < 0)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }

    for (;;)
    {
        SEND_INFO send_info;
        RECV_INFO *recv_info;
        int result;
        int receivedSize;

        recv_info = s_buf;
        AOSS_Memset(&send_info, 0, sizeof(send_info));
        send_info.MyIp_addr = 0xc0a80b65;
        send_info.cli_ip = 0xc0a80b01;

    send:
        if (SendReq == 1 && gData.ip_chg != 1)
        {
            /* the security request goes out from the address the access point handed out */
            if (s_sFd != -1)
            {
                AOSS_Close(s_sFd);
            }
            s_sFd = -1;
            if (AOSS_Disconnect() != 0)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            bssList = AOSS_MALLOC(sizeof(struct wlla_bss_list));
            if (bssList == NULL)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            for (;;)
            {
                if (bssList != NULL)
                {
                    AOSS_FREE(bssList);
                    bssList = NULL;
                }
                apList = AOSSi_WLANGetBSSList(&bssList);
                if (apList == -1)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                ret = checkAP(bssList);
                if (ret == 4)
                {
                    aossInfo->aossResult = 2; aoss_release(); return -1;
                }
                if (ret == 0)
                {
                    break;
                }
                if (retry_counter >= retry1.count)
                {
                    aossInfo->aossResult = 1; aoss_release(); return -1;
                }
                AOSSi_Sleep(retry1.time);
                retry_counter++;
            }
            if (apList == -1)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            linkInfo = AOSS_MALLOC(sizeof(struct wlla_link_stat));
            if (linkInfo == NULL)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            AOSS_Memset(linkInfo, 0, sizeof(struct wlla_link_stat));
            for (retry_counter = 0; retry_counter < retry1.count; retry_counter++)
            {
                ret = AOSSi_WLANConnect(&comAP, linkInfo);
                if (ret == -1)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                if (ret == 0 && !AOSS_CONNECT_PENDING(ret, linkInfo))
                {
                    break;
                }
                AOSSi_Sleep(retry1.time);
            }
            if (retry_counter == retry1.count)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            newIP = aoss_IP_sta(gData.apAddr, gData.apMask);
            ret = AOSS_SetIPAddr(newIP, gData.apMask, newIP);
            if (ret != 0)
            {
                aoss_set_error(12);
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            gData.ip_chg = 1;
            aoss_release();
            s_sFd = AOSS_Socket(2, 2, 0);
            if (s_sFd < 0)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            if (AOSS_Setsockopt(s_sFd, 0xffff, 1, &optV, sizeof(optV)) < 0)
            {
                aoss_set_error(11);
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
            AOSS_Memset(&aoss_src_addr, 0, sizeof(aoss_src_addr));
            aoss_src_addr.family = 2;
            aoss_src_addr.addr.addr = AOSS_Htonl(newIP);
            aoss_src_addr.port = AOSS_Htons(0x5790);
            ret = AOSS_Bind(s_sFd, (struct SOCSockAddr *)&aoss_src_addr, sizeof(aoss_src_addr));
            if (ret < 0)
            {
                aossInfo->aossResult = 15; aoss_release(); return -1;
            }
        }
        ret = SendMessage(SendReq, &send_info, SendSeqID, s_sFd);
        if (ret == -1)
        {
            aoss_set_error(SendReq + 0x1000);
            aossInfo->aossResult = 15; aoss_release(); return -1;
        }
        AOSS_Memset(recv_info, 0, sizeof(RECV_INFO));
        AOSS_FD_ZERO(&sockFd);
        AOSS_FD_SET(s_sFd, &sockFd);
        wait.tv_sec = selectTime / 1000;
        wait.tv_usec = (selectTime % 1000) * 1000;
        ret = AOSS_Select(s_sFd + 1, &sockFd, NULL, NULL, &wait);
        if (ret <= 0)
        {
            Retry1++;
            if (Retry1 > retry2.count)
            {
                if (SendReq == 0)
                {
                    aoss_set_error(15);
                }
                else if (SendReq == 1)
                {
                    aoss_set_error(16);
                }
                else
                {
                    aoss_set_error(17);
                }
                eRet = -1;
                break;
            }
            AOSSi_Sleep(retry2.time);
            /* sends the same request again, without the pass's setup */
            goto send;
        }
        sockAddrSize = sizeof(clientAddr);
        receivedSize = AOSS_Recvfrom(s_sFd, recv_info->packet, sizeof(recv_info->packet), 0,
                             (struct SOCSockAddr *)&clientAddr, &sockAddrSize);
        recv_info->sockfd = s_sFd;
        recv_info->recvlen = AOSS_Ntohs(receivedSize);
        RetSendReq = RecvMessage(SendReq, recv_info, &Retry1, SendSeqID, s_sFd);
        if (RetSendReq == 100)
        {
            eRet = 0;
            break;
        }
        if (RetSendReq == -1)
        {
            eRet = -1;
            break;
        }
        if (SendReq != RetSendReq)
        {
            if (RetSendReq == 2)
            {
                /* restart: search and join again, on the address taken before */
                if (s_sFd != -1)
                {
                    AOSS_Close(s_sFd);
                }
                s_sFd = -1;
                if (AOSS_Disconnect() != 0)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                retry_counter = 0;
                AOSS_StatusExclusion(AOSS_PROGRESS_REJOINING_AP);
                for (;;)
                {
                    if (bssList != NULL)
                    {
                        AOSS_FREE(bssList);
                        bssList = NULL;
                    }
                    ret = AOSSi_WLANGetBSSList(&bssList);
                    if (ret == -1)
                    {
                        aossInfo->aossResult = 15; aoss_release(); return -1;
                    }
                    ret = checkAP(bssList);
                    if (ret == 4)
                    {
                        aossInfo->aossResult = 2; aoss_release(); return -1;
                    }
                    if (ret == 0)
                    {
                        break;
                    }
                    if (retry_counter >= retry1.count)
                    {
                        aossInfo->aossResult = 1; aoss_release(); return -1;
                    }
                    AOSSi_Sleep(retry1.time);
                    retry_counter++;
                }
                linkInfo = AOSS_MALLOC(sizeof(struct wlla_link_stat));
                if (linkInfo == NULL)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                AOSS_Memset(linkInfo, 0, sizeof(struct wlla_link_stat));
                for (retry_counter = 0; retry_counter < retry1.count; retry_counter++)
                {
                    ret = AOSSi_WLANConnect(&comAP, linkInfo);
                    if (ret == -1)
                    {
                        aossInfo->aossResult = 15; aoss_release(); return -1;
                    }
                    if (ret == 0 && !AOSS_CONNECT_PENDING(ret, linkInfo))
                    {
                        break;
                    }
                    AOSSi_Sleep(retry1.time);
                }
                if (retry_counter == retry1.count)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                ret = AOSS_SetIPAddr(newIP, gData.apMask, newIP);
                if (ret != 0)
                {
                    aoss_set_error(12);
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                aoss_release();
                s_sFd = AOSS_Socket(2, 2, 0);
                if (s_sFd < 0)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                if (AOSS_Setsockopt(s_sFd, 0xffff, 1, &optV, sizeof(optV)) < 0)
                {
                    aoss_set_error(11);
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
                AOSS_Memset(&aoss_src_addr, 0, sizeof(aoss_src_addr));
                aoss_src_addr.family = 2;
                aoss_src_addr.addr.addr = AOSS_Htonl(newIP);
                aoss_src_addr.port = AOSS_Htons(0x5790);
                ret = AOSS_Bind(s_sFd, (struct SOCSockAddr *)&aoss_src_addr, sizeof(aoss_src_addr));
                if (ret < 0)
                {
                    aossInfo->aossResult = 15; aoss_release(); return -1;
                }
            }
            SendReq = RetSendReq;
            continue;
        }
        SendReq = RetSendReq;
        if (Retry1 > retry2.count)
        {
            if (SendReq == 0)
            {
                aoss_set_error(15);
            }
            else if (SendReq == 1)
            {
                aoss_set_error(16);
            }
            else
            {
                aoss_set_error(17);
            }
            eRet = -1;
            break;
        }
        AOSSi_Sleep(retry2.time);
    }

    if (s_sFd != -1)
    {
        AOSS_Close(s_sFd);
    }
    s_sFd = -1;
    if (AOSS_Disconnect() != 0)
    {
        aossInfo->aossResult = 15; aoss_release(); return -1;
    }
    if (eRet != 0)
    {
        int value = aoss_get_error();
        int ret_value;

        switch (value)
        {
        case 15:
            ret_value = 3;
            break;
        case 16:
            ret_value = 4;
            break;
        case 17:
            ret_value = 5;
            break;
        case 20:
            ret_value = 7;
            break;
        case 21:
            ret_value = 8;
            break;
        default:
            ret_value = 15;
            break;
        }
        aossInfo->aossResult = ret_value; aoss_release(); return -1;
    }
    if (AOSS_seq_data_copy(aossInfo) != 0)
    {
        aossInfo->aossResult = 6; aoss_release(); return -1;
    }
    return 0;
}

static unsigned long aoss_IP_sta(unsigned long ipAp, unsigned long nMask)
{
    unsigned long newIP, network;

    network = ipAp & nMask;
    newIP = ((ipAp & ~nMask) + 1) | network;
    if (newIP >= (~nMask | network))
    {
        newIP = network | 1;
    }
    return newIP;
}

static void aoss_release(void)
{
    if (linkInfo != NULL)
    {
        AOSS_FREE(linkInfo);
        linkInfo = NULL;
    }
    if (bssList != NULL)
    {
        AOSS_FREE(bssList);
        bssList = NULL;
    }
}

static void aoss_data_init(struct aoss_info *aossInfo)
{
    AOSS_Memset(gSeqID, 0, sizeof(gSeqID));
    gError = 1;
    AOSS_Memset(&gData, 0, sizeof(gData));
    gData.p_name = aossInfo->productInfo.productName;
    gData.p_name_len = aossInfo->productInfo.dataLen;
    gData.sLevel = aossInfo->supportSecurity & 0xf;
    gData.p_type = aossInfo->productInfo.dataType;
    gData.aLevel = 0;
    gData.apAddr = 0xc0a80b01;
    gData.ip_chg = 0;
}

static void aoss_set_error(unsigned int type)
{
    gError = type;
}

static unsigned int aoss_get_error(void)
{
    return gError;
}

static int AOSS_seq_data_copy(struct aoss_info *aossInfo)
{
    struct aoss_secure_info *ptr;
    ASTS_DATA_WEP *wep40;
    ASTS_DATA_WEP *wep104;
    ASTS_DATA_TKIP *tkip;
    ASTS_DATA_TKIP *aes;
    int ret;

    ptr = &aossInfo->secureInfo;
    wep40 = &SecurityInfo[0].WepData_40;
    wep104 = &SecurityInfo[0].WepData_104;
    tkip = &SecurityInfo[0].TkipData;
    aes = &SecurityInfo[0].AesData;
    if (ptr == NULL)
    {
        return -1;
    }
    aossInfo->supportSecurity = gData.sLevel & gData.aLevel;
    AOSS_Memset(ptr, 0, sizeof(struct aoss_secure_info));
    if (aossInfo->supportSecurity & 1)
    {
        AOSS_Memcpy(ptr->WEP40Key1, wep40->Data[0], wep40->KeyLen);
        AOSS_Memcpy(ptr->WEP40Key2, wep40->Data[1], wep40->KeyLen);
        AOSS_Memcpy(ptr->WEP40Key3, wep40->Data[2], wep40->KeyLen);
        AOSS_Memcpy(ptr->WEP40Key4, wep40->Data[3], wep40->KeyLen);
        ret = aoss_check_str(wep40->SSID, AOSS_Strlen(wep40->SSID));
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WEP40_SSID, wep40->SSID, AOSS_Strlen(wep40->SSID));
    }
    if (aossInfo->supportSecurity & 2)
    {
        AOSS_Memcpy(ptr->WEP104Key1, wep104->Data[0], wep104->KeyLen);
        AOSS_Memcpy(ptr->WEP104Key2, wep104->Data[1], wep104->KeyLen);
        AOSS_Memcpy(ptr->WEP104Key3, wep104->Data[2], wep104->KeyLen);
        AOSS_Memcpy(ptr->WEP104Key4, wep104->Data[3], wep104->KeyLen);
        ret = aoss_check_str(wep104->SSID, AOSS_Strlen(wep104->SSID));
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WEP104_SSID, wep104->SSID, AOSS_Strlen(wep104->SSID));
    }
    if (aossInfo->supportSecurity & 4)
    {
        ret = aoss_check_str(tkip->Data, tkip->KeyLen - 1);
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WPA_PSK_TKIP, tkip->Data, tkip->KeyLen);
        ret = aoss_check_str(tkip->SSID, AOSS_Strlen(tkip->SSID));
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WPA_PSK_TKIP_SSID, tkip->SSID, AOSS_Strlen(tkip->SSID));
    }
    if (aossInfo->supportSecurity & 8)
    {
        ret = aoss_check_str(aes->Data, aes->KeyLen - 1);
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WPA_PSK_AES, aes->Data, aes->KeyLen);
        ret = aoss_check_str(aes->SSID, AOSS_Strlen(aes->SSID));
        if (ret != 0)
        {
            goto error;
        }
        AOSS_Memcpy(ptr->WPA_PSK_AES_SSID, aes->SSID, AOSS_Strlen(aes->SSID));
    }
    aossInfo->aossResult = 0;
    return 0;

    /* every failed check ends here: the keys are wiped */
error:
    AOSS_Memset(ptr, 0, sizeof(struct aoss_secure_info));
    return -1;
}

static int aoss_check_str(char *ptr, int count)
{
    int i;
    unsigned char str;

    for (i = 0; i < count; i++)
    {
        str = *ptr++;
        if (str < 0x20 || str > 0x7f)
        {
            return -1;
        }
    }
    return 0;
}

static int checkAP(struct wlla_bss_list *list)
{
    int ret = 0, count = 0, num = list->Num;
    int find;

    if (num == 0)
    {
        return 5;
    }
    if (list->Num > 64)
    {
        num = 64;
    }
    for (find = 0; find < num; find++)
    {
        if ((list->BssInfo[find].Capability & 1)
            && list->BssInfo[find].Ssid.Len == AOSS_Strlen("ESSID-AOSS")
            && AOSS_Memcmp(list->BssInfo[find].Ssid.Ssid, "ESSID-AOSS", AOSS_Strlen("ESSID-AOSS")) == 0)
        {
            count++;
        }
    }
    if (count > 1)
    {
        ret = 4;
    }
    if (count == 0)
    {
        ret = 5;
    }
    return ret;
}

static int AOSS_set_APInfo(struct wlla_connect_param *ap)
{
    ap->Ssid.Len = AOSS_Strlen("ESSID-AOSS");
    AOSS_Memcpy(ap->Ssid.Ssid, "ESSID-AOSS", ap->Ssid.Len);
    ap->AuthAlgo = 1;
    ap->Key.Len = AOSS_Strlen("MELCO");
    if (ap->Key.Len > 13)
    {
        return -1;
    }
    AOSS_Memcpy(ap->Key.Key, "MELCO", ap->Key.Len);
    return 0;
}

static void MakeSendSeqID(int Cnt, SEQID_INFO *SeqID, char *Mymacaddr)
{
    short *Num;
    int i;

    for (i = 0; i < Cnt; i++)
    {
        AOSS_Memcpy(SeqID[i].SendSeqID, Mymacaddr, 6);
        Num = (short *)&SeqID[i].SendSeqID[6];
        *Num = AOSS_Rand();
        *Num = AOSS_Htons(*Num);
    }
}

static int AOSS_StatusExclusion(AossProgress stat)
{
    static int before = -1;

    if (stat == -1)
    {
        before = stat;
        return 0;
    }
    if (before != stat)
    {
        before = stat;
        return AOSSi_Status(stat);
    }
    return 0;
}

#include "aoss_response.c"
#include "aoss_request.c"
#include "aoss_cipher.c"
#include "aoss_platform.c"
