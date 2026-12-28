/* objVram.c: the Wi-Fi setup utility's OBJ character VRAM allocator (overlay 6). Library code.
 *
 * The game's link dead-strips DWCi_OVRlFreeWork.
 *
 * Each LCD's character names 0x300-0x400 are handed out as blocks of `num` characters (rounded up to whole
 * 4-character units), kept in name order in a list between a head and a tail sentinel: from the front (`head`)
 * or from the back. Thirty-two blocks per LCD at most. */
#include <stdbool.h>
#include "objVram.h"
#include "deque.h"
#include "heap.h"
#include "list.h"
#include <nitro.h>

typedef struct ObjVramBlock
{
    ListNode node;
    u16 name;                                           /* the block's first character name */
    u16 num;                                            /* its size in 4-character units */
} ObjVramBlock;

typedef struct ObjVramPool
{
    ObjVramBlock info[32];
    ObjVramBlock head;
    ObjVramBlock tail;
    LinkedList *list;
    void *unused;                                       /* the queue of free records */
} ObjVramPool;

typedef struct ObjVramWork
{
    ObjVramPool lcdPool[2];
} ObjVramWork;

static ObjVramWork *MemOvr;

void DWCi_OVRlInit(void)
{
    int i;

    MemOvr = DWCi_HEAPlAllocEx(sizeof(ObjVramWork), 4);
    for (i = 0; i < 2; i++)
    {
        MemOvr->lcdPool[i].unused = DWCi_QUElFormEx(32, MemOvr->lcdPool[i].info, sizeof(ObjVramBlock));
        MemOvr->lcdPool[i].list = DWCi_LSTlForm();
        MemOvr->lcdPool[i].head.name = 0x300;
        MemOvr->lcdPool[i].tail.name = 0x400;
        DWCi_LSTlPushFront(MemOvr->lcdPool[i].list, &MemOvr->lcdPool[i].head);
        DWCi_LSTlPushBack(MemOvr->lcdPool[i].list, &MemOvr->lcdPool[i].tail);
    }
}

void DWCi_OVRlFreeWork(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        DWCi_LSTlDelete(MemOvr->lcdPool[i].list);
        DWCi_QUElDelete(MemOvr->lcdPool[i].unused);
    }
    DWCi_HEAPlFree_((void **)&MemOvr);
}

void *DWCi_OVRlAlloc(int lcd, int num, bool head, int *name)
{
    ObjVramBlock *info;
    ObjVramBlock *c;
    ObjVramBlock *n;
    OSIrqMask irq;
    int nx;
    int nu;

    info = DWCi_QUElPopBack(MemOvr->lcdPool[lcd].unused);
    nu = ((num + 3) & ~3) >> 2;
    info->num = (u16)nu;
    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    if (head)
    {
        for (c = &MemOvr->lcdPool[lcd].head; c != &MemOvr->lcdPool[lcd].tail; c = n)
        {
            n = (ObjVramBlock *)c->node.next;
            nx = c->name + c->num;
            if (nx + nu <= n->name)
            {
                info->name = (u16)nx;
                DWCi_LSTlInsert(n, info);
                break;
            }
        }
        if (c == &MemOvr->lcdPool[lcd].tail)
        {
            OS_Terminate();
        }
    }
    else
    {
        for (c = &MemOvr->lcdPool[lcd].tail; c != &MemOvr->lcdPool[lcd].head; c = n)
        {
            n = (ObjVramBlock *)c->node.prev;
            nx = c->name - nu;
            if (nx >= n->name + n->num)
            {
                info->name = (u16)nx;
                DWCi_LSTlInsert(c, info);
                break;
            }
        }
        if (c == &MemOvr->lcdPool[lcd].head)
        {
            OS_Terminate();
        }
    }
    *name = info->name;
    (void)OS_EnableIrqMask(irq);

    return info;
}

void DWCi_OVRlFree(void *ovram)
{
    ObjVramBlock *info = ovram;
    int lcd = 0;

    DWCi_LSTlErase(info);
    if (info >= MemOvr->lcdPool[1].info)
    {
        lcd = 1;
    }
    DWCi_QUElPushBack(MemOvr->lcdPool[lcd].unused, info);
}
