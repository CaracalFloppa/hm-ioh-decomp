/* rakuraku.h: the setup utility's Raku Raku Musen Start client, NEC's one-button setup. The scenes read
 * DWCi_RAKUlGetState's states 1 (ready), 2 (the button was pressed), 3 (the settings arrived), 4 and 5 (failures). */
#ifndef DWCUTIL_RAKURAKU_H_
#define DWCUTIL_RAKURAKU_H_

void DWCi_RAKUlInit(void);
void DWCi_RAKUlEnd(void);
int DWCi_RAKUlGetState(void);
void DWCi_RAKUlSetResult(void);

#endif
