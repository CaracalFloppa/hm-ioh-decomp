/* search.c: the Wi-Fi setup utility's access point search (overlay 6). Library code.
 *
 * The search starts the wireless driver and scans every channel again and again; each scan's access points go
 * into a table of 20 by BSSID (a new one takes the first empty row). An access point's `wep` is 0 for an open
 * one, 1 for WEP and 2 for WPA (an RSN element, or a vendor element with Microsoft's WPA OUI), which the utility
 * cannot set up. */
#include <stdbool.h>
#include "search.h"
#include "heap.h"
#include <nitro.h>
#include <string.h>

typedef struct tagMEMSEARCH
{
    u8 wmBuf[WM_SYSTEM_BUF_SIZE];       /* the driver's work area */
    u8 scanBuf[WM_SIZE_SCAN_EX_BUF];    /* a scan's results */
    APINFO info[20];
    WMScanExParam param;
    WMStatus status;
    bool end;                           /* stopping: the callback ignores what comes */
} SearchWork;

static bool startScan(void);
static void callback(void *arg);
static void renewInfo(WMStartScanExCallback *prm);

static SearchWork *MemSearch;
/* the WPA information element's OUI and type (Microsoft, 1) */
static const u8 WPA_BODY[4] = { 0x00, 0x50, 0xF2, 0x01 };
/* the BSSID of an empty row */
static const u8 ESSID_EMPTY[6] = { 0 };
/* an active scan of channels 1-14 for any access point; maxChannelTime is set before the first scan */
static const WMScanExParam SCAN_PRM = {
    NULL, WM_SIZE_SCAN_EX_BUF, 0x3FFF, 0, { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, WM_SCANTYPE_ACTIVE,
};

void DWCi_SEARCHlInit(void)
{
    if (MemSearch == NULL)
    {
        MemSearch = DWCi_HEAPlAllocEx(sizeof(SearchWork), 32);
    }
}

void DWCi_SEARCHlEnd(void)
{
    if (MemSearch != NULL)
    {
        /* wait for the driver to end */
        while (WM_GetAllowedChannel() != 0x8000)
        {
        }
        DWCi_HEAPlFree_((void **)&MemSearch);
    }
}

bool DWCi_SEARCHlBegin(void)
{
    WMErrCode rs;

    MI_CpuClear16(MemSearch->info, sizeof(MemSearch->info));

    rs = WM_Initialize(MemSearch->wmBuf, callback, 3);
    if (rs != WM_ERRCODE_OPERATING)
    {
        return false;
    }
    do
    {
        WM_ReadStatus(&MemSearch->status);
    } while (MemSearch->status.state != WM_STATE_IDLE);

    MemSearch->param = SCAN_PRM;
    MemSearch->param.scanBuf = (WMBssDesc *)MemSearch->scanBuf;
    MemSearch->param.maxChannelTime = WM_GetDispersionScanPeriod();

    return startScan() ? true : false;
}

static bool startScan(void)
{
    WMErrCode started;

    started = WM_StartScanEx(callback, &MemSearch->param);
    return started == WM_ERRCODE_OPERATING;
}

bool DWCi_SEARCHlStop(void)
{
    WMErrCode rs;

    MemSearch->end = true;

    WM_ReadStatus(&MemSearch->status);
    if (MemSearch->status.state != WM_STATE_IDLE)
    {
        rs = WM_Reset(callback);
        if (rs != WM_ERRCODE_OPERATING)
            return false;
        do
        {
            WM_ReadStatus(&MemSearch->status);
        } while (MemSearch->status.state != WM_STATE_IDLE);
    }
    rs = WM_End(callback);
    if (rs != WM_ERRCODE_OPERATING)
        return false;

    return true;
}

int DWCi_SEARCHlGetApInfo(APINFO **info)
{
    int num = 0;
    int i;

    *info = MemSearch->info;
    for (i = 0; i < 20; i++)
    {
        if (memcmp((*info)[i].bssid, ESSID_EMPTY, 6) != 0)
            num++;
    }
    return num;
}

static void callback(void *arg)
{
    WMStartScanExCallback *prm = arg;

    if (prm->errcode != WM_ERRCODE_SUCCESS)
        return;
    if (MemSearch->end || prm->apiid != WM_APIID_START_SCAN_EX)
        return;

    switch (prm->state)
    {
    case WM_STATECODE_PARENT_FOUND:
        renewInfo(prm);
        startScan();
        break;
    case WM_STATECODE_PARENT_NOT_FOUND:
        startScan();
        break;
    default:
        OS_Terminate();
        break;
    }
}

static void renewInfo(WMStartScanExCallback *prm)
{
    APINFO *info = MemSearch->info;
    WMBssDesc *desc;
    WMOtherElements elems;
    int difference;
    int i, j, k;

    DC_InvalidateRange(MemSearch->scanBuf, sizeof(MemSearch->scanBuf));

    for (i = 0; i < prm->bssDescCount; i++)
    {
        desc = prm->bssDesc[i];
        /* no SSID, or a DS parent */
        if (desc->ssid[0] == '\0')
            continue;
        if (desc->gameInfoLength != 0)
            continue;

        for (j = 0; j < 20; j++)
        {
            if (memcmp(desc->bssid, info[j].bssid, 6) == 0)
                break;
        }
        if (j == 20)
        {
            for (j = 0; j < 20; j++)
            {
                if (memcmp(info[j].bssid, ESSID_EMPTY, 6) == 0)
                    break;
            }
            if (j == 20)
                return;
        }

        MI_CpuCopy8(desc->bssid, info[j].bssid, 6);
        MI_CpuCopy8(desc->ssid, info[j].ssid, 32);
        info[j].level = prm->linkLevel[i];
        if (!(desc->capaInfo & 0x0010)) /* the capability information's Privacy bit */
        {
            info[j].wep = 0;
            continue;
        }

        info[j].wep = 1;
        elems = WM_GetOtherElements(desc);
        for (k = 0; k < elems.count; k++)
        {
            if (elems.element[k].id == 0x30)
            {
                info[j].wep = 2;
                break;
            }
            if (elems.element[k].id == 0xDD && elems.element[k].length >= 4)
            {
                difference = memcmp(elems.element[k].body, WPA_BODY, 4);
                if (difference == 0)
                {
                    info[j].wep = 2;
                    break;
                }
            }
        }
    }
}
