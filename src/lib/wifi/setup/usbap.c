/* usbap.c: the Wi-Fi setup utility's search for Nintendo Wi-Fi USB Connectors (overlay 6). Library code.
 *
 * A connector beacons the SSID "NWCUSBAP", byte 9 of its SSID set while its owner lets a DS register. The search
 * scans all channels without a break: for three seconds it lists every connector it hears (ap: up to 16 BSSIDs
 * and whether each admitted the DS when first heard) and then reports what it found (taskFirst); from then on
 * (`wait`) it reports a connector that starts admitting. In that second part a report made while no
 * callback is set is held (`stack`) for the next scan; before, it is lost. */
#include <stdbool.h>
#include <string.h>
#include "usbap.h"
#include "heap.h"
#include "task.h"
#include <nitro.h>

typedef struct UsbConnector
{
    u8 bssid[6];
    bool wasOpen;               /* admitted the DS when first heard */
} UsbConnector;

typedef struct UsbSearchWork
{
    u8 wmBuf[WM_SYSTEM_BUF_SIZE] ATTRIBUTE_ALIGN(32);
    u8 scanBuf[WM_SIZE_SCAN_EX_BUF];
    UsbConnector ap[16];
    void (*callback)(int);
    WMScanExParam param;
    WMStatus status;
    OSTick start;               /* when the search began */
    void *task;
    volatile u8 end;            /* 1 while ending, 2 once WM_End has completed (cbWm sets it) */
    u8 stack;                   /* a report held for want of a callback */
    bool wait;                  /* the first three seconds are over */
} UsbSearchWork;

static bool startScan(void);
static void cbWm(void *arg);
static void scanFirst(WMStartScanExCallback *prm);
static void scanWait(WMStartScanExCallback *prm);
static void taskFirst(void *task);

static const u8 ESSID_EMPTY[6] = { 0 };
static const char USBAP_SSID[] = "NWCUSBAP";
static const WMScanExParam SCAN_PRM = {
    NULL, WM_SIZE_SCAN_EX_BUF, 0x3fff, 0, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, WM_SCANTYPE_ACTIVE_CUSTOM,
    WM_SIZE_SSID, { 0 }, 8,
};

static UsbSearchWork *MemUsb;

bool DWCi_USBAPlBegin(void (*callback)(int))
{
    OSOwnerInfo owner;
    WMErrCode rs;

    MemUsb = DWCi_HEAPlAllocEx(sizeof(UsbSearchWork), 32);
    MemUsb->callback = callback;
    MemUsb->start = OS_GetTick();
    rs = WM_Initialize(MemUsb->wmBuf, cbWm, 3);
    if (rs == WM_ERRCODE_OPERATING)
    {
        do
        {
            WM_ReadStatus(&MemUsb->status);
        }
        while (MemUsb->status.state != WM_STATE_IDLE);

        MemUsb->param = SCAN_PRM;
        MemUsb->param.scanBuf = (WMBssDesc *)MemUsb->scanBuf;
        MemUsb->param.maxChannelTime = WM_GetDispersionScanPeriod();
        OS_GetOwnerInfo(&owner);
        MI_CpuCopy8(USBAP_SSID, MemUsb->param.ssid, 8);
        MemUsb->param.ssid[9] = 1;
        MI_CpuCopy8(owner.nickName, &MemUsb->param.ssid[12], owner.nickNameLength * 2);
        if (startScan())
        {
            MemUsb->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskFirst, NULL, 120);
            return true;
        }
    }
    DWCi_HEAPlFree_((void **)&MemUsb);
    return false;
}

static bool startScan(void)
{
    WMErrCode rs;

    rs = WM_StartScanEx(cbWm, &MemUsb->param);
    return rs == WM_ERRCODE_OPERATING;
}

bool DWCi_USBAPlEnd(void)
{
    WMErrCode rs;

    MemUsb->end = 1;
    WM_ReadStatus(&MemUsb->status);
    if (MemUsb->status.state != WM_STATE_IDLE)
    {
        rs = WM_Reset(cbWm);
        if (rs != WM_ERRCODE_OPERATING)
        {
            return false;
        }
        do
        {
            WM_ReadStatus(&MemUsb->status);
        }
        while (MemUsb->status.state != WM_STATE_IDLE);
    }
    rs = WM_End(cbWm);
    if (rs != WM_ERRCODE_OPERATING)
    {
        return false;
    }
    if (MemUsb->task != NULL)
    {
        DWCi_TSKlDeleteEx(0, MemUsb->task);
    }
    while (MemUsb->end != 2)
    {
    }
    DWCi_HEAPlFree_((void **)&MemUsb);
    return true;
}

