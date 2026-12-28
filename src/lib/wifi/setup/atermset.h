/* atermset.h: NEC's AtermStation automatic setup for the DS ("らくらく無線スタート"), the interface the setup utility's
 * rakuraku.c calls: start the setup thread, follow its state, read the access point's settings and stop it. */
#ifndef ATERMSET_ATERMSET_H_
#define ATERMSET_ATERMSET_H_

#include <nitro/types.h>

typedef struct _ATERMApConfigState
{
    int state;
    int timeout;
    int result;
} ATERMApConfigState;

typedef struct _ATERMApConfigParam
{
    char ssid[32];
    int auth_mode;
    int wepkeyid;
    char wepkey[4][32];
    char wpakey[64];
} ATERMApConfigParam;

int ATERMi_ApConfigStart(int threadPriority, int apCapacity, void (*notify)(ATERMApConfigState *), void *(*alloc)(u32),
                         void (*free)(void *), u32 stackSize);
int ATERMi_ApConfigEnd(void);
int ATERMi_ApConfigGetState(ATERMApConfigState *state);
int ATERMi_ApConfigGetResult(ATERMApConfigParam *param);
u32 ATERMi_ApConfigReportVersion(void);

#endif
