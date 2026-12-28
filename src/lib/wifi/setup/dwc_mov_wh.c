/* dwc_mov_wh.c: DWC's copy of NitroSDK's wireless helper (build/demos/wireless_shared/wh/wh.c), the
 * local-wireless (WM) parent / child session under the Wi-Fi setup utility's transfer of the Wi-Fi settings
 * to another DS (overlay 6). Library code.
 *
 * The file is the SDK's wh.c with every WH_ renamed DWCi_MOV_WH_ (the trace texts too), its statics moved into
 * WirelessSessionWork (DWCi_MOV_WH_MemInit takes the caller's memory), traces passed to a DWC report function with
 * the utility's report flag, PictoChat parents reported while scanning (DWCi_MOV_WH_EnablePictoChatSearch) and its
 * assertions kept in the FINALROM build (OS_Terminate). The rest follows the SDK file: the state machine's StateIn*
 * functions start a WM request and its StateOut* callbacks take the result and start the next step. */
#include "dwc_mov_session.h"
#include "dwc_mov_wh.h"
#include <dwc_report.h>
#include <nitro/cht.h>

/* The SDK's assertion, kept in the FINALROM build: OSi_Panic is OS_Terminate there (the discarded value 0 is the
 * `movs r0, #0` after the call). Three functions test their state with a plain `if` and OS_Terminate instead. */
