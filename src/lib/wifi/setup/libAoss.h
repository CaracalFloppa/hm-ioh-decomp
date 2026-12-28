/* libAoss.h: the setup utility's AOSS front end, over Buffalo's AOSS client. DWCi_AOSSlStart runs the
 * exchange once: 1 done, 0 failed but worth another try, 2 failed. */
#ifndef DWCUTIL_LIBAOSS_H_
#define DWCUTIL_LIBAOSS_H_

#include <stdbool.h>

void DWCi_AOSSlInit(void);
void DWCi_AOSSlEnd(bool save);
int DWCi_AOSSlStart(void);

#endif
