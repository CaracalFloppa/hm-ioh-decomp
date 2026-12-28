/* Host-test stand-in for NitroDWC's base/dwc_account.h (tools/test_host_systems.py): the account records at their
 * sizes; the tests never look inside them. */
#ifndef HOST_DWC_ACCOUNT_H
#define HOST_DWC_ACCOUNT_H

#include <nitro/types.h>

typedef struct {
    u32 words[3];
} DWCFriendData;

typedef struct {
    u32 words[16];
} DWCUserData;

#endif