#define DWCi_MOV_WH_ASSERT(exp) \
    (void)((exp) || (OSi_Panic(__FILE__, __LINE__, "Failed assertion " #exp), 0))

#define DWCi_MOV_WH_LOG(...) \
    if (wh_trace != NULL) wh_trace(DWC_REPORTFLAG_UTIL, __VA_ARGS__)

#define NEXT_RANDOM()  (wh->sRand = wh->sRand * 69069UL + 12345)
#define SEED_RANDOM(x) (wh->sRand = (u32)(x))

/* wh_trace is initialized as in the SDK file (= NULL), which places it at its declaration in mwcc's data
 * order; wh is tentative. Only that pair of definitions orders the file's 56 table texts as in the game. */
static void (*wh_trace)(u32 level, const char *fmt, ...) = NULL;
static WirelessSessionWork *wh;

void DWCi_MOV_WH_MemInit(void *mw)
{
    wh = (WirelessSessionWork *)mw;
    wh->sSysState = DWCi_MOV_WH_SYSSTATE_STOP;
    wh->sPictoCatchFlag = FALSE;
    wh->sParentWEPKeyGenerator = NULL;
    wh->sChildWEPKeyGenerator = NULL;
}

/* ---- debug texts */

static const char *DWCi_MOV_WH_GetWMErrCodeName(int result)
{
    static const char *ERROR_NAMES[] = {
        "WM_ERRCODE_SUCCESS",
        "WM_ERRCODE_FAILED",
        "WM_ERRCODE_OPERATING",
        "WM_ERRCODE_ILLEGAL_STATE",
        "WM_ERRCODE_WM_DISABLE",
        "WM_ERRCODE_NO_DATASET",
        "WM_ERRCODE_INVALID_PARAM",
        "WM_ERRCODE_NO_CHILD",
        "WM_ERRCODE_FIFO_ERROR",
        "WM_ERRCODE_TIMEOUT",
        "WM_ERRCODE_SEND_QUEUE_FULL",
        "WM_ERRCODE_NO_ENTRY",
        "WM_ERRCODE_OVER_MAX_ENTRY",
        "WM_ERRCODE_INVALID_POLLBITMAP",
        "WM_ERRCODE_NO_DATA",
        "WM_ERRCODE_SEND_FAILED",
        "WM_ERRCODE_DCF_TEST",
        "WM_ERRCODE_WL_INVALID_PARAM",
        "WM_ERRCODE_WL_LENGTH_ERR",
        "WM_ERRCODE_FLASH_ERROR",
        "DWCi_MOV_WH_ERRCODE_DISCONNECTED",
        "DWCi_MOV_WH_ERRCODE_PARENT_NOT_FOUND",
        "DWCi_MOV_WH_ERRCODE_NO_RADIO",
    };

    if (0 <= result && result < sizeof(ERROR_NAMES) / sizeof(char *))
        return ERROR_NAMES[result];
    else
        return "N/A";
}

static const char *DWCi_MOV_WH_GetWMStateCodeName(u16 code)
{
    static const char *STATE_NAMES[] = {
        "WM_STATECODE_PARENT_START",
        "N/A",
        "WM_STATECODE_BEACON_SENT",
        "WM_STATECODE_SCAN_START",
        "WM_STATECODE_PARENT_NOT_FOUND",
        "WM_STATECODE_PARENT_FOUND",
        "WM_STATECODE_CONNECT_START",
        "WM_STATECODE_CONNECTED",
        "WM_STATECODE_BEACON_LOST",
        "WM_STATECODE_DISCONNECTED",
        "WM_STATECODE_MP_START",
        "WM_STATECODE_MPEND_IND",
        "WM_STATECODE_MP_IND",
        "WM_STATECODE_MPACK_IND",
        "WM_STATECODE_DCF_START",
        "WM_STATECODE_DCF_IND",
        "WM_STATECODE_BEACON_RECV",
        "WM_STATECODE_DISASSOCIATE",
        "WM_STATECODE_REASSOCIATE",
        "WM_STATECODE_AUTHENTICATE",
        "WM_STATECODE_PORT_SEND",
        "WM_STATECODE_PORT_RECV",
        "WM_STATECODE_FIFO_ERROR",
    };

    if (code < sizeof(STATE_NAMES) / sizeof(char *))
        return STATE_NAMES[code];
    else
        return "N/A";
}

static void DWCi_MOV_WH_ChangeSysState(int state);
static void DWCi_MOV_WH_SetError(int code);
static BOOL DWCi_MOV_WH_StateInSetParentParam(void);
static void DWCi_MOV_WH_StateOutSetParentParam(void *arg);
static BOOL DWCi_MOV_WH_StateInSetParentWEPKey(void);
static void DWCi_MOV_WH_StateOutSetParentWEPKey(void *arg);
static BOOL DWCi_MOV_WH_StateInStartParent(void);
static void DWCi_MOV_WH_StateOutStartParent(void *arg);
static BOOL DWCi_MOV_WH_StateInStartParentMP(void);
static void DWCi_MOV_WH_StateOutStartParentMP(void *arg);
static BOOL DWCi_MOV_WH_StateInStartParentKeyShare(void);
static BOOL DWCi_MOV_WH_StateInEndParentKeyShare(void);
static BOOL DWCi_MOV_WH_StateInEndParentMP(void);
static void DWCi_MOV_WH_StateOutEndParentMP(void *arg);
static BOOL DWCi_MOV_WH_StateInEndParent(void);
static void DWCi_MOV_WH_StateOutEndParent(void *arg);
static BOOL DWCi_MOV_WH_StateInStartScan(void);
static void DWCi_MOV_WH_StateOutStartScan(void *arg);
static BOOL DWCi_MOV_WH_StateInEndScan(void);
static void DWCi_MOV_WH_StateOutEndScan(void *arg);
static BOOL DWCi_MOV_WH_StateInSetChildWEPKey(void);
static void DWCi_MOV_WH_StateOutSetChildWEPKey(void *arg);
static BOOL DWCi_MOV_WH_StateInStartChild(void);
static void DWCi_MOV_WH_StateOutStartChild(void *arg);
static BOOL DWCi_MOV_WH_StateInStartChildMP(void);
static void DWCi_MOV_WH_StateOutStartChildMP(void *arg);
static BOOL DWCi_MOV_WH_StateInStartChildKeyShare(void);
static BOOL DWCi_MOV_WH_StateInEndChildKeyShare(void);
static BOOL DWCi_MOV_WH_StateInEndChildMP(void);
static void DWCi_MOV_WH_StateOutEndChildMP(void *arg);
static BOOL DWCi_MOV_WH_StateInEndChild(void);
static void DWCi_MOV_WH_StateOutEndChild(void *arg);
static BOOL DWCi_MOV_WH_StateInReset(void);
static void DWCi_MOV_WH_StateOutReset(void *arg);
static BOOL DWCi_MOV_WH_StateInSetMPData(void *data, u16 size, WHSendCallbackFunc callback);
static void DWCi_MOV_WH_StateOutSetMPData(void *arg);
static void DWCi_MOV_WH_PortReceiveCallback(void *arg);
static void DWCi_MOV_WH_StateOutEnd(void *arg);
static u16 DWCi_MOV_WH_StateInMeasureChannel(u16 channel);
static void DWCi_MOV_WH_StateOutMeasureChannel(void *arg);
static WMErrCode WHi_MeasureChannel(WMCallbackFunc func, u16 channel);
static s16 SelectChannel(u16 bitmap);
static void DWCi_MOV_WH_IndicateHandler(void *arg);
static BOOL DWCi_MOV_WH_StateInInitialize(void);
static void DWCi_MOV_WH_StateOutInitialize(void *arg);

/* ---- the state */

static void DWCi_MOV_WH_ChangeSysState(int state)
{
    static const char *STATE_NAMES[] = {
        "DWCi_MOV_WH_SYSSTATE_STOP",
        "DWCi_MOV_WH_SYSSTATE_IDLE",
        "DWCi_MOV_WH_SYSSTATE_SCANNING",
        "DWCi_MOV_WH_SYSSTATE_BUSY",
        "DWCi_MOV_WH_SYSSTATE_CONNECTED",
        "DWCi_MOV_WH_SYSSTATE_DATASHARING",
        "DWCi_MOV_WH_SYSSTATE_KEYSHARING",
        "DWCi_MOV_WH_SYSSTATE_MEASURECHANNEL",
        "DWCi_MOV_WH_SYSSTATE_CONNECT_FAIL",
        "DWCi_MOV_WH_SYSSTATE_ERROR",
    };

    DWCi_MOV_WH_LOG("%s -> ", STATE_NAMES[wh->sSysState]);
    wh->sSysState = state;
    DWCi_MOV_WH_LOG("%s\n", STATE_NAMES[wh->sSysState]);
}

static void DWCi_MOV_WH_SetError(int code)
{
    /* An error already recorded is kept. */
    if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_ERROR || wh->sSysState == DWCi_MOV_WH_SYSSTATE_FATAL)
        return;

    wh->sErrCode = code;
}

/* ---- IDLE -> MP-PARENT */

static BOOL DWCi_MOV_WH_StateInSetParentParam(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_SetParentParameter(DWCi_MOV_WH_StateOutSetParentParam, &wh->sParentParam);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutSetParentParam(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    if (wh->sParentWEPKeyGenerator != NULL)
    {
        if (!DWCi_MOV_WH_StateInSetParentWEPKey())
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
    }
    else
    {
        if (!DWCi_MOV_WH_StateInStartParent())
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
    }
}

static BOOL DWCi_MOV_WH_StateInSetParentWEPKey(void)
{
    u16 wepmode;
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    wepmode = (*wh->sParentWEPKeyGenerator) (wh->sWEPKey, &wh->sParentParam);
    result = WM_SetWEPKey(DWCi_MOV_WH_StateOutSetParentWEPKey, wepmode, wh->sWEPKey);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutSetParentWEPKey(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    if (!DWCi_MOV_WH_StateInStartParent())
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
}

static BOOL DWCi_MOV_WH_StateInStartParent(void)
{
    WMErrCode result;

    /* The parent was already set up. */
    if ((wh->sSysState == DWCi_MOV_WH_SYSSTATE_CONNECTED)
        || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING) || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_DATASHARING))
        return TRUE;

    result = WM_StartParent(DWCi_MOV_WH_StateOutStartParent);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    wh->sMyAid = 0;
    wh->sConnectBitmap = DWCi_MOV_WH_BITMAP_EMPTY;

    return TRUE;
}

static void DWCi_MOV_WH_StateOutStartParent(void *arg)
{
    WMStartParentCallback *cb = (WMStartParentCallback *)arg;
    const u16 target_bitmap = (u16)(1 << cb->aid);

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    switch (cb->state)
    {
    case WM_STATECODE_BEACON_SENT:
        break;

    case WM_STATECODE_CONNECTED:
        DWCi_MOV_WH_LOG("StartParent - new child (aid %x) connected\n", cb->aid);
        /* The application may refuse the child. */
        if (wh->sJudgeAcceptFunc != NULL)
        {
            if (!wh->sJudgeAcceptFunc(cb))
            {
                WMErrCode result;

                result = WM_Disconnect(NULL, cb->aid);
                if (result != WM_ERRCODE_OPERATING)
                {
                    DWCi_MOV_WH_SetError(result);
                    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
                }
                break;
            }
        }
        wh->sConnectBitmap |= target_bitmap;
        break;

    case WM_STATECODE_DISCONNECTED:
        DWCi_MOV_WH_LOG("StartParent - child (aid %x) disconnected\n", cb->aid);
        wh->sConnectBitmap &= ~target_bitmap;
        break;

    case WM_STATECODE_PARENT_START:
        if (!DWCi_MOV_WH_StateInStartParentMP())
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        break;

    default:
        DWCi_MOV_WH_LOG("unknown indicate, state = %d\n", cb->state);
    }
}

static BOOL DWCi_MOV_WH_StateInStartParentMP(void)
{
    WMErrCode result;

    if ((wh->sSysState == DWCi_MOV_WH_SYSSTATE_CONNECTED)
        || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING) || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_DATASHARING))
        return TRUE;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_CONNECTED);
    result = WM_StartMP(DWCi_MOV_WH_StateOutStartParentMP, (u16 *)wh->sRecvBuffer, (u16)wh->sRecvBufferSize,
                        (u16 *)wh->sSendBuffer, (u16)wh->sSendBufferSize, DWCi_MOV_WH_MP_FREQUENCY);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutStartParentMP(void *arg)
{
    WMStartMPCallback *cb = (WMStartMPCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    switch (cb->state)
    {
    case WM_STATECODE_MP_START:
        if (wh->sConnectMode == DWCi_MOV_WH_CONNECTMODE_KS_PARENT)
        {
            if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_CONNECTED)
            {
                if (!DWCi_MOV_WH_StateInStartParentKeyShare())
                {
                    DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInStartParentKeyShare failed\n");
                    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
                }
                return;
            }
            else if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING)
            {
                return;
            }
        }
        else if (wh->sConnectMode == DWCi_MOV_WH_CONNECTMODE_DS_PARENT)
        {
            WMErrCode result;
            u16 aidBitmap;

            aidBitmap = (u16)((1 << (DWCi_MOV_WH_CHILD_MAX + 1)) - 1);
            result = WM_StartDataSharing(&wh->sWMDataSharingInfo, DWCi_MOV_WH_DS_PORT, aidBitmap,
                                          DWCi_MOV_WH_DS_DATA_SIZE, TRUE);
            if (result != WM_ERRCODE_SUCCESS)
            {
                DWCi_MOV_WH_SetError(result);
                DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
                return;
            }
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_DATASHARING);
            return;
        }
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_CONNECTED);
        break;

    case WM_STATECODE_MPEND_IND:
        break;

    case WM_STATECODE_MP_IND:
    case WM_STATECODE_MPACK_IND:
    default:
        DWCi_MOV_WH_LOG("unknown indicate, state = %d\n", cb->state);
        break;
    }
}

