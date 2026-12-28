/* aterm_protocol.h: NEC's AtermStation automatic setup ("AutoConfig"): the wireless profile the access point hands
 * out and the frames of the setup exchange. */
#ifndef ATERMSET_ATERM_PROTOCOL_H_
#define ATERMSET_ATERM_PROTOCOL_H_

#include <nitro/types.h>

typedef struct _WS_11G_ENCRYPT_KEY
{
    u32 KeyType;
    u32 KeyLength;
    char KeyData[32];
} WirelessKey;

typedef struct WirelessSecurity
{
    u32 EncryptMode;
    u32 KeyIndex;
    WirelessKey PairwiseKey;
    WirelessKey SharedKey[4];
    char Passphrase[72];
} WirelessSecurity;

typedef struct WS_11G_PROFILE_DATA
{
    char ConfigName[256];
    char Ssid[32];
    u32 NetworkType;
    u32 Channel;
    u32 PowerManagement;
    WirelessSecurity EncryptData;
    u32 AdHocBand;
    u32 AdHocChannel;
    u32 scanMode;
    u32 tpc;
} WS_11G_PROFILE_DATA;

typedef struct _NDIS_802_11_SSID
{
    u32 SsidLength;
    u8 Ssid[36];
} NDIS_802_11_SSID;

typedef struct _WLAN_BSSID
{
    NDIS_802_11_SSID Ssid;
    u8 MacAddress[6];
    u16 Privacy;
} WLAN_BSSID;

typedef struct _BSSID_LIST
{
    u32 NumberOfItems;
    WLAN_BSSID Bssid[1];
} BSSID_LIST;

/* A setup frame: this header, an ELEMENTHEADER, its elements, then a 16-bit sum of every byte before it. Every
 * field is big-endian. */
typedef struct _FRAMEHEADER
{
    u16 FrameID;
    u16 DataLength;
    u16 Reserved;
} FRAMEHEADER;

typedef struct _ELEMENTHEADER
{
    u16 FullLength;
    u16 Reserved[3];
} ELEMENTHEADER;

/* An element: this header, then its data padded so that header and data fill a multiple of 8 bytes. */
typedef struct _ELEMENTINFO
{
    u16 ElementID;
    u16 ElementLength;
} ELEMENTINFO;

#endif
