/* screen.h: the setup utility's background screen. */
#ifndef DWCUTIL_SCREEN_H_
#define DWCUTIL_SCREEN_H_

void DWCi_SCREENlInit(void *scr);
void *DWCi_SCREENlInitFromFiles(char *screenFile, char *nextFile);
void DWCi_SCREENlEnd(void);
void DWCi_SCREENlRenew(void);
void *DWCi_SCREENlGetEntries(void);
void DWCi_SCREENlCopy(void *src, int pos, int w, int h);
void DWCi_SCREENlCopyPalette(void *src, int sColor, int dColor);
void DWCi_SCREENlSetPalette(void *src);

#endif
