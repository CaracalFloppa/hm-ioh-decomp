/* aosslink.h: the AOSS link layer's own interface (aosslink.c): set the DS wireless driver up under the AOSS client
 * and take it down, and register the client's progress callback. */
#ifndef AOSS_AOSSLINK_H_
#define AOSS_AOSSLINK_H_

#include "aoss_wireless.h"

int AOSSi_InitLocal(void *(*alloc)(unsigned long), void (*free)(void *));
int AOSSi_EndLocal(void);
void AOSS_SetProgressHandler(void (*callback)(AossProgress));

#endif
