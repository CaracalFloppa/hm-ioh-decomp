/* cell.c: the Wi-Fi setup utility's OBJ cells (overlay 6). Library code.
 *
 * A cell is a run of `num` consecutive OAM entries of one screen, placed and shown together. Each screen keeps 32
 * CellRecord slots (a queue of the unused ones) and a list of the cells in use in OAM order between two sentinels:
 * `head` at OAM entry 64 and `tail` just past entry 127. DWCi_CELLlForm takes the first gap from the front (`head`
 * true) or the last one from the back. The setters change one OBJ (`idx`) or, with idx -1, every OBJ of the cell;
 * DWCi_CELLlSetPosition then moves the others with the first. Its position locals are int and go to the SDK's
 * G2_GetOBJPosition (u32 *) as they are. */
#include <stdbool.h>
#include "cell.h"
#include "deque.h"
#include "heap.h"
#include "list.h"
#include "obj.h"
#include <nitro.h>

typedef struct CellRecord
{
    ListNode node;
    GXOamAttr *obj; /* the cell's first OAM entry */
    u8 num;         /* its OAM entries */
} CellRecord;

typedef struct tagCELLPRM
{
    CellRecord cell[32];
    CellRecord head;
    CellRecord tail;
    LinkedList *list;
    void *unused; /* the queue of the unused entries of cell */
} CELLPRM;

typedef struct tagMEMCELL
{
    CELLPRM c[2]; /* per screen */
} MEMCELL;

static MEMCELL *MemCell;

void DWCi_CELLlInit(void)
{
    int i;

    MemCell = DWCi_HEAPlAllocEx(sizeof(MEMCELL), 4);
    for (i = 0; i < 2; i++)
    {
        MemCell->c[i].unused = DWCi_QUElFormEx(32, MemCell->c[i].cell, sizeof(CellRecord));
        MemCell->c[i].list = DWCi_LSTlForm();
        MemCell->c[i].head.obj = DWCi_OBJlGetOam(i, 64);
        MemCell->c[i].tail.obj = (GXOamAttr *)DWCi_OBJlGetOam(i, 127) + 1;
        DWCi_LSTlPushFront(MemCell->c[i].list, &MemCell->c[i].head);
        DWCi_LSTlPushBack(MemCell->c[i].list, &MemCell->c[i].tail);
    }
}

void DWCi_CELLlEnd(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        DWCi_LSTlDelete(MemCell->c[i].list);
        DWCi_QUElDelete(MemCell->c[i].unused);
    }
    DWCi_HEAPlFree_((void **)&MemCell);
}

void *DWCi_CELLlForm(int lcd, int num, bool head)
{
    CellRecord *cell;
    CellRecord *c;
    CellRecord *n;
    GXOamAttr *obj;
    u32 irq;

    cell = DWCi_QUElPopBack(MemCell->c[lcd].unused);
    irq = OS_DisableIrqMask(OS_IE_V_BLANK);
    if (head)
    {
        for (c = &MemCell->c[lcd].head; c != &MemCell->c[lcd].tail; c = n)
        {
            n = (CellRecord *)c->node.next;
            obj = c->obj + c->num;
            if (obj + num <= n->obj)
            {
                cell->obj = obj;
                DWCi_LSTlInsert(n, cell);
                break;
            }
        }
        if (c == &MemCell->c[lcd].tail)
        {
            OS_Terminate();
        }
    }
    else
    {
        for (c = &MemCell->c[lcd].tail; c != &MemCell->c[lcd].head; c = n)
        {
            n = (CellRecord *)c->node.prev;
            obj = c->obj - num;
            if (obj >= n->obj + n->num)
            {
                cell->obj = obj;
                DWCi_LSTlInsert(c, cell);
                break;
            }
        }
        if (c == &MemCell->c[lcd].head)
        {
            OS_Terminate();
        }
    }
    OS_EnableIrqMask(irq);
    cell->num = (u8)num;
    return cell;
}

void DWCi_CELLlDelete(void *cell)
{
    CellRecord *c;
    GXOamAttr *attr;
    int lcd;
    int i;

    c = cell;
    lcd = 0;
    attr = c->obj;
    for (i = 0; i < c->num; i++)
    {
        G2_SetOBJEffect(attr, GX_OAM_EFFECT_NODISPLAY, 0);
        attr++;
    }
    DWCi_LSTlErase(c);
    if (c >= MemCell->c[1].cell)
    {
        lcd = 1;
    }
    DWCi_QUElPushBack(MemCell->c[lcd].unused, c);
}

GXOamAttr *DWCi_CELLlGetObj(void *cell, int idx)
{
    return &((CellRecord *)cell)->obj[idx];
}

int DWCi_CELLlGetObjNum(void *cell)
{
    return ((CellRecord *)cell)->num;
}

void DWCi_CELLlSetEffect(void *cell, int idx, GXOamEffect effect, int affine)
{
    CellRecord *c;
    GXOamAttr *oam;
    int i;

    c = cell;
    oam = c->obj;
    if (idx >= 0)
    {
        G2_SetOBJEffect(&oam[idx], effect, affine);
        return;
    }
    for (i = 0; i < c->num; i++)
    {
        G2_SetOBJEffect(&oam[i], effect, affine);
    }
}

void DWCi_CELLlSetPalette(void *cell, int idx, GXOamMode mode, int paletteNo)
{
    CellRecord *c;
    GXOamAttr *attr;
    int i;

    c = cell;
    attr = c->obj;
    if (idx >= 0)
    {
        G2_SetOBJMode(&attr[idx], mode, paletteNo);
        return;
    }
    for (i = 0; i < c->num; i++)
    {
        G2_SetOBJMode(&attr[i], mode, paletteNo);
    }
}

void DWCi_CELLlSetPosition(void *cell, int idx, int x, int y)
{
    CellRecord *c;
    GXOamAttr *oam;
    int i;
    int dx, dy;
    int x0, y0, x1, y1;

    c = cell;
    oam = c->obj;
    if (idx >= 0)
    {
        G2_SetOBJPosition(&oam[idx], x, y);
        return;
    }
    G2_GetOBJPosition(&oam[0], &x0, &y0);
    G2_SetOBJPosition(&oam[0], x, y);
    dx = x - x0;
    dy = y - y0;
    for (i = 1; i < c->num; i++)
    {
        G2_GetOBJPosition(&oam[i], &x1, &y1);
        G2_SetOBJPosition(&oam[i], x1 + dx, y1 + dy);
    }
}

void DWCi_CELLlSetPriority(void *cell, int idx, int priority)
{
    CellRecord *c;
    GXOamAttr *oam;
    int i;

    c = cell;
    oam = c->obj;
    if (idx >= 0)
    {
        G2_SetOBJPriority(&oam[idx], priority);
        return;
    }
    for (i = 0; i < c->num; i++)
    {
        G2_SetOBJPriority(&oam[i], priority);
    }
}

void DWCi_CELLlGetPosition(void *cell, int idx, int *x, int *y)
{
    GXOamAttr *oam;

    oam = &((CellRecord *)cell)->obj[idx];
    G2_GetOBJPosition(oam, x, y);
}
