/* setting.c: the Wi-Fi setup utility's connection settings: the three slots read from and written back to the
 * DS's settings flash, and the slot being edited (overlay 6). Library code.
 *
 * DWCi_SETTINGlSetSetting copies a slot to temp, where the scenes edit it (the addresses as text, "%3d" each);
 * DWCi_SETTINGlSet copies it back (all zero addresses when they are automatic) and writes the slot. The easy setups
 * (Rakuraku, AOSS) fill temp from what the access point gave. write keeps a bit per slot in the first two pages'
 * state byte, sets the CRC of each page it writes and writes them.
 *
 * DWCi_SETTINGlSetWep keeps the key's length in `len` across both switches, as retail does. */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "setting.h"
#include "aoss.h"
#include "atermset.h"
#include "heap.h"
#include "str.h"
#include <nitro.h>
#include <bm/util_wifiidtool.h>

typedef struct tagMEMSET
{
    DWCMemMap map;              /* the settings flash's pages: the three slots and the shared one */
    SETTINGINFO temp;           /* the slot being edited */
    MATHCRC16Table tbl;         /* for the pages' CRCs */
} MEMSET;

static void write(int page);
static int ascii2hex(char digit);

/* the address of an automatic setting */
static const u8 SETTING_NONE[4] = { 0, 0, 0, 0 };
static MEMSET *MemSet;

void DWCi_SETTIGNlInit(void)
{
    MemSet = DWCi_HEAPlAllocEx(sizeof(MEMSET), 32);
    MATH_CRC16InitTable(&MemSet->tbl);
    DWCi_BACKUPlRead(&MemSet->map);
}

void DWCi_SETTIGNlEnd(void)
{
    DWCi_HEAPlFree_((void **)&MemSet);
}

SETTINGINFO *DWCi_SETTIGNlGet(void)
{
    return &MemSet->temp;
}

void DWCi_SETTINGlSetIpAuto(bool automatic)
{
    MemSet->temp.ipAuto = automatic;
}

void DWCi_SETTINGlSetDnsAuto(bool automatic)
{
    MemSet->temp.dnsAuto = automatic;
}

void DWCi_SETTINGlSetSsid(char *ssid)
{
    MI_CpuCopy8(ssid, MemSet->temp.ap.ssid[0], 32);
    MemSet->temp.ap.setType = DWC_SETTYPE_MANUAL;
}

void DWCi_SETTINGlSetWep(char *wep)
{
    u8 *adr;
    int i;

    MI_CpuFill8(MemSet->temp.ap.wep[0], 0, 16);
    {
        int len = DWCi_STRlNLen(wep, 32);

        /* a key of 10, 26 or 32 characters is hexadecimal, any other is text */
        switch (len)
        {
        case 0:
        case 10:
        case 26:
        case 32:
            MemSet->temp.ap.wepNotation = 0;
            adr = MemSet->temp.ap.wep[0];
            for (i = 0; i < len; i += 2)
            {
                *adr++ = (u8)(ascii2hex(wep[i + 1]) + (ascii2hex(wep[i]) << 4));
            }
            break;
        default:
            MemSet->temp.ap.wepNotation = 1;
            MI_CpuCopy8(wep, MemSet->temp.ap.wep[0], 16);
            break;
        }
        /* none, 40, 104 or 128 bits */
        switch (len)
        {
        case 0:
            MemSet->temp.ap.wepMode = 0;
            break;
        case 5:
        case 10:
            MemSet->temp.ap.wepMode = 1;
            break;
        case 13:
        case 26:
            MemSet->temp.ap.wepMode = 2;
            break;
        default:
            MemSet->temp.ap.wepMode = 3;
            break;
        }
    }
}

void DWCi_SETTINGlSetIp(char *ip)
{
    DWCi_SETTINGlConvAddress(ip, MemSet->temp.ap.ip);
}

void DWCi_SETTINGlSetNetMask(char *netmask)
{
    DWCi_SETTINGlConvAddress(netmask, MemSet->temp.netmask);
}

void DWCi_SETTINGlSetGateway(char *gateway)
{
    DWCi_SETTINGlConvAddress(gateway, MemSet->temp.ap.gateway);
}

void DWCi_SETTINGlSetDnsP(char *dns)
{
    DWCi_SETTINGlConvAddress(dns, MemSet->temp.ap.dns[0]);
}

void DWCi_SETTINGlSetDnsS(char *dns)
{
    DWCi_SETTINGlConvAddress(dns, MemSet->temp.ap.dns[1]);
}

void DWCi_SETTINGlGetSsid(char *buf)
{
    MI_CpuCopy8(MemSet->temp.ap.ssid[0], buf, 32);
}

