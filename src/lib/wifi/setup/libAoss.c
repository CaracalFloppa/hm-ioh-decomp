/* libAoss.c: the Wi-Fi setup utility's front end of Buffalo's AOSS (AirStation One-Touch Secure System)
 * client (overlay 6). Library code.
 *
 * DWCi_AOSSlInit fills the AOSS request (the DS's product name, its MAC address, the retry counts) and brings the
 * link up; DWCi_AOSSlStart runs the exchange: 1 when the access point sent its keys, 0 while the user may retry
 * (results 1, 3-5), 2 on failure. DWCi_AOSSlEnd stores the keys when asked to and the exchange succeeded. */
#include <stdbool.h>
#include "libAoss.h"
#include "aoss.h"
#include "aosslink.h"
#include "heap.h"
#include "setting.h"
#include <nitro.h>

static void *aossAlloc(u32 size);
static void aossFree(void *ptr);

static unsigned char Success;                           /* AOSSi_Init succeeded */
static AOSS_INFO *AossInfo;
static const char NAME[] = "NINTENDO-DS";

void DWCi_AOSSlInit(void)
{
    PRODUCT_INFO pi;

    AossInfo = DWCi_HEAPlAllocEx(sizeof(AOSS_INFO), 4);
    Success = FALSE;

    MI_CpuClear16(&pi, sizeof(PRODUCT_INFO));
    pi.dataType = 0x50;
    pi.dataLen = sizeof(NAME);
    MI_CpuCopy8(NAME, pi.productName, sizeof(NAME));

    AossInfo->supportSecurity = 3;
    AossInfo->productInfo = pi;
    AossInfo->retryCount_Scan = 1;
    AossInfo->retryInterval_Scan = -1;
    AossInfo->retryCount_Comu = 1;
    AossInfo->retryInterval_Comu = -1;
    AossInfo->selectInterval = -1;
    OS_GetMacAddress((u8 *)AossInfo->macAddress);

    if (AOSSi_InitLocal(aossAlloc, aossFree) != 0)
    {
        OS_Terminate();
    }
}

void DWCi_AOSSlEnd(bool save)
{
    (void)AOSSi_EndLocal();
    if (save)
    {
        if (AossInfo->aossResult == 0 && Success == TRUE)
        {
            DWCi_SETTINGlSetAoss(&AossInfo->secureInfo);
        }
    }
    DWCi_HEAPlFree_((void **)&AossInfo);
}

int DWCi_AOSSlStart(void)
{
    if (AOSSi_Init(AossInfo) == 0)
    {
        Success = TRUE;
        return 1;
    }
    if (AossInfo->aossResult == 1 || AossInfo->aossResult == 3 || AossInfo->aossResult == 4 ||
        AossInfo->aossResult == 5)
    {
        return 0;
    }

    return 2;
}

static void *aossAlloc(u32 size)
{
    return DWCi_HEAPlAllocEx(size, 32);
}

static void aossFree(void *ptr)
{
    DWCi_HEAPlFree2(ptr);
}
