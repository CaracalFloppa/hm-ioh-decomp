/* aoss_wireless.h: the AOSS client's link layer (aosslink.c: the DS wireless driver under the AOSS protocol). */
#ifndef AOSS_AOSS_WIRELESS_H_
#define AOSS_AOSS_WIRELESS_H_

#include "wireless_types.h"

/* The client's progress, reported to the link layer's callback. */
typedef enum
{
    AOSS_PROGRESS_FINDING_AP,
    AOSS_PROGRESS_JOINING_AP,
    AOSS_PROGRESS_SENDING_PRODUCT,
    AOSS_PROGRESS_SENDING_CAPABILITY,
    AOSS_PROGRESS_REJOINING_AP,
    AOSS_PROGRESS_RESTARTING_AP
} AossProgress;

extern void *(*AOSSi_Alloc)(unsigned long);
extern void (*AOSSi_Free)(void *);

int AOSSi_Disconnect(void);
int AOSSi_WLANGetBSSList(struct wlla_bss_list **bssList);
int AOSSi_WLANConnect(struct wlla_connect_param *conParam, struct wlla_link_stat *linkStat);
void AOSSi_Sleep(unsigned long time);
int AOSSi_ConfigureIp(unsigned long ip, unsigned long netmask, unsigned long gateway);
int AOSSi_Status(AossProgress stat);

#endif
