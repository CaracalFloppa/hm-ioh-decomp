/* objVram.h: the setup utility's OBJ character VRAM allocator. DWCi_OVRlAlloc reserves `num` characters of an LCD's
 * OBJ VRAM and gives their first name. */
#ifndef DWCUTIL_OBJVRAM_H_
#define DWCUTIL_OBJVRAM_H_

#include <stdbool.h>

void DWCi_OVRlInit(void);
void DWCi_OVRlFreeWork(void);
void *DWCi_OVRlAlloc(int lcd, int num, bool head, int *name);
void DWCi_OVRlFree(void *ovram);

#endif
