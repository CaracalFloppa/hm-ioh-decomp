/* MSL C's <string.h> for the setup utility's sources: the standard prototypes of
 * common/wifi_stub/string.h (vendor/msl-include's copy, never edited, lacks the mem* functions). mwcc counts
 * memcmp, strcmp, strlen ... as functions without side effects only when <string.h> declares them with the standard
 * signature: usbap.c's object keeps its globals in registers across memcmp, as retail has it. */
#ifndef IOH_DWCUTIL_STRING_H
#define IOH_DWCUTIL_STRING_H

#include "../wifi_stub/string.h"

#endif
