/* dwc_mov_wh.h: DWC's copy of NitroSDK's wireless helper (build/demos/wireless_shared/wh/wh.h), the local-wireless
 * (WM) session the Wi-Fi setup utility's transfer of the Wi-Fi settings runs over. Every SDK WH_ name is renamed
 * DWCi_MOV_WH_; the file statics of the SDK's wh.c live in a work area the caller hands DWCi_MOV_WH_MemInit
 * (WirelessSessionWork). */
#ifndef DWC_MOV_WH_H_
#define DWC_MOV_WH_H_

#include <nitro.h>
#include "dwc_mov_session.h"

/* the session states (the names are the texts DWCi_MOV_WH_ChangeSysState traces) */
enum
{
    DWCi_MOV_WH_SYSSTATE_STOP,
    DWCi_MOV_WH_SYSSTATE_IDLE,
    DWCi_MOV_WH_SYSSTATE_SCANNING,
    DWCi_MOV_WH_SYSSTATE_BUSY,
    DWCi_MOV_WH_SYSSTATE_CONNECTED,
    DWCi_MOV_WH_SYSSTATE_DATASHARING,
    DWCi_MOV_WH_SYSSTATE_KEYSHARING,
    DWCi_MOV_WH_SYSSTATE_MEASURECHANNEL,
    DWCi_MOV_WH_SYSSTATE_CONNECT_FAIL,
    DWCi_MOV_WH_SYSSTATE_ERROR,
    DWCi_MOV_WH_SYSSTATE_FATAL,
    DWCi_MOV_WH_SYSSTATE_COUNT
};

/* the connection modes: plain MP, MP with key sharing, MP with data sharing */
enum
{
    DWCi_MOV_WH_CONNECTMODE_MP_PARENT,
    DWCi_MOV_WH_CONNECTMODE_MP_CHILD,
    DWCi_MOV_WH_CONNECTMODE_KS_PARENT,
    DWCi_MOV_WH_CONNECTMODE_KS_CHILD,
    DWCi_MOV_WH_CONNECTMODE_DS_PARENT,
    DWCi_MOV_WH_CONNECTMODE_DS_CHILD,
    DWCi_MOV_WH_CONNECTMODE_COUNT
};

/* the helper's own error codes, after WMErrCode's */
enum
{
    DWCi_MOV_WH_ERRCODE_DISCONNECTED = WM_ERRCODE_MAX,
    DWCi_MOV_WH_ERRCODE_PARENT_NOT_FOUND,
    DWCi_MOV_WH_ERRCODE_NO_RADIO,
    DWCi_MOV_WH_ERRCODE_LOST_PARENT,
    DWCi_MOV_WH_ERRCODE_NOMORE_CHANNEL,
    DWCi_MOV_WH_ERRCODE_END
};

#define DWCi_MOV_WH_BITMAP_EMPTY 1      /* the connection bitmap with only the parent (aid 0) */

#define DWCi_MOV_WH_PARENT_RECV_BUFFER_SIZE \
    WM_SIZE_MP_PARENT_RECEIVE_BUFFER(DWCi_MOV_WH_CHILD_MAX_SIZE, DWCi_MOV_WH_CHILD_MAX, FALSE)
#define DWCi_MOV_WH_PARENT_SEND_BUFFER_SIZE WM_SIZE_MP_PARENT_SEND_BUFFER(DWCi_MOV_WH_PARENT_MAX_SIZE, FALSE)
#define DWCi_MOV_WH_CHILD_RECV_BUFFER_SIZE  WM_SIZE_MP_CHILD_RECEIVE_BUFFER(DWCi_MOV_WH_PARENT_MAX_SIZE, FALSE)
#define DWCi_MOV_WH_CHILD_SEND_BUFFER_SIZE  WM_SIZE_MP_CHILD_SEND_BUFFER(DWCi_MOV_WH_CHILD_MAX_SIZE, FALSE)

typedef void (*WHReceiverFunc)(u16 aid, u16 *data, u16 size);
typedef BOOL (*WHJudgeAcceptFunc)(WMStartParentCallback *arg);
typedef void (*WHStartScanCallbackFunc)(WMBssDesc *bssDesc);
typedef void (*WHSendCallbackFunc)(BOOL result);
typedef u16 (*WHParentWEPKeyGeneratorFunc)(u16 *wepkey, const WMParentParam *parentParam);
typedef u16 (*WHChildWEPKeyGeneratorFunc)(u16 *wepkey, const WMBssDesc *bssDesc);

