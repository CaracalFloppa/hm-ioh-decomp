/* input.h: the setup utility's key and touch input. */
#ifndef DWCUTIL_INPUT_H_
#define DWCUTIL_INPUT_H_

#include <stdbool.h>
#include <nitro/types.h>
#include "foundation.h"
#include <nitro/pad.h>

void DWCi_IPTlInit(void);
void DWCi_IPTlEnd(void);
void DWCi_IPTlRead(void);
bool DWCi_IPTlIsHeld(u16 input);
bool DWCi_IPTlCheckTrigger(u16 input);
bool DWCi_IPTlCheckRepeat(u16 input);
bool DWCi_IPTlCheckRelease(u16 input);
bool DWCi_TPlCheck(const RECT *r);
bool DWCi_TPlCheckTrigger(const RECT *r);
bool DWCi_TPlCheckRepeat(const RECT *r);
bool DWCi_TPlCheckRelease(const RECT *r);
bool DWCi_TPlIsAreaHeld(const AREA *a);
bool DWCi_TPlCheckATrigger(const AREA *a);
bool DWCi_TPlIsAreaRepeating(const AREA *a);
bool DWCi_TPlIsAreaReleased(const AREA *a);
bool DWCi_TPlGet(COORD *c);
void DWCi_IPTlCheckFold(void);

/* Whether the DS is closed. A static in the header: the scenes that call it each carry their own copy, first in
 * their object (sceneOptMovWait.c, sceneSetUsbReady1.c ...). */
static bool DWCi_IsLidClosed(void)
{
    return PAD_DetectFold();
}

#endif
