/* window.h: the setup utility's message window. DWCi_WINlGet returns the button chosen (0 or 1), -1 while none is,
 * -2 until the window is up. */
#ifndef DWCUTIL_WINDOW_H_
#define DWCUTIL_WINDOW_H_

#include <stdbool.h>

void DWCi_WINlInitEx(int msg, int type, bool dark, int n, int num);
void DWCi_WINlEnd(void);
int DWCi_WINlGet(void);
bool DWCi_WINlIsInit(void);

#endif