void DWCi_SETTINGlGetIp(char *buf)
{
    u8 *p = MemSet->temp.ap.ip;

    OS_SPrintf(buf, "%3d%3d%3d%3d", p[0], p[1], p[2], p[3]);
}

void DWCi_SETTINGlGetNetMask(char *buf)
{
    u8 *p = MemSet->temp.netmask;

    OS_SPrintf(buf, "%3d%3d%3d%3d", p[0], p[1], p[2], p[3]);
}

void DWCi_SETTINGlGetGateway(char *buf)
{
    u8 *p = MemSet->temp.ap.gateway;

    OS_SPrintf(buf, "%3d%3d%3d%3d", p[0], p[1], p[2], p[3]);
}

void DWCi_SETTINGlGetDnsP(char *buf)
{
    u8 *p = MemSet->temp.ap.dns[0];

    OS_SPrintf(buf, "%3d%3d%3d%3d", p[0], p[1], p[2], p[3]);
}

void DWCi_SETTINGlGetDnsS(char *buf)
{
    u8 *p = MemSet->temp.ap.dns[1];

    OS_SPrintf(buf, "%3d%3d%3d%3d", p[0], p[1], p[2], p[3]);
}

int DWCi_SETTINGlGetSetType(int idx)
{
    return MemSet->map.page[idx].ap.setType;
}

void DWCi_SETTINGlSetSetting(int idx)
{
    DWCBMApInfo *info = &MemSet->map.page[idx].ap;

    MemSet->temp.ap = *info;
    MemSet->temp.idx = (u8)idx;
    if (memcmp(info->ip, SETTING_NONE, 4) != 0)
    {
        MemSet->temp.ipAuto = false;
    }
    else
    {
        MemSet->temp.ipAuto = true;
    }
    if (memcmp(info->dns[0], SETTING_NONE, 4) != 0 || memcmp(info->dns[1], SETTING_NONE, 4) != 0)
    {
        MemSet->temp.dnsAuto = false;
    }
    else
    {
        MemSet->temp.dnsAuto = true;
    }
    DWCi_BACKUPlConvMaskAddr(info->netmask, MemSet->temp.netmask);
}

void DWCi_SETTINGlSet(void)
{
    SETTINGINFO *temp = &MemSet->temp;
    DWCBMApInfo *info = &MemSet->map.page[temp->idx].ap;

    *info = temp->ap;
    if (temp->ipAuto)
    {
        MI_CpuFill8(info->ip, 0, 4);
        MI_CpuFill8(info->gateway, 0, 4);
        info->netmask = 0;
    }
    else
    {
        MI_CpuCopy8(temp->ap.ip, info->ip, 4);
        MI_CpuCopy8(temp->ap.gateway, info->gateway, 4);
        info->netmask = DWCi_BACKUPlConvMaskCidr(temp->netmask);
    }
    if (temp->dnsAuto)
    {
        MI_CpuFill8(info->dns, 0, 8);
    }
    else
    {
        MI_CpuCopy8(temp->ap.dns, info->dns, 8);
    }
    write(temp->idx);
}

void DWCi_SETTINGlSetRaku(void *param)
{
    ATERMApConfigParam *prm = param;
    SETTINGINFO *info = &MemSet->temp;
    int i;
    u32 n;

    MI_CpuFill8(&info->ap, 0, offsetof(DWCBMApInfo, state));
    MI_CpuCopy8(prm->ssid, info->ap.ssid[0], 32);
    switch (prm->auth_mode)
    {
    case 1:
        info->ap.wepMode = 1;
        n = 5;
        break;
    case 2:
        info->ap.wepMode = 2;
        n = 13;
        break;
    case 3:
        info->ap.wepMode = 3;
        n = 16;
        break;
    default:
        info->ap.wepMode = 0;
        n = 0;
        break;
    }
    info->ap.wepNotation = 0;
    for (i = 0; i < 4; i++)
    {
        MI_CpuCopy8(prm->wepkey[i], info->ap.wep[i], n);
    }
    info->ap.setType = DWC_SETTYPE_EASY;
    MI_CpuFill8(info->netmask, 0, 4);
    info->ipAuto = true;
    info->dnsAuto = true;
    DWCi_SETTINGlSet();
}

