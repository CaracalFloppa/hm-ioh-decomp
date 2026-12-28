/* aoss_protocol.h: the AOSS client's own types: its state, the access point's security data, the receive and send
 * work, and the AOSS protocol's packet layouts (big-endian on the wire). */
#ifndef AOSS_AOSS_PROTOCOL_H_
#define AOSS_AOSS_PROTOCOL_H_

#include "aoss_platform.h"

typedef struct _AOSS_INFO
{
    unsigned char *p_name;
    unsigned int p_name_len;
    unsigned int sLevel;
    unsigned int aLevel;
    unsigned int apAddr;
    unsigned int apMask;
    char ip_chg;
    char p_type;
} _AOSS_INFO;

typedef struct _retry
{
    short count;
    short time;
} RETRY_VAL;

typedef struct
{
    char SendSeqID[8];
} SEQID_INFO;

typedef struct
{
    char ProductInfo[5][128];
} PRODUCT_INFO_AOSS;

typedef struct
{
    int Enable;
    int KeyLen;
    char SSID[40];
    char Data[4][64];
} ASTS_DATA_WEP;

typedef struct
{
    int Enable;
    int KeyLen;
    char SSID[40];
    char Data[64];
} ASTS_DATA_TKIP, ASTS_DATA_AES;

typedef struct
{
    int ReNew;
    unsigned long EncryptLevel;
    ASTS_DATA_WEP WepData_40;
    ASTS_DATA_WEP WepData_104;
    ASTS_DATA_TKIP TkipData;
    ASTS_DATA_TKIP AesData;
    char BSSID[6];
} ASTS_DATA_INFO;

typedef struct
{
    int sockfd;
    int recvlen;
    unsigned long cli_ip;
    unsigned char packet[1500];
    unsigned short port;
    unsigned char IfHwAddress[8];
    unsigned long MyIp_addr;
} RECV_INFO;

typedef struct
{
    unsigned long cli_ip;
    unsigned short port;
    unsigned char IfHwAddress[8];
    unsigned long MyIp_addr;
} SEND_INFO;

typedef struct
{
    unsigned short PktVersion;
    unsigned short PktID;
    unsigned short PktSubID;
    unsigned short cmd;
    unsigned short type;
    unsigned short size;
    unsigned short CryptType;
    unsigned char crc8;
    unsigned char Fragment;
    unsigned char SeqID[8];
} tagASTSpktHeader;

typedef struct
{
    unsigned char SubAttrNo;
    unsigned char SubAttrVer;
    unsigned short length;
} tagASTSsubAttrHeader;

typedef struct
{
    tagASTSsubAttrHeader info;
    unsigned char ProductData[1];
} tagASTSpktInitRes;

typedef struct
{
    tagASTSsubAttrHeader hdr;
    unsigned long Result;
} tagASTSpktResult;

typedef struct
{
    unsigned short size;
    unsigned char iv[2];
    unsigned char Data[1];
} tagASTSpktCryptData;

typedef struct
{
    unsigned char DataID;
    unsigned char DataType;
    unsigned short length;
    unsigned short offset;
    unsigned char Data[256];
} VariableData;

typedef struct
{
    unsigned short size;
    unsigned char Items[1];
} tagWepData;

typedef struct
{
    tagASTSsubAttrHeader info;
    tagWepData WEP;
} tagASTSpktWEP40, AossWep104Packet;

typedef struct
{
    unsigned short size;
    unsigned char WpaPsk[1];
} tagWpaPskData;

typedef struct
{
    tagASTSsubAttrHeader info;
    tagWpaPskData WpaPsk;
} tagASTSpktTKIP, AossAesPacket;

typedef struct
{
    unsigned short size;
    unsigned char Bssid[1];
} tagBssidData;

typedef struct
{
    tagASTSsubAttrHeader info;
    tagBssidData Bssid;
} tagASTSpktBssid;

typedef struct UdpIpMsg
{
    unsigned char udpipmsg[1500];
} UdpIpMsg;

typedef struct
{
    tagASTSsubAttrHeader info;
    unsigned char StaData[1];
} tagASTSpktRequest;

typedef struct
{
    tagASTSsubAttrHeader info;
    unsigned long EncryptLevel;
} tagASTSpktCapability;

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned char *state;
    unsigned int SizeOfState;
} ArcfourContext;

#endif
