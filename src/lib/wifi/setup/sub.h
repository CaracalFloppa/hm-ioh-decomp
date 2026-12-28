/* sub.h: the setup utility's VRAM clearing and power LED. */
#ifndef DWCUTIL_SUB_H_
#define DWCUTIL_SUB_H_

void DWCi_ClearVram(void);
void DWCi_RepairVram(void);
void DWCi_SetLedWireless(void);
void DWCi_SetLedNormal(void);

#endif
