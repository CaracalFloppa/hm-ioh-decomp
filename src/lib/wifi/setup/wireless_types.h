/* wireless_types.h: the AOSS library's wireless-LAN access layer types (BSS list, link state, connect parameters). */
#ifndef AOSS_WIRELESS_TYPES_H_
#define AOSS_WIRELESS_TYPES_H_

typedef struct wlla_ssid
{
    unsigned long Len;
    unsigned char Ssid[32];
} WLLA_SSID;

typedef struct wlla_rateset
{
    unsigned long RateCount;
    unsigned char RateCodes[14];
} WLLA_RATESET;

typedef struct wlla_bss_info
{
    struct wlla_ssid Ssid;
    unsigned long Channel;
    unsigned long Noise;
    unsigned long Signal;
    unsigned char Bssid[6];
    struct wlla_rateset SupportRates;
    unsigned long BeaconPeriod;
    unsigned long Capability;
} WLLA_BSS_INFO;

typedef struct wlla_bss_list
{
    unsigned long Num;
    struct wlla_bss_info BssInfo[1];
} WLLA_BSS_LIST;

typedef struct wlla_link_stat
{
    unsigned long LinkStat;
    struct wlla_bss_info BssInfo;
} WLLA_LINK_STAT;

typedef struct wlla_key
{
    unsigned long Len;
    unsigned char Key[13];
} WLLA_KEY;

typedef struct wlla_connect_param
{
    struct wlla_ssid Ssid;
    unsigned long AuthAlgo;
    struct wlla_key Key;
} WLLA_CONNECT_PARAM;

#endif