/* ---- MP + key sharing */

static BOOL DWCi_MOV_WH_StateInStartParentKeyShare(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_KEYSHARING);

    result = WM_StartKeySharing(&wh->sWMKeySetBuf, DWCi_MOV_WH_DS_PORT);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static BOOL DWCi_MOV_WH_StateInEndParentKeyShare(void)
{
    WMErrCode result;

    result = WM_EndKeySharing(&wh->sWMKeySetBuf);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

/* ---- MP-PARENT -> IDLE */

static BOOL DWCi_MOV_WH_StateInEndParentMP(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_EndMP(DWCi_MOV_WH_StateOutEndParentMP);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutEndParentMP(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_Reset();
        return;
    }

    if (!DWCi_MOV_WH_StateInEndParent())
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInEndParent failed\n");
        DWCi_MOV_WH_Reset();
    }
}

static BOOL DWCi_MOV_WH_StateInEndParent(void)
{
    WMErrCode result;

    result = WM_EndParent(DWCi_MOV_WH_StateOutEndParent);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutEndParent(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);
}

/* ---- IDLE -> SCANNING -> CHILD: scan for the parent with this MAC address and connect to it */

BOOL DWCi_MOV_WH_ChildConnectAuto(int mode, const u8 *parentBssid, u16 channel)
{
    wh->sRecvBufferSize = DWCi_MOV_WH_CHILD_RECV_BUFFER_SIZE;
    wh->sSendBufferSize = DWCi_MOV_WH_CHILD_SEND_BUFFER_SIZE;

    DWCi_MOV_WH_LOG("recv buffer size = %d\n", wh->sRecvBufferSize);
    DWCi_MOV_WH_LOG("send buffer size = %d\n", wh->sSendBufferSize);

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_SCANNING);

    wh->sBssDesc.channel = 1;

    *(u16 *)(&wh->sScanParam.bssid[4]) = *(u16 *)(parentBssid + 4);
    *(u16 *)(&wh->sScanParam.bssid[2]) = *(u16 *)(parentBssid + 2);
    *(u16 *)(&wh->sScanParam.bssid[0]) = *(u16 *)(parentBssid);

    wh->sConnectMode = mode;

    wh->sScanCallback = NULL;
    wh->sChannelIndex = channel;
    wh->sScanParam.channel = 0;
    wh->sAutoConnectFlag = TRUE;

    if (!DWCi_MOV_WH_StateInStartScan())
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

