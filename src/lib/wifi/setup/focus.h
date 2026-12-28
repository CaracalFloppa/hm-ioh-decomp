/* focus.h: the setup utility's focus frame. */
#ifndef DWCUTIL_FOCUS_H_
#define DWCUTIL_FOCUS_H_

void DWCi_FOCUSlInit(void);
void DWCi_FOCUSlEnd(void);
void DWCi_FOCUSlDisp(int kind, int x0, int x1, int y);
void DWCi_FOCUSlDisp4(int x0, int x1, int y0, int y1);
void DWCi_FOCUSlDelete(void);

#endif
