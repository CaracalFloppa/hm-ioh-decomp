/* button.h: the setup utility's bottom-screen buttons. */
#ifndef DWCUTIL_BUTTON_H_
#define DWCUTIL_BUTTON_H_

#include <stdbool.h>

void DWCi_BTNlInit(int kind);
void DWCi_BTNlEnd(void);
int DWCi_BTNlGet(void);
void DWCi_BTNlSet(int idx);
void DWCi_BTNlSetForce(int idx);
bool DWCi_BTNlIsEnd(void);
void DWCi_BTNlEnable(void);
void DWCi_BTNlDisable(void);

#endif