void DWCi_MOV_WH_EnablePictoChatSearch(void)
{
    wh->sPictoCatchFlag = TRUE;
}

void DWCi_MOV_WH_DisablePictoChatSearch(void)
{
    wh->sPictoCatchFlag = FALSE;
}

/* ---- IDLE -> SCANNING */

BOOL DWCi_MOV_WH_StartScan(WHStartScanCallbackFunc callback, const u8 *macAddr, u16 channel)
{
    DWCi_MOV_WH_ASSERT(wh->sSysState != DWCi_MOV_WH_SYSSTATE_CONNECTED);

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_SCANNING);

    wh->sScanCallback = callback;
    wh->sChannelIndex = channel;
    wh->sScanParam.channel = 0;
    wh->sAutoConnectFlag = FALSE;

    *(u16 *)(&wh->sScanParam.bssid[4]) = *(u16 *)(macAddr + 4);
    *(u16 *)(&wh->sScanParam.bssid[2]) = *(u16 *)(macAddr + 2);
    *(u16 *)(&wh->sScanParam.bssid[0]) = *(u16 *)(macAddr);

    if (!DWCi_MOV_WH_StateInStartScan())
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

static BOOL DWCi_MOV_WH_StateInStartScan(void)
{
    WMErrCode result;
    u16 chanpat;

    DWCi_MOV_WH_ASSERT(wh->sSysState == DWCi_MOV_WH_SYSSTATE_SCANNING);

    chanpat = WM_GetAllowedChannel();

    if (chanpat == 0x8000)
    {
        DWCi_MOV_WH_SetError(WM_ERRCODE_ILLEGAL_STATE);
        return FALSE;
    }
    if (chanpat == 0)
    {
        DWCi_MOV_WH_SetError(DWCi_MOV_WH_ERRCODE_NO_RADIO);
        return FALSE;
    }

    if (wh->sChannelIndex == 0)
    {
        /* The next channel the console allows, round robin. */
        while (TRUE)
        {
            wh->sScanParam.channel++;
            if (wh->sScanParam.channel > 16)
                wh->sScanParam.channel = 1;

            if (chanpat & (0x0001 << (wh->sScanParam.channel - 1)))
                break;
        }
    }
    else
    {
        wh->sScanParam.channel = wh->sChannelIndex;
    }

    wh->sScanParam.maxChannelTime = WM_GetDispersionScanPeriod();
    wh->sScanParam.scanBuf = &wh->sBssDesc;
    result = WM_StartScan(DWCi_MOV_WH_StateOutStartScan, &wh->sScanParam);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutStartScan(void *arg)
{
    WMStartScanCallback *cb = (WMStartScanCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_SCANNING)
    {
        /* The scan was asked to end. */
        if (!DWCi_MOV_WH_StateInEndScan())
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    switch (cb->state)
    {
    case WM_STATECODE_SCAN_START:
        return;

    case WM_STATECODE_PARENT_NOT_FOUND:
        break;

    case WM_STATECODE_PARENT_FOUND:
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateOutStartScan : MAC=%02x%02x%02x%02x%02x%02x ",
                          cb->macAddress[0], cb->macAddress[1], cb->macAddress[2],
                          cb->macAddress[3], cb->macAddress[4], cb->macAddress[5]);

        DC_InvalidateRange(&wh->sBssDesc, sizeof(WMBssDesc));

        /* A PictoChat parent is reported whatever its game. */
        if (wh->sPictoCatchFlag)
        {
            if (CHT_IsPictochatParent(&wh->sBssDesc))
            {
                DWCi_MOV_WH_LOG("pictochat parent find\n");
                if (wh->sScanCallback != NULL)
                    (*wh->sScanCallback) (&wh->sBssDesc);
                break;
            }
        }

        /* Only a parent of this game that takes entries. */
        if (cb->gameInfoLength < 8 || cb->gameInfo.ggid != wh->sParentParam.ggid)
        {
            DWCi_MOV_WH_LOG("not my parent ggid \n");
            break;
        }
        if ((cb->gameInfo.attribute & (WM_ATTR_FLAG_ENTRY | WM_ATTR_FLAG_MB)) != WM_ATTR_FLAG_ENTRY)
        {
            DWCi_MOV_WH_LOG("not recieve entry\n");
            break;
        }

        DWCi_MOV_WH_LOG("parent find\n");

        if (wh->sScanCallback != NULL)
            (*wh->sScanCallback) (&wh->sBssDesc);

        if (wh->sAutoConnectFlag)
        {
            if (!DWCi_MOV_WH_StateInEndScan())
                DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
            return;
        }
        break;
    }

    if (!DWCi_MOV_WH_StateInStartScan())
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
}

/* ---- SCANNING -> IDLE */

BOOL DWCi_MOV_WH_EndScan(void)
{
    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_SCANNING)
        return FALSE;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);
    return TRUE;
}

static BOOL DWCi_MOV_WH_StateInEndScan(void)
{
    WMErrCode result;

    result = WM_EndScan(DWCi_MOV_WH_StateOutEndScan);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutEndScan(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);

    if (!wh->sAutoConnectFlag)
        return;

    if (wh->sChildWEPKeyGenerator != NULL)
    {
        if (!DWCi_MOV_WH_StateInSetChildWEPKey())
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
    }
    else
    {
        if (!DWCi_MOV_WH_StateInStartChild())
        {
            DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateOutEndScan : startchild failed\n");
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        }
    }
}

/* ---- IDLE -> CHILD -> MP-CHILD */

