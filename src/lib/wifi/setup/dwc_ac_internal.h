/* dwc_ac_internal.h: DWC library functions the setup utility calls but the public DWC headers leave out, only those
 * it calls. DWCi_AC_InsertApInfo (sceneSetTest.c) is the ac library's: its prototype is that of the ac library's
 * own internal ac.h. */
#ifndef DWCUTIL_DWC_AC_INTERNAL_H_
#define DWCUTIL_DWC_AC_INTERNAL_H_

#include <bm/dwc_backup.h>

void DWCi_AC_InsertApInfo(int no, DWCBMApInfo *info);

#endif
