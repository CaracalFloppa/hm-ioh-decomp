/* aoss.h: the AOSS (Buffalo's AirStation One-Touch Secure System) client's interface: what the caller asks for
 * (product name, the security kinds it supports, retry counts and intervals) and what it gets back (the result and
 * the access point's keys). */
#ifndef AOSS_AOSS_H_
#define AOSS_AOSS_H_

typedef struct product_info
{
    unsigned char dataType;
    unsigned short dataLen;
    unsigned char productName[256];
} PRODUCT_INFO;

typedef struct aoss_secure_info
{
    unsigned char WEP40Key1[6];
    unsigned char WEP40Key2[6];
    unsigned char WEP40Key3[6];
    unsigned char WEP40Key4[6];
    unsigned char WEP40_SSID[33];
    unsigned char WEP104Key1[14];
    unsigned char WEP104Key2[14];
    unsigned char WEP104Key3[14];
    unsigned char WEP104Key4[14];
    unsigned char WEP104_SSID[33];
    unsigned char WPA_PSK_TKIP[64];
    unsigned char WPA_PSK_TKIP_SSID[33];
    unsigned char WPA_PSK_AES[64];
    unsigned char WPA_PSK_AES_SSID[33];
} AOSS_SECURE_INFO;

typedef struct aoss_info
{
    unsigned short supportSecurity;
    struct product_info productInfo;
    short retryCount_Scan;
    short retryInterval_Scan;
    short retryCount_Comu;
    short retryInterval_Comu;
    short selectInterval;
    char macAddress[6];
    unsigned char aossResult;
    struct aoss_secure_info secureInfo;
} AOSS_INFO;

int AOSSi_Init(struct aoss_info *aossInfo);

#endif