static BOOL DWCi_MOV_WH_StateInSetChildWEPKey(void)
{
    u16 wepmode;
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    wepmode = (*wh->sChildWEPKeyGenerator) (wh->sWEPKey, &wh->sBssDesc);
    result = WM_SetWEPKey(DWCi_MOV_WH_StateOutSetChildWEPKey, wepmode, wh->sWEPKey);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutSetChildWEPKey(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    if (!DWCi_MOV_WH_StateInStartChild())
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateOutSetChildWEPKey : startchild failed\n");
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
    }
}

static BOOL DWCi_MOV_WH_StateInStartChild(void)
{
    WMErrCode result;

    if ((wh->sSysState == DWCi_MOV_WH_SYSSTATE_CONNECTED)
        || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING) || (wh->sSysState == DWCi_MOV_WH_SYSSTATE_DATASHARING))
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInStartChild : already connected?\n");
        return TRUE;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_StartConnectEx(DWCi_MOV_WH_StateOutStartChild, &wh->sBssDesc, NULL, TRUE,
                               (u16)(wh->sChildWEPKeyGenerator != NULL ? WM_AUTHMODE_SHARED_KEY : WM_AUTHMODE_OPEN_SYSTEM));
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutStartChild(void *arg)
{
    WMStartConnectCallback *cb = (WMStartConnectCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);

        if (cb->errcode == WM_ERRCODE_OVER_MAX_ENTRY)
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        else if (cb->errcode == WM_ERRCODE_NO_ENTRY)
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        else if (cb->errcode == WM_ERRCODE_FAILED)
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_CONNECT_FAIL);
        else
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    if (cb->state == WM_STATECODE_BEACON_LOST)
        return;

    if (cb->state == WM_STATECODE_CONNECTED)
    {
        DWCi_MOV_WH_LOG("Connect to Parent\n");
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_CONNECTED);
        if (!DWCi_MOV_WH_StateInStartChildMP())
        {
            DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInStartChildMP failed\n");
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);
            return;
        }
        wh->sMyAid = cb->aid;
        return;
    }
    else if (cb->state == WM_STATECODE_CONNECT_START)
    {
        return;
    }
    else if (cb->state == WM_STATECODE_DISCONNECTED)
    {
        DWCi_MOV_WH_LOG("Disconnected from Parent\n");
        DWCi_MOV_WH_SetError(DWCi_MOV_WH_ERRCODE_DISCONNECTED);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    DWCi_MOV_WH_LOG("unknown state %d, %s\n", cb->state, DWCi_MOV_WH_GetWMStateCodeName(cb->state));
    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
}

static BOOL DWCi_MOV_WH_StateInStartChildMP(void)
{
    WMErrCode result;

    result = WM_StartMP(DWCi_MOV_WH_StateOutStartChildMP, (u16 *)wh->sRecvBuffer, (u16)wh->sRecvBufferSize,
                        (u16 *)wh->sSendBuffer, (u16)wh->sSendBufferSize, DWCi_MOV_WH_MP_FREQUENCY);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutStartChildMP(void *arg)
{
    WMStartMPCallback *cb = (WMStartMPCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        /* A lost frame is not an error of the session. */
        if (cb->errcode == WM_ERRCODE_SEND_FAILED)
            return;
        else if (cb->errcode == WM_ERRCODE_TIMEOUT)
            return;
        else if (cb->errcode == WM_ERRCODE_INVALID_POLLBITMAP)
            return;

        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_Reset();
        return;
    }

    switch (cb->state)
    {
    case WM_STATECODE_MP_START:
        if (wh->sConnectMode == DWCi_MOV_WH_CONNECTMODE_KS_CHILD)
        {
            if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING)
                return;

            if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_CONNECTED)
            {
                if (!DWCi_MOV_WH_StateInStartChildKeyShare())
                {
                    DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInStartChildKeyShare failed\n");
                    DWCi_MOV_WH_Finalize();
                }
                return;
            }
        }
        else if (wh->sConnectMode == DWCi_MOV_WH_CONNECTMODE_DS_CHILD)
        {
            WMErrCode result;
            u16 aidBitmap;

            aidBitmap = (u16)((1 << (DWCi_MOV_WH_CHILD_MAX + 1)) - 1);
            result = WM_StartDataSharing(&wh->sWMDataSharingInfo, DWCi_MOV_WH_DS_PORT, aidBitmap,
                                          DWCi_MOV_WH_DS_DATA_SIZE, TRUE);
            if (result != WM_ERRCODE_SUCCESS)
            {
                DWCi_MOV_WH_SetError(result);
                DWCi_MOV_WH_Finalize();
                return;
            }
            DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateOutStartChildMP : WM_StartDataSharing OK\n");
            DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_DATASHARING);
            return;
        }
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_CONNECTED);
        break;

    case WM_STATECODE_MP_IND:
        break;

    case WM_STATECODE_MPACK_IND:
        break;

    case WM_STATECODE_MPEND_IND:
    default:
        DWCi_MOV_WH_LOG("unknown indicate, state = %d\n", cb->state);
        break;
    }
}

static BOOL DWCi_MOV_WH_StateInStartChildKeyShare(void)
{
    WMErrCode result;

    if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_KEYSHARING)
        return TRUE;

    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_CONNECTED)
        return FALSE;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_KEYSHARING);
    result = WM_StartKeySharing(&wh->sWMKeySetBuf, DWCi_MOV_WH_DS_PORT);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static BOOL DWCi_MOV_WH_StateInEndChildKeyShare(void)
{
    WMErrCode result;

    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_KEYSHARING)
        return FALSE;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);
    result = WM_EndKeySharing(&wh->sWMKeySetBuf);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

/* ---- MP-CHILD -> IDLE */

static BOOL DWCi_MOV_WH_StateInEndChildMP(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_EndMP(DWCi_MOV_WH_StateOutEndChildMP);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutEndChildMP(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_Finalize();
        return;
    }

    if (!DWCi_MOV_WH_StateInEndChild())
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
}

static BOOL DWCi_MOV_WH_StateInEndChild(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_Disconnect(DWCi_MOV_WH_StateOutEndChild, 0);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_Reset();
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutEndChild(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);
}

