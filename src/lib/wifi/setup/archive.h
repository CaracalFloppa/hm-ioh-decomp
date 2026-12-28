/* archive.h: the setup utility's file loading. DWCi_ARClReadEx loads a file of the utility's archive into the heap
 * (`size` may be NULL). */
#ifndef DWCUTIL_ARCHIVE_H_
#define DWCUTIL_ARCHIVE_H_

#include <nitro/types.h>

void DWCi_ARClInit(void);
void DWCi_ARClEnd(void);
void *DWCi_ARClReadEx(char *path, u32 *size, int alignment);
void DWCi_ARClRelease(void *file);

#endif