typedef struct
{
    WMParentParam sParentParam ATTRIBUTE_ALIGN(32);
    int sSysState;
    int sConnectMode;
    WHReceiverFunc sReceiverFunc;
    WHJudgeAcceptFunc sJudgeAcceptFunc;
    u16 sMyAid;
    u16 sConnectBitmap;                 /* the machines connected, one bit per aid */
    int sErrCode;
    u32 sRand;                          /* the random number SelectChannel draws from */
    u16 sChannel;
    u16 sChannelBusyRatio;              /* the lowest use rate measured */
    u16 sChannelBitmap;                 /* the channels measured at that rate */
    u8 sWmBuffer[WM_SYSTEM_BUF_SIZE] ATTRIBUTE_ALIGN(32);
    u8 sSendBuffer[MATH_MAX(DWCi_MOV_WH_PARENT_SEND_BUFFER_SIZE, DWCi_MOV_WH_CHILD_SEND_BUFFER_SIZE)] ATTRIBUTE_ALIGN(32);
    u8 sRecvBuffer[MATH_MAX(DWCi_MOV_WH_PARENT_RECV_BUFFER_SIZE, DWCi_MOV_WH_CHILD_RECV_BUFFER_SIZE)] ATTRIBUTE_ALIGN(32);
    s32 sSendBufferSize;
    s32 sRecvBufferSize;
    WMBssDesc sBssDesc ATTRIBUTE_ALIGN(32);
    WMScanParam sScanParam ATTRIBUTE_ALIGN(32);
    WHStartScanCallbackFunc sScanCallback;
    u16 sChannelIndex;                  /* the channel to scan, 0 for every allowed one in turn */
    u16 sAutoConnectFlag;               /* connect to the parent the scan finds */
    BOOL sPictoCatchFlag;               /* report PictoChat parents too */
    WHParentWEPKeyGeneratorFunc sParentWEPKeyGenerator;
    WHChildWEPKeyGeneratorFunc sChildWEPKeyGenerator;
    u16 sWEPKey[20 / sizeof(u16)] ATTRIBUTE_ALIGN(32);
    WMDataSharingInfo sWMDataSharingInfo ATTRIBUTE_ALIGN(32);
    WMDataSet sDataSet ATTRIBUTE_ALIGN(32);
    WMKeySetBuf sWMKeySetBuf ATTRIBUTE_ALIGN(32);
} WirelessSessionWork;

void DWCi_MOV_WH_MemInit(void *mw);
BOOL DWCi_MOV_WH_ChildConnectAuto(int mode, const u8 *parentBssid, u16 channel);
void DWCi_MOV_WH_EnablePictoChatSearch(void);
void DWCi_MOV_WH_DisablePictoChatSearch(void);
BOOL DWCi_MOV_WH_StartScan(WHStartScanCallbackFunc callback, const u8 *macAddr, u16 channel);
BOOL DWCi_MOV_WH_EndScan(void);
void DWCi_MOV_WH_SetGgid(u32 ggid);
void DWCi_MOV_WH_SetUserGameInfo(u16 *userGameInfo, u16 length);
void DWCi_MOV_WH_SetLogFunction(void (*func)(u32 level, const char *fmt, ...));
int DWCi_MOV_WH_ReadSignalLevel(void);
u16 DWCi_MOV_WH_FindUsableChannels(void);
u16 DWCi_MOV_WH_GetBitmap(void);
int DWCi_MOV_WH_GetSystemState(void);
int DWCi_MOV_WH_GetSessionKind(void);
int DWCi_MOV_WH_GetErrorCode(void);
void DWCi_MOV_WH_LogParent(WMBssDesc *info);
BOOL DWCi_MOV_WH_StartMeasureChannel(void);
u16 DWCi_MOV_WH_GetMeasureChannel(void);
BOOL DWCi_MOV_WH_Initialize(void);
BOOL DWCi_MOV_WH_ParentConnect(int mode, u16 tgid, u16 channel);
BOOL DWCi_MOV_WH_ChildConnect(int mode, WMBssDesc *bssDesc);
void DWCi_MOV_WH_SetJudgeAcceptFunc(WHJudgeAcceptFunc func);
void DWCi_MOV_WH_SetReceiver(WHReceiverFunc receiver);
BOOL DWCi_MOV_WH_SendData(void *data, u16 size, WHSendCallbackFunc callback);
BOOL DWCi_MOV_WH_ReadSharedKeys(WMKeySet *keys);
u16 *DWCi_MOV_WH_GetSharedDataAdr(u16 aid);
BOOL DWCi_MOV_WH_StepDS(void *data);
void DWCi_MOV_WH_Reset(void);
void DWCi_MOV_WH_Finalize(void);
BOOL DWCi_MOV_WH_End(void);
u16 DWCi_MOV_WH_GetCurrentAid(void);
void DWCi_MOV_WH_SetParentKeyMaker(WHParentWEPKeyGeneratorFunc func);
void DWCi_MOV_WH_SetChildKeyMaker(WHChildWEPKeyGeneratorFunc func);

#endif