/* ---- X -> IDLE */

static BOOL DWCi_MOV_WH_StateInReset(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_Reset(DWCi_MOV_WH_StateOutReset);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutReset(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);
}

/* ---- MP data */

static BOOL DWCi_MOV_WH_StateInSetMPData(void *data, u16 size, WHSendCallbackFunc callback)
{
    WMErrCode result;

    DC_FlushRange(wh->sSendBuffer, (u32)wh->sSendBufferSize);
    result = WM_SetMPDataToPortEx(DWCi_MOV_WH_StateOutSetMPData, (void *)callback, data, size, 0xffff,
                                  DWCi_MOV_WH_DATA_PORT, DWCi_MOV_WH_DATA_PRIO);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StateInSetMPData failed - %s\n", DWCi_MOV_WH_GetWMErrCodeName(result));
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutSetMPData(void *arg)
{
    WMPortSendCallback *cb = (WMPortSendCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS && cb->errcode != WM_ERRCODE_SEND_FAILED)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    if (cb->arg != NULL)
        (*(WHSendCallbackFunc)cb->arg) (cb->errcode == WM_ERRCODE_SUCCESS);
}

static void DWCi_MOV_WH_PortReceiveCallback(void *arg)
{
    WMPortRecvCallback *cb = (WMPortRecvCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        return;
    }

    if (wh->sReceiverFunc != NULL)
    {
        if (cb->state == WM_STATECODE_PORT_RECV)
            (*wh->sReceiverFunc) (cb->aid, cb->data, cb->length);
        else if (cb->state == WM_STATECODE_DISCONNECTED)
            (*wh->sReceiverFunc) (cb->aid, NULL, 0);
    }
}

static void DWCi_MOV_WH_StateOutEnd(void *arg)
{
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_FATAL);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_STOP);
}

/* ---- setters and getters */

void DWCi_MOV_WH_SetGgid(u32 ggid)
{
    wh->sParentParam.ggid = ggid;
}

void DWCi_MOV_WH_SetUserGameInfo(u16 *userGameInfo, u16 length)
{
    wh->sParentParam.userGameInfo = userGameInfo;
    wh->sParentParam.userGameInfoLength = length;
}

void DWCi_MOV_WH_SetLogFunction(void (*func)(u32 level, const char *fmt, ...))
{
    u32 enabled = OS_DisableInterrupts();
    wh_trace = func;
    (void)OS_RestoreInterrupts(enabled);
}

int DWCi_MOV_WH_ReadSignalLevel(void)
{
    return WM_GetLinkLevel();
}

u16 DWCi_MOV_WH_FindUsableChannels(void)
{
    return WM_GetAllowedChannel();
}

u16 DWCi_MOV_WH_GetBitmap(void)
{
    return wh->sConnectBitmap;
}

int DWCi_MOV_WH_GetSystemState(void)
{
    return wh->sSysState;
}

int DWCi_MOV_WH_GetSessionKind(void)
{
    return wh->sConnectMode;
}

int DWCi_MOV_WH_GetErrorCode(void)
{
    return wh->sErrCode;
}

void DWCi_MOV_WH_LogParent(WMBssDesc *info)
{
#pragma unused(info)
}

/* ---- channel measuring: the channel with the lowest use rate, a random one of several */

BOOL DWCi_MOV_WH_StartMeasureChannel(void)
{
#define MAX_RATIO 100
    u16 result;
    u8 macAddr[6];

    OS_GetMacAddress(macAddr);
    SEED_RANDOM(OS_GetVBlankCount() + *(u16 *)&macAddr[0] + *(u16 *)&macAddr[2] + *(u16 *)&macAddr[4]);
    NEXT_RANDOM();

    wh->sChannel = 0;
    wh->sChannelBusyRatio = MAX_RATIO + 1;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = DWCi_MOV_WH_StateInMeasureChannel(1);
    if (result == DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL)
    {
        DWCi_MOV_WH_SetError(DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
#undef MAX_RATIO
}

static u16 DWCi_MOV_WH_StateInMeasureChannel(u16 channel)
{
    u16 allowedChannel;
    u16 result;

    allowedChannel = WM_GetAllowedChannel();

    if (allowedChannel == 0x8000)
    {
        DWCi_MOV_WH_SetError(WM_ERRCODE_ILLEGAL_STATE);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return WM_ERRCODE_ILLEGAL_STATE;
    }
    if (allowedChannel == 0)
    {
        DWCi_MOV_WH_SetError(DWCi_MOV_WH_ERRCODE_NO_RADIO);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL;
    }

    while (((1 << (channel - 1)) & allowedChannel) == 0)
    {
        channel++;
        if (channel > 16)
            return DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL;
    }

    result = WHi_MeasureChannel(DWCi_MOV_WH_StateOutMeasureChannel, channel);
    return result;
}

static void DWCi_MOV_WH_StateOutMeasureChannel(void *arg)
{
    u16 channel;
    WMMeasureChannelCallback *cb = (WMMeasureChannelCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }

    DWCi_MOV_WH_LOG("channel %d bratio = %x\n", cb->channel, cb->ccaBusyRatio);

    channel = cb->channel;

    /* Keep the channels with the lowest use rate. */
    if (wh->sChannelBusyRatio > cb->ccaBusyRatio)
    {
        wh->sChannelBusyRatio = cb->ccaBusyRatio;
        wh->sChannelBitmap = (u16)(1 << (channel - 1));
    }
    else if (wh->sChannelBusyRatio == cb->ccaBusyRatio)
    {
        wh->sChannelBitmap |= 1 << (channel - 1);
    }

    /* The result reuses channel, as in retail. */
    channel = DWCi_MOV_WH_StateInMeasureChannel(++channel);
    if (channel == DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_MEASURECHANNEL);
        return;
    }
    if (channel != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return;
    }
}

static WMErrCode WHi_MeasureChannel(WMCallbackFunc func, u16 channel)
{
    return WM_MeasureChannel(func, DWCi_MOV_WH_MEASURE_CS_OR_ED, DWCi_MOV_WH_MEASURE_ED_THRESHOLD, channel,
                             DWCi_MOV_WH_MEASURE_TIME);
}

u16 DWCi_MOV_WH_GetMeasureChannel(void)
{
    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_MEASURECHANNEL)
        OS_Terminate();

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);
    wh->sChannel = (u16)SelectChannel(wh->sChannelBitmap);
    DWCi_MOV_WH_LOG("decided channel = %d\n", wh->sChannel);
    return wh->sChannel;
}

