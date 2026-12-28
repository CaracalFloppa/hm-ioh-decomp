/* deque.c: the Wi-Fi setup utility's fixed-size pointer queue (overlay 6). Library code. A ring with one
 * entry more than it can hold: it is empty when `front` and `back` are the same. The game only pushes and
 * pops at the back. */
#include "deque.h"
#include "heap.h"
#include <nitro.h>

typedef struct Queue
{
    u16 length;                 /* of data, in entries */
    u8 front;
    u8 back;                    /* the entry the next push fills */
    void *data[1];              /* `length` entries */
} Queue;

void *DWCi_QUElForm(s32 size)
{
    Queue *q = DWCi_HEAPlAllocEx((size + 1) * sizeof(void *) + sizeof(Queue), 4);

    q->length = size + 1;
    q->front = 0;
    q->back = 0;
    return q;
}

/* A full queue of the `size` blocks of `dataSize` bytes at `data`. */
void *DWCi_QUElFormEx(s32 size, void *data, s32 dataSize)
{
    Queue *q = DWCi_QUElForm(size);
    int i;
    u8 *block = data;

    for (i = 0; i < size; i++)
    {
        q->data[i] = block;
        block += dataSize;
    }
    q->back = size;
    return q;
}

void DWCi_QUElDelete(void *queue)
{
    DWCi_HEAPlFree_(&queue);
}

void DWCi_QUElPushBack(void *queue, void *data)
{
    Queue *q = queue;
    OSIrqMask irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    s32 next = FX_ModS32(q->back + 1, q->length);

    if (next == q->front)
    {
        OS_Terminate();
    }
    q->data[q->back] = data;
    q->back = next;
    OS_EnableIrqMask(irq);
}

void *DWCi_QUElPopBack(void *queue)
{
    Queue *q = queue;
    void *data = NULL;
    OSIrqMask irq = OS_DisableIrqMask(OS_IE_V_BLANK);

    if (q->front != q->back)
    {
        q->back = FX_ModS32(q->back + q->length - 1, q->length);
        data = q->data[q->back];
    }
    OS_EnableIrqMask(irq);
    return data;
}
