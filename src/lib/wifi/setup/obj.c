/* obj.c: the Wi-Fi setup utility's OBJ attribute buffers, one per screen, handed out from a queue and
 * transferred to OAM every frame (overlay 6). Library code.
 *
 * Every entry starts hidden (attr0 0x200); per screen the first 64 entries make the queue of unused ones
 * (ObjWork's `unused`), which DWCi_OBJlFormGx takes from and DWCi_OBJlDelete hides and gives back to. */
#include <stdbool.h>
#include "obj.h"
#include "deque.h"
#include "heap.h"
#include "task.h"
#include <nitro.h>

typedef struct ObjWork
{
    GXOamAttr oam[2][128];      /* per screen: the OAM image */
    void *unused[2];            /* per screen: the queue of unused entries */
    void *task;                 /* taskTransfer's task */
} ObjWork;

static void taskTransfer(void);

static ObjWork *MemObj;

void DWCi_OBJlInit(void)
{
    int i;

    MemObj = DWCi_HEAPlAllocEx(sizeof(ObjWork), 4);
    MI_CpuFillFast(MemObj->oam, 0x200, sizeof(MemObj->oam));
    for (i = 0; i < 2; i++)
    {
        MemObj->unused[i] = DWCi_QUElFormEx(64, MemObj->oam[i], sizeof(GXOamAttr));
    }
    MemObj->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskTransfer, NULL, 200);
}

static void taskTransfer(void)
{
    DC_FlushRange(MemObj->oam, sizeof(MemObj->oam));
    GX_LoadOAM(MemObj->oam[0], 0, sizeof(MemObj->oam[0]));
    GXS_LoadOAM(MemObj->oam[1], 0, sizeof(MemObj->oam[1]));
}

void DWCi_OBJlEnd(void)
{
    DWCi_TSKlDeleteEx(1, MemObj->task);
    DWCi_HEAPlFree_((void **)&MemObj);
}

GXOamAttr *DWCi_OBJlFormGx(int lcd)
{
    GXOamAttr *obj;

    obj = DWCi_QUElPopBack(MemObj->unused[lcd]);
    return obj;
}

void DWCi_OBJlDelete(GXOamAttr *obj)
{
    int lcd;

    G2_SetOBJEffect(obj, GX_OAM_EFFECT_NODISPLAY, 0);
    lcd = 0;
    if (obj >= MemObj->oam[1])
    {
        lcd = 1;
    }
    DWCi_QUElPushBack(MemObj->unused[lcd], obj);
}

void *DWCi_OBJlGetOam(int lcd, int idx)
{
    return &MemObj->oam[lcd][idx];
}