static s16 SelectChannel(u16 bitmap)
{
    s16 i;
    s16 channel = 0;
    u16 num = 0;
    u16 select;

    for (i = 0; i < 16; i++)
    {
        if (bitmap & (1 << i))
        {
            channel = (s16)(i + 1);
            num++;
        }
    }

    if (num <= 1)
        return channel;

    /* Several channels are equally quiet: pick one at random. */
    select = (u16)(((NEXT_RANDOM() & 0xFF) * num) / 0x100);

    channel = 1;
    for (i = 0; i < 16; i++)
    {
        if (bitmap & 1)
        {
            if (select == 0)
                return (s16)(i + 1);
            select--;
        }
        bitmap >>= 1;
    }

    return 0;
}

/* ---- initialize */

BOOL DWCi_MOV_WH_Initialize(void)
{
    wh->sRecvBufferSize = 0;
    wh->sSendBufferSize = 0;

    wh->sReceiverFunc = NULL;
    wh->sMyAid = 0;
    wh->sConnectBitmap = DWCi_MOV_WH_BITMAP_EMPTY;
    wh->sErrCode = WM_ERRCODE_SUCCESS;

    wh->sParentParam.userGameInfo = NULL;
    wh->sParentParam.userGameInfoLength = 0;

    wh->sJudgeAcceptFunc = NULL;

    if (!DWCi_MOV_WH_StateInInitialize())
        return FALSE;

    return TRUE;
}

static void DWCi_MOV_WH_IndicateHandler(void *arg)
{
    WMIndCallback *cb = (WMIndCallback *)arg;

    if (cb->errcode == WM_ERRCODE_FIFO_ERROR)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        OS_Terminate();
    }
}

static BOOL DWCi_MOV_WH_StateInInitialize(void)
{
    WMErrCode result;

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    result = WM_Initialize(&wh->sWmBuffer, DWCi_MOV_WH_StateOutInitialize, DWCi_MOV_WH_DMA_NO);
    if (result != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_FATAL);
        return FALSE;
    }

    return TRUE;
}

static void DWCi_MOV_WH_StateOutInitialize(void *arg)
{
    WMErrCode result;
    WMCallback *cb = (WMCallback *)arg;

    if (cb->errcode != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(cb->errcode);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_FATAL);
        return;
    }

    result = WM_SetIndCallback(DWCi_MOV_WH_IndicateHandler);
    if (result != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(result);
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_FATAL);
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_IDLE);
}

/* ---- connecting */

BOOL DWCi_MOV_WH_ParentConnect(int mode, u16 tgid, u16 channel)
{
    DWCi_MOV_WH_ASSERT(wh->sSysState == DWCi_MOV_WH_SYSSTATE_IDLE);

    wh->sRecvBufferSize = DWCi_MOV_WH_PARENT_RECV_BUFFER_SIZE;
    wh->sSendBufferSize = DWCi_MOV_WH_PARENT_SEND_BUFFER_SIZE;

    DWCi_MOV_WH_LOG("recv buffer size = %d\n", wh->sRecvBufferSize);
    DWCi_MOV_WH_LOG("send buffer size = %d\n", wh->sSendBufferSize);

    wh->sConnectMode = mode;
    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    wh->sParentParam.tgid = tgid;
    wh->sParentParam.channel = channel;
    wh->sParentParam.beaconPeriod = WM_GetDispersionBeaconPeriod();
    wh->sParentParam.parentMaxSize = DWCi_MOV_WH_PARENT_MAX_SIZE;
    wh->sParentParam.childMaxSize = DWCi_MOV_WH_CHILD_MAX_SIZE;
    wh->sParentParam.maxEntry = DWCi_MOV_WH_CHILD_MAX;
    wh->sParentParam.CS_Flag = 0;
    wh->sParentParam.multiBootFlag = 0;
    wh->sParentParam.entryFlag = 1;
    wh->sParentParam.KS_Flag = (u16)((mode == DWCi_MOV_WH_CONNECTMODE_KS_PARENT) ? TRUE : FALSE);

    switch (mode)
    {
    case DWCi_MOV_WH_CONNECTMODE_MP_PARENT:
    case DWCi_MOV_WH_CONNECTMODE_KS_PARENT:
    case DWCi_MOV_WH_CONNECTMODE_DS_PARENT:
        return DWCi_MOV_WH_StateInSetParentParam();
    default:
        DWCi_MOV_WH_LOG("unknown connect mode %d\n", mode);
        break;
    }

    return FALSE;
}

BOOL DWCi_MOV_WH_ChildConnect(int mode, WMBssDesc *bssDesc)
{
    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_IDLE)
        OS_Terminate();

    wh->sRecvBufferSize = DWCi_MOV_WH_CHILD_RECV_BUFFER_SIZE;
    wh->sSendBufferSize = DWCi_MOV_WH_CHILD_SEND_BUFFER_SIZE;

    DWCi_MOV_WH_LOG("recv buffer size = %d\n", wh->sRecvBufferSize);
    DWCi_MOV_WH_LOG("send buffer size = %d\n", wh->sSendBufferSize);

    wh->sConnectMode = mode;
    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    switch (mode)
    {
    case DWCi_MOV_WH_CONNECTMODE_MP_CHILD:
    case DWCi_MOV_WH_CONNECTMODE_KS_CHILD:
    case DWCi_MOV_WH_CONNECTMODE_DS_CHILD:
        MI_CpuCopy8(bssDesc, &wh->sBssDesc, sizeof(WMBssDesc));
        DC_FlushRange(&wh->sBssDesc, sizeof(WMBssDesc));
        if (wh->sChildWEPKeyGenerator != NULL)
            return DWCi_MOV_WH_StateInSetChildWEPKey();
        else
            return DWCi_MOV_WH_StateInStartChild();
    default:
        DWCi_MOV_WH_LOG("unknown connect mode %d\n", mode);
        break;
    }

    return FALSE;
}

