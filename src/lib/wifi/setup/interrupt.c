/* interrupt.c: the Wi-Fi setup utility's V-blank interrupt, which drives its task lists (overlay 6). Library
 * code.
 *
 * DWCi_ITRlIntr keeps the application's interrupt mask and V-blank handler and enables only what the utility
 * needs (V-blank, timers 0 and 1, the ARM7 FIFO); DWCi_ITRlEnd puts them back. */
#include <stdbool.h>
#include "interrupt.h"
#include "task.h"
#include <nitro.h>

static void intrVBlank(void);

static OSIrqMask IrqAppli;              /* the application's interrupt mask */
static OSIrqFunction FuncAppliVBlank;   /* the application's V-blank handler */

void DWCi_ITRlIntr(void)
{
    IrqAppli = OS_GetIrqMask();
    (void)OS_SetIrqMask(OS_IE_TIMER0 | OS_IE_TIMER1 | OS_IE_SPFIFO_RECV);
    (void)OS_EnableIrqMask(OS_IE_V_BLANK);

    FuncAppliVBlank = OS_GetIrqFunction(OS_IE_V_BLANK);
    OS_SetIrqFunction(OS_IE_V_BLANK, intrVBlank);

    (void)OS_ResetRequestIrqMask(OS_IE_V_BLANK);
    (void)OS_EnableIrq();
    (void)OS_EnableInterrupts();
}

void DWCi_ITRlEnd(void)
{
    (void)OS_DisableIrq();
    (void)OS_SetIrqMask(IrqAppli);
    OS_SetIrqFunction(OS_IE_V_BLANK, FuncAppliVBlank);
}

static void intrVBlank(void)
{
    DWCi_TSKlAct(1);

    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}
