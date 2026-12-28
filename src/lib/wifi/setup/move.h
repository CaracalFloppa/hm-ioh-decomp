/* move.h: the setup utility's transfer of the Wi-Fi settings to another DS. The callback gets the transfer's state. */
#ifndef DWCUTIL_MOVE_H_
#define DWCUTIL_MOVE_H_

#include <stdbool.h>
#include <nitro.h>

void DWCi_MOVlInit(void (*callback)(int));
void DWCi_MOVlEnd(void);
bool DWCi_MOVlIsEnd(void);
void DWCi_MOVlChangeCallback(void (*callback)(int));
void DWCi_MOVlAdmitChild(void);
MBUserInfo *DWCi_MOVlGetChild(void);

#endif
