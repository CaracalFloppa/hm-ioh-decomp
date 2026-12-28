/* atermset.c: NEC's AtermStation automatic setup for the DS (overlay 6): a thread that finds an Aterm access
 * point in its setup mode, joins it, receives its wireless settings over the sealed exchange of
 * aterm_exchange.c and hands them to the setup utility. Library code, one unity build: this file includes
 * NEC's access point client (aterm_wireless.c), its network side (aterm_connect.c), the exchange
 * (aterm_exchange.c), the AES key wrap (aterm_key_unwrap.c), the public-domain Rijndael reference
 * (rijndael-alg-fst.c) and RSA's MD5 (md5.c).
 *
 * The game's link dropped ATERMi_ApConfigReportVersion. Built with the SDK's `-char signed` as Thumb code. */
#include <nitro.h>
#include <nitroWiFi.h>
#include <string.h>

#include "atermset.h"
#include "aterm_protocol.h"
#include "aterm_wireless.h"
#include "rijndael-alg-fst.h"


static u32 GetTickCount(void);
static void *Calloc(u32 count, u32 size);
static void Free(void *ptr);
static int PutHex(char *lpwrite, char ch);
static int PutMac(char *lpwrite, char *lps);
static void SendNotify(void);
static int keywrap_encrypt(char *dest, char *src, u32 buflen, char *keyptr, u32 keylen);
static int keywrap_decrypt(char *dest, char *src, u32 buflen, char *keyptr, u32 keylen);
static void MD5Encode(u8 *digest, u8 *psrc, int srclen);

typedef enum
{
    ATERM_PHASE_START = 0,
    ATERM_PHASE_FIND_AP,
    ATERM_PHASE_JOIN_AP,
    ATERM_PHASE_OPEN_SOCKET,
    ATERM_PHASE_AWAIT_SEARCH,
    ATERM_PHASE_ANSWER_SEARCH,
    ATERM_PHASE_AWAIT_KEY_SEED,
    ATERM_PHASE_CONFIRM_KEY_SEED,
    ATERM_PHASE_AWAIT_PROFILE,
    ATERM_PHASE_CONFIRM_PROFILE,
    ATERM_PHASE_DONE
} AtermPhase;
static void *soAlloc(u32, s32 size);
static void soFree(u32, void *ptr, s32 size);
static void (*gAtermFree)(void *);
static int gAtermApState;
static void (*apci_user_callback)(int, void *);
static void (*gAtermNotify)(ATERMApConfigState *);
static WCMConfig *apci_IWConfig;
static u8 *apci_Wep;
static u32 apci_search_option;
static u8 apci_bssid_buf[6];
static u8 FrameData[2048];
static u8 *apci_bssid_ptr;
static u8 apci_essid_buf[32];
static BOOL bSO_Startup;
static WMBssDesc *ap_list;
static int event_buf[4];
static int event_set_ptr;
static int event_get_ptr;
static int gMaxApList;
static u8 gAPMac[6];
static u8 gAPSSID[34];
static AtermPhase AutoPhase;
static u8 ElementData[2048];
static int cbFrameData;
static WS_11G_PROFILE_DATA AutoProfile;
static u8 aKeySource[32];
static u8 aMacEncKey[16];
static u8 btAutoResult;
static int bInitAtermApNetwork = 0;
static OSThread gAtermThread = {0};
static u32 gAtermApTimeout = 0xffffffff;
static int gAtermApResult = 0;
static int gMaxBssIdList = 64;
static ATERMApConfigParam gAtermApConfigParam = {0};
static void *(*gAtermAlloc)(u32) = 0;
static BOOL bAtermApCanceled = 0;
static u32 gThreadStackSize = 0x800;
static u64 *gThreadStack = 0;
static int gAtermThreadId = 0;
static u8 *apc_work = 0;
static WMBssDesc *apci_wmbssdesc = 0;
static u8 *apci_essid_ptr = 0;
static u8 *apci_IWBuffer = 0;
static ApcState apci_state = 0;
static u32 apci_connect_option = 0;
static u8 btAdapterMAC[6] = {0};
static BOOL bApConnect = 0;
static u8 *clientAllocation = 0;
static char gszStealth[] = "******";
static SOCConfig AtermSOConfig = {
    SOC_VENDOR_NINTENDO,
    SOC_VERSION,
    soAlloc,
    soFree,
    0,
    { SOC_HtoNl(0xc0a800b0) },
    { SOC_HtoNl(0xffffff00) },
    { SOC_HtoNl(0xc0a800c8) },
    { SOC_HtoNl(0xc0a80020) },
    { SOC_HtoNl(0x00000000) },
    4096,
    4096,
    0,
    0,
    0,
    NULL,
    NULL,
    NULL,
    "NINTENDO-DS",
    4,
    0,
    0,
};
static OSMutex AllocLock = {0};
static int gAPId = 0;
static u8 *lpElementData = ElementData + sizeof(ELEMENTHEADER);
static int cbElementData = 0;
static BOOL bDualCfg = 0;
static BOOL bDebug = TRUE;

