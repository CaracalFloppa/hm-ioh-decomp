/* heap.c: the Wi-Fi setup utility's heap, an expanded heap over the application's work memory (overlay 6).
 * Library code.
 *
 * An allocation that fails stops the program. The frees return with the V-blank interrupt still masked when given
 * NULL. */
#include <stdbool.h>
#include "heap.h"
#include <nitro.h>
#include <nnsys/fnd.h>
#include <util/dwc_utility.h>

static NNSFndHeapHandle Heap;

void DWCi_HEAPlInit(void *address)
{
    MI_CpuClear8(address, DWC_UTILITY_WORK_SIZE);
    Heap = NNS_FndCreateExpHeap(address, DWC_UTILITY_WORK_SIZE);
    if (Heap == NULL)
    {
        OS_Terminate();
    }
}

void DWCi_HEAPlEnd(void)
{
    NNS_FndDestroyExpHeap(Heap);
    Heap = NULL;
}

void *DWCi_HEAPlAlloc(u32 size, int alignment)
{
    void *mem;
    OSIrqMask irq;

    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    mem = NNS_FndAllocFromExpHeapEx(Heap, size, alignment);
    if (mem == NULL)
    {
        OS_Terminate();
    }
    (void)OS_EnableIrqMask(irq);

    return mem;
}

void *DWCi_HEAPlAllocEx(u32 size, int alignment)
{
    void *mem;

    mem = DWCi_HEAPlAlloc(size, alignment);
    MI_CpuClear8(mem, size);

    return mem;
}

void DWCi_HEAPlFree_(void **mem)
{
    OSIrqMask irq;

    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    if (*mem == NULL)
    {
        return;
    }
    NNS_FndFreeToExpHeap(Heap, *mem);
    (void)OS_EnableIrqMask(irq);
    *mem = NULL;
}

void DWCi_HEAPlFree2(void *mem)
{
    OSIrqMask irq;

    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    if (mem == NULL)
    {
        return;
    }
    NNS_FndFreeToExpHeap(Heap, mem);
    (void)OS_EnableIrqMask(irq);
}
