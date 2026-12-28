/* heap.h: the setup utility's heap. */
#ifndef DWCUTIL_TKD_HEAP_H_
#define DWCUTIL_TKD_HEAP_H_

#include <nitro/types.h>

void DWCi_HEAPlInit(void *address);
void DWCi_HEAPlEnd(void);
void *DWCi_HEAPlAlloc(u32 size, int alignment);
void *DWCi_HEAPlAllocEx(u32 size, int alignment);
void DWCi_HEAPlFree_(void **mem);
void DWCi_HEAPlFree2(void *mem);

#endif
