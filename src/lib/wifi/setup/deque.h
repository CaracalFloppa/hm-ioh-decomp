/* deque.h: the setup utility's fixed-size pointer queue. */
#ifndef DWCUTIL_TKD_DEQUE_H_
#define DWCUTIL_TKD_DEQUE_H_

#include <nitro/types.h>

void *DWCi_QUElForm(s32 size);
void *DWCi_QUElFormEx(s32 size, void *data, s32 dataSize);
void DWCi_QUElDelete(void *queue);
void DWCi_QUElPushBack(void *queue, void *data);
void *DWCi_QUElPopBack(void *queue);

#endif