void DWCi_SETTINGlSetAoss(void *param)
{
    AOSS_SECURE_INFO *prm = param;
    SETTINGINFO *info = &MemSet->temp;

    MI_CpuFill8(&info->ap, 0, offsetof(DWCBMApInfo, state));
    MI_CpuCopy8(prm->WEP40Key1, info->ap.wep2[0], 5);
    MI_CpuCopy8(prm->WEP40Key2, info->ap.wep2[1], 5);
    MI_CpuCopy8(prm->WEP40Key3, info->ap.wep2[2], 5);
    MI_CpuCopy8(prm->WEP40Key4, info->ap.wep2[3], 5);
    MI_CpuCopy8(prm->WEP40_SSID, info->ap.ssid[1], 32);
    MI_CpuCopy8(prm->WEP104Key1, info->ap.wep[0], 13);
    MI_CpuCopy8(prm->WEP104Key2, info->ap.wep[1], 13);
    MI_CpuCopy8(prm->WEP104Key3, info->ap.wep[2], 13);
    MI_CpuCopy8(prm->WEP104Key4, info->ap.wep[3], 13);
    MI_CpuCopy8(prm->WEP104_SSID, info->ap.ssid[0], 32);
    info->ap.wepMode = 2;
    info->ap.wepNotation = 0;
    info->ap.setType = DWC_SETTYPE_AOSS;
    MI_CpuFill8(info->netmask, 0, 4);
    info->ipAuto = true;
    info->dnsAuto = true;
    DWCi_SETTINGlSet();
}

DWCMemMap *DWCi_SETTINGlGetMemMap(void)
{
    return &MemSet->map;
}

void DWCi_SETTINGlErasePage(int page)
{
    DWCBMApInfo *ap = &MemSet->map.page[page].ap;

    MI_CpuFill8(ap, 0, offsetof(DWCBMApInfo, state));
    ap->setType = DWC_SETTYPE_NONE;
    write(page);
}

void DWCi_SETTINGlEraseAll(void)
{
    u8 *adr;
    DWCWiFiInfo info;
    int i;

    MI_CpuClear16(&MemSet->map, sizeof(DWCMemMap));
    for (i = 0; i < 3; i++)
    {
        MemSet->map.page[i].ap.setType = DWC_SETTYPE_NONE;
    }
    DWCi_AUTH_GetNewWiFiInfo(&info);
    adr = (u8 *)DWCi_BACKUPlConvWifiInfo(&info);
    for (i = 0; i < 2; i++)
    {
        MI_CpuCopy8(adr, MemSet->map.page[i].wifi, 14);
    }
    for (i = 0; i < 4; i++)
    {
        write(i);
    }
}

static void write(int page)
{
    void *work;
    int type;
    int i;
    u32 pageBit;
    u16 checksum;
    BOOL w[4];
    bool configured;

    type = MemSet->map.page[page].ap.setType;
    configured = false;
    pageBit = 1 << page;
    MI_CpuFill8(w, 0, sizeof(w));
    w[page] = TRUE;
    /* a slot's bit in the first two pages' state: it holds a setting */
    if (page <= 2)
    {
        if (MemSet->map.page[0].ap.state & pageBit)
        {
            configured = true;
        }
        if (type == DWC_SETTYPE_NONE && configured)
        {
            MemSet->map.page[0].ap.state &= ~pageBit;
            MemSet->map.page[1].ap.state &= ~pageBit;
            w[1] = TRUE;
            w[0] = TRUE;
        }
        else if (type != DWC_SETTYPE_NONE && !configured)
        {
            MemSet->map.page[0].ap.state |= pageBit;
            MemSet->map.page[1].ap.state |= pageBit;
            w[1] = TRUE;
            w[0] = TRUE;
        }
    }
    for (i = 0; i < 4; i++)
    {
        if (w[i])
        {
            checksum = MATH_CalcCRC16(&MemSet->tbl, &MemSet->map.page[i], offsetof(DWCMemPage, crc));
            MemSet->map.page[i].crc = checksum;
        }
    }
    work = DWCi_HEAPlAllocEx(256, 32);
    DWCi_BACKUPlWritePage(&MemSet->map, w, work);
    DWCi_HEAPlFree_(&work);
}

void DWCi_SETTINGlConvAddress(char *adr, u8 *buf)
{
    int j, i;
    char chr[4];

    MI_CpuFill8(chr, 0, sizeof(chr));
    for (i = 0; i < 4; i++)
    {
        MI_CpuCopy8(adr + i * 3, chr, 3);
        /* atoi stops at a NUL: the empty places before the number become spaces */
        for (j = 0; j < 3; j++)
        {
            if (chr[j] != '\0')
            {
                break;
            }
            chr[j] = ' ';
        }
        buf[i] = (u8)atoi(chr);
    }
}

static int ascii2hex(char digit)
{
    if (digit <= '9')
    {
        return digit - '0';
    }
    if (digit <= 'F')
    {
        return digit - 'A' + 10;
    }
    return digit - 'a' + 10;
}
