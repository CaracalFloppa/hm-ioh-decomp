/* message.h: the setup utility's message files. DWCi_MSGlGetEx returns message `id` of a file DWCi_MSGlRead loaded,
 * with the digit `num` written at character `n` (n < 0: none). */
#ifndef DWCUTIL_MESSAGE_H_
#define DWCUTIL_MESSAGE_H_

#include <nitro/types.h>

void DWCi_MSGlInit(void);
void DWCi_MSGlEnd(void);
void *DWCi_MSGlRead(char *file);
void DWCi_MSGlRelease(void *msg);
u16 *DWCi_MSGlGet(void *msg, int id);
u16 *DWCi_MSGlGetEx(void *msg, int id, int n, int num);

#endif
