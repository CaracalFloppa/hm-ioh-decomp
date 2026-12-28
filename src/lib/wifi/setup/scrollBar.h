/* scrollBar.h: the setup utility's scroll bar. */
#ifndef DWCUTIL_SCROLLBAR_H_
#define DWCUTIL_SCROLLBAR_H_

void DWCi_SBlInit(int kind, int max, int x, int y, int pos);
void DWCi_SBlEnd(void);
int DWCi_SBlGet(void);
int DWCi_SBlGetState(void);
void DWCi_SBlSet(int pos);
void DWCi_SBlEnable(void);
void DWCi_SBlDisable(void);

#endif