#include "aterm_wireless.c"
#include "aterm_connect.c"
#include "aterm_exchange.c"
#include "aterm_key_unwrap.c"
#include "rijndael-alg-fst.c"
#include "md5.c"

/* Milliseconds since the system tick started. */
static u32 GetTickCount(void)
{
    return OS_TicksToMilliSeconds(OS_GetTick());
}

static void *Calloc(u32 count, u32 size)
{
    void *block = gAtermAlloc(count * size);

    if (block != NULL)
    {
        memset(block, 0, count * size);
    }
    return block;
}

static void Free(void *ptr)
{
    gAtermFree(ptr);
}

/* Writes ch as two upper-case hex digits and a terminator; returns the digits written. */
static int PutHex(char *lpwrite, char ch)
{
    char *lpw = lpwrite;
    int i, val = ((u8)ch & 0xf0) >> 4;

    for (i = 0; i < 2; i++)
    {
        if (val <= 9)
        {
            val += '0';
        }
        else
        {
            val += 'A' - 10;
        }
        *lpw++ = val;
        val = (u8)ch & 0x0f;
    }
    *lpw = '\0';
    return lpw - lpwrite;
}

/* Writes a MAC address as "XX:XX:XX:XX:XX:XX"; returns its length. */
static int PutMac(char *lpwrite, char *lps)
{
    char *lpw = lpwrite;
    int i;

    for (i = 0; i < 6; i++)
    {
        lpw += PutHex(lpw, *lps++);
        if (i < 5)
        {
            *lpw++ = ':';
        }
    }
    *lpw = '\0';
    return lpw - lpwrite;
}

int ATERMi_ApConfigStart(int threadPriority, int apCapacity, void (*notify)(ATERMApConfigState *), void *(*alloc)(u32),
                         void (*free)(void *), u32 stackSize)
{
    int ret;

    if (gAtermApState >= 1 && gAtermApState <= 5)
    {
        return -10;
    }
    gMaxBssIdList = apCapacity;
    gAtermApState = 7;
    gAtermNotify = notify;
    gAtermAlloc = alloc;
    gAtermFree = free;
    gThreadStackSize = stackSize;
    ret = InitAtermApcNetwork(apCapacity);
    bInitAtermApNetwork = TRUE;
    if (ret < 0)
    {
        gAtermApResult = ret;
        return ret;
    }
    gThreadStack = gAtermAlloc(gThreadStackSize);
    if (gThreadStack == NULL)
    {
        gAtermApResult = -1;
        return -1;
    }
    if (OS_IsThreadAvailable() != TRUE)
    {
        gAtermApResult = -9;
        return -9;
    }
    OS_CreateThread(&gAtermThread, AutoConfigThread, NULL, gThreadStack + gThreadStackSize / sizeof(u64),
                    gThreadStackSize, threadPriority);
    gAtermApState = 1;
    gAtermApTimeout = GetTickCount() + 60000;
    bAtermApCanceled = FALSE;
    memset(&gAtermApConfigParam, 0, sizeof(gAtermApConfigParam));
    SendNotify();
    OS_WakeupThreadDirect(&gAtermThread);
    gAtermThreadId = 1;
    return TRUE;
}

int ATERMi_ApConfigEnd(void)
{
    int retv;

    if (gAtermThreadId != 0)
    {
        int laststate = gAtermApState;

        bAtermApCanceled = TRUE;
        while (gAtermApState >= 1 && gAtermApState <= 5)
        {
            OS_Sleep(100);
        }
        OS_Sleep(500);
        while (!OS_IsThreadTerminated(&gAtermThread))
        {
            OS_WakeupThreadDirect(&gAtermThread);
            OS_JoinThread(&gAtermThread);
        }
        if (gThreadStack != NULL)
        {
            gAtermFree(gThreadStack);
            gThreadStack = NULL;
        }
        gAtermThreadId = 0;
        if (laststate != gAtermApState)
        {
            SendNotify();
        }
    }
    if (bInitAtermApNetwork > 0)
    {
        retv = FreeAtermApcNetwork();
        bInitAtermApNetwork = FALSE;
        return retv;
    }
    return -10;
}

int ATERMi_ApConfigGetState(ATERMApConfigState *state)
{
    state->state = gAtermApState;
    if (gAtermApTimeout == 0xffffffff)
    {
        state->timeout = -1;
    }
    else
    {
        state->timeout = gAtermApTimeout - GetTickCount();
    }
    state->result = gAtermApResult;
    return TRUE;
}

int ATERMi_ApConfigGetResult(ATERMApConfigParam *param)
{
    memcpy(param, &gAtermApConfigParam, sizeof(ATERMApConfigParam));
    return TRUE;
}

u32 ATERMi_ApConfigReportVersion(void)
{
    return 0x116;
}

static void SendNotify(void)
{
    ATERMApConfigState state;

    ATERMi_ApConfigGetState(&state);
    gAtermNotify(&state);
}