void DWCi_USBAPlSetCallback(void (*callback)(int))
{
    MemUsb->callback = callback;
}

static void cbWm(void *arg)
{
    WMStartScanExCallback *prm = arg;

    if (prm->errcode != WM_ERRCODE_SUCCESS)
    {
        return;
    }
    if (MemUsb->end)
    {
        if (prm->apiid == WM_APIID_END)
        {
            MemUsb->end = 2;
        }
        return;
    }
    if (prm->apiid != WM_APIID_START_SCAN_EX)
    {
        return;
    }
    switch (prm->state)
    {
    case WM_STATECODE_PARENT_FOUND:
        if (MemUsb->wait)
        {
            scanWait(prm);
        }
        else
        {
            scanFirst(prm);
        }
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

/* the first three seconds: list each connector heard, report one that starts admitting */
static void scanFirst(WMStartScanExCallback *prm)
{
    WMBssDesc *info;
    int i, j;

    for (i = 0; i < prm->bssDescCount; i++)
    {
        info = prm->bssDesc[i];
        DC_InvalidateRange(info, sizeof(WMBssDesc));
        if (memcmp(info->ssid, USBAP_SSID, 8) == 0)
        {
            for (j = 0; j < 16; j++)
            {
                if (memcmp(info->bssid, MemUsb->ap[j].bssid, 6) == 0)
                {
                    if (!MemUsb->ap[j].wasOpen && (info->ssid[9] & 1))
                    {
                        if (MemUsb->callback != NULL)
                        {
                            MemUsb->callback(1);
                        }
                        return;
                    }
                    goto next;
                }
            }
            for (j = 0; j < 16; j++)
            {
                if (memcmp(MemUsb->ap[j].bssid, ESSID_EMPTY, 6) == 0)
                {
                    MI_CpuCopy8(info->bssid, MemUsb->ap[j].bssid, 6);
                    MemUsb->ap[j].wasOpen = (info->ssid[9] & 1) ? true : false;
                    break;
                }
            }
        }
      next:;    /* a connector listed already is not listed again */
    }
}

/* after the first three seconds: report a listed connector that starts admitting */
static void scanWait(WMStartScanExCallback *prm)
{
    WMBssDesc *info;
    int i, j;

    if (MemUsb->stack)
    {
        if (MemUsb->callback != NULL)
        {
            MemUsb->callback(MemUsb->stack);
        }
        return;
    }
    DC_InvalidateRange(MemUsb->scanBuf, sizeof(MemUsb->scanBuf));
    for (i = 0; i < prm->bssDescCount; i++)
    {
        info = prm->bssDesc[i];
        if (memcmp(info->ssid, USBAP_SSID, 8) == 0 && (info->ssid[9] & 1))
        {
            for (j = 0; j < 16; j++)
            {
                if (memcmp(info->bssid, MemUsb->ap[j].bssid, 6) == 0)
                {
                    if (!MemUsb->ap[j].wasOpen)
                    {
                        if (MemUsb->callback != NULL)
                        {
                            MemUsb->callback(1);
                        }
                        else
                        {
                            MemUsb->stack = 1;
                        }
                        return;
                    }
                    break;
                }
            }
        }
    }
}

/* three seconds after the search began, report the connectors listed */
static void taskFirst(void *task)
{
    OSTick tick;
    int i;
    bool admit, not;

    tick = OS_GetTick();
    not = false;
    if (tick < MemUsb->start + OS_SecondsToTicks(3))
    {
        return;
    }
    admit = false;
    for (i = 0; i < 16; i++)
    {
        if (memcmp(MemUsb->ap[i].bssid, ESSID_EMPTY, 6) != 0)
        {
            if (MemUsb->ap[i].wasOpen)
            {
                admit = true;
            }
            else
            {
                not = true;
            }
        }
    }
    if (admit && not)
    {
        if (MemUsb->callback != NULL)
        {
            MemUsb->callback(2);
        }
    }
    else if (admit)
    {
        if (MemUsb->callback != NULL)
        {
            MemUsb->callback(1);
        }
    }
    else if (!not)
    {
        if (MemUsb->callback != NULL)
        {
            MemUsb->callback(0);
        }
    }
    MemUsb->task = NULL;
    MemUsb->wait = true;
    DWCi_TSKlDelete(0, task);
}
