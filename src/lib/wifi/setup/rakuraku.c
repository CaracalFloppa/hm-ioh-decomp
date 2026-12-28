/* rakuraku.c: the Wi-Fi setup utility's client of NEC's "Raku Raku Musen Start" one-button setup (overlay 6).
 * Library code.
 *
 * The setup thread (atermset.c) reports its state through cbConfig into State; DWCi_RAKUlGetState turns it into
 * the scenes' states: 0 waiting, 1 ready, 2 the button was pressed, 3 the settings arrived, 4 and 5 failures
 * (5: the access point sent settings the utility cannot store). */
#include "rakuraku.h"
#include "atermset.h"
#include "heap.h"
#include "setting.h"
#include <nitro.h>

static void cbConfig(ATERMApConfigState *arg);
static void *memAlloc(u32 size);
static void memFree(void *ptr);

static ATERMApConfigState *State;

void DWCi_RAKUlInit(void)
{
    int result;

    State = DWCi_HEAPlAllocEx(sizeof(ATERMApConfigState), -4);
    result = ATERMi_ApConfigStart(15, 64, cbConfig, memAlloc, memFree, 0x800);
    if (result != TRUE)
    {
        OS_Terminate();
    }
    OS_Sleep(10);
}

void DWCi_RAKUlEnd(void)
{
    int result;

    result = ATERMi_ApConfigEnd();
    if (result != TRUE)
    {
        OS_Terminate();
    }
    DWCi_HEAPlFree_((void **)&State);
}

int DWCi_RAKUlGetState(void)
{
    ATERMApConfigParam apConfig;
    int progress;
    int result;

    switch (State->state)
    {
    case 0:
    case 1:
    case 3:
    case 5:
        progress = 0;
        break;
    case 2:
        progress = 1;
        break;
    case 4:
        progress = 2;
        break;
    case 6:
        result = ATERMi_ApConfigGetResult(&apConfig);
        if (result != TRUE)
        {
            OS_Terminate();
        }
        if (apConfig.auth_mode >= 0 && apConfig.auth_mode <= 3 && apConfig.wepkeyid == 1)
        {
            progress = 3;
        }
        else
        {
            progress = 5;
        }
        break;
    case 7:
        progress = 4;
        break;
    }

    return progress;
}

void DWCi_RAKUlSetResult(void)
{
    ATERMApConfigParam apConfig;
    int result;

    result = ATERMi_ApConfigGetResult(&apConfig);
    if (result != TRUE)
    {
        OS_Terminate();
    }
    DWCi_SETTINGlSetRaku(&apConfig);
}

static void cbConfig(ATERMApConfigState *arg)
{
    *State = *arg;
}

static void *memAlloc(u32 size)
{
    return DWCi_HEAPlAllocEx(size, 32);
}

static void memFree(void *ptr)
{
    DWCi_HEAPlFree2(ptr);
}