void DWCi_MOV_WH_SetJudgeAcceptFunc(WHJudgeAcceptFunc func)
{
    wh->sJudgeAcceptFunc = func;
}

/* ---- MP data */

void DWCi_MOV_WH_SetReceiver(WHReceiverFunc receiver)
{
    wh->sReceiverFunc = receiver;
    if (WM_SetPortCallback(DWCi_MOV_WH_DATA_PORT, DWCi_MOV_WH_PortReceiveCallback, NULL) != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        DWCi_MOV_WH_LOG("WM not Initialized\n");
    }
}

BOOL DWCi_MOV_WH_SendData(void *data, u16 size, WHSendCallbackFunc callback)
{
    return DWCi_MOV_WH_StateInSetMPData(data, size, callback);
}

/* ---- key sharing */

BOOL DWCi_MOV_WH_ReadSharedKeys(WMKeySet *keys)
{
    WMErrCode result;

    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_KEYSHARING)
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_ReadSharedKeys failed (invalid system state)\n");
        return FALSE;
    }

    if ((wh->sConnectMode != DWCi_MOV_WH_CONNECTMODE_KS_CHILD)
        && (wh->sConnectMode != DWCi_MOV_WH_CONNECTMODE_KS_PARENT))
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_ReadSharedKeys failed (invalid connect mode)\n");
        return FALSE;
    }

    result = WM_GetKeySet(&wh->sWMKeySetBuf, keys);
    if (result != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

/* ---- data sharing */

u16 *DWCi_MOV_WH_GetSharedDataAdr(u16 aid)
{
    return WM_GetSharedDataAddress(&wh->sWMDataSharingInfo, &wh->sDataSet, aid);
}

BOOL DWCi_MOV_WH_StepDS(void *data)
{
    WMErrCode result;

    result = WM_StepDataSharing(&wh->sWMDataSharingInfo, (const u16 *)data, &wh->sDataSet);

    if (result == WM_ERRCODE_NO_CHILD)
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StepDataSharing - Warning No Child\n");
        return FALSE;
    }

    if (result == WM_ERRCODE_NO_DATASET)
    {
        DWCi_MOV_WH_LOG("DWCi_MOV_WH_StepDataSharing - Warning No DataSet\n");
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    if (result != WM_ERRCODE_SUCCESS)
    {
        DWCi_MOV_WH_SetError(result);
        return FALSE;
    }

    return TRUE;
}

/* ---- ending */

void DWCi_MOV_WH_Reset(void)
{
    if (!DWCi_MOV_WH_StateInReset())
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_FATAL);
}

void DWCi_MOV_WH_Finalize(void)
{
    if (wh->sSysState == DWCi_MOV_WH_SYSSTATE_IDLE)
    {
        DWCi_MOV_WH_LOG("already DWCi_MOV_WH_SYSSTATE_IDLE\n");
        return;
    }

    DWCi_MOV_WH_LOG("DWCi_MOV_WH_Finalize, state = %d\n", wh->sSysState);

    if ((wh->sSysState != DWCi_MOV_WH_SYSSTATE_KEYSHARING)
        && (wh->sSysState != DWCi_MOV_WH_SYSSTATE_DATASHARING) && (wh->sSysState != DWCi_MOV_WH_SYSSTATE_CONNECTED))
    {
        /* Not connected: reset. */
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);
        DWCi_MOV_WH_Reset();
        return;
    }

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);

    switch (wh->sConnectMode)
    {
    case DWCi_MOV_WH_CONNECTMODE_KS_CHILD:
        if (!DWCi_MOV_WH_StateInEndChildKeyShare())
            DWCi_MOV_WH_Reset();
        break;

    case DWCi_MOV_WH_CONNECTMODE_MP_CHILD:
    case DWCi_MOV_WH_CONNECTMODE_DS_CHILD:
        if (!DWCi_MOV_WH_StateInEndChildMP())
            DWCi_MOV_WH_Reset();
        break;

    case DWCi_MOV_WH_CONNECTMODE_KS_PARENT:
        if (!DWCi_MOV_WH_StateInEndParentKeyShare())
            DWCi_MOV_WH_Reset();
        break;

    case DWCi_MOV_WH_CONNECTMODE_MP_PARENT:
    case DWCi_MOV_WH_CONNECTMODE_DS_PARENT:
        if (!DWCi_MOV_WH_StateInEndParentMP())
            DWCi_MOV_WH_Reset();
        break;
    }
}

BOOL DWCi_MOV_WH_End(void)
{
    if (wh->sSysState != DWCi_MOV_WH_SYSSTATE_IDLE)
        OS_Terminate();

    DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_BUSY);
    if (WM_End(DWCi_MOV_WH_StateOutEnd) != WM_ERRCODE_OPERATING)
    {
        DWCi_MOV_WH_ChangeSysState(DWCi_MOV_WH_SYSSTATE_ERROR);
        return FALSE;
    }

    return TRUE;
}

u16 DWCi_MOV_WH_GetCurrentAid(void)
{
    return wh->sMyAid;
}

void DWCi_MOV_WH_SetParentKeyMaker(WHParentWEPKeyGeneratorFunc func)
{
    wh->sParentWEPKeyGenerator = func;
}

void DWCi_MOV_WH_SetChildKeyMaker(WHChildWEPKeyGeneratorFunc func)
{
    wh->sChildWEPKeyGenerator = func;
}
