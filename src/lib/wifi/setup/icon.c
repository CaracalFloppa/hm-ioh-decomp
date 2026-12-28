/* icon.c: the Wi-Fi setup utility's signal strength icon in the top right corner of the bottom screen
 * (overlay 6). Library code.
 *
 * Every frame taskRenew reads the wireless link level (0-3; 0 while the driver has no channel) with the IRQs off
 * and shows its cell: CN_ICON[type][level], one row of four cells per icon type. */
#include <stdbool.h>
#include "icon.h"
#include "foundation.h"
#include "cellInfo.h"
#include "heap.h"
#include "obj.h"
#include "task.h"
#include <nitro.h>

typedef struct IconWork
{
    GXOamAttr *obj;             /* the icon */
    void *task;                 /* taskRenew's task */
    s8 type;                    /* the CN_ICON row */
} IconWork;

static void taskRenew(void);

/* where the icon is drawn */
static const COORD C_ICON = { 229, 38 };
static IconWork *MemIcon;
/* per type, per link level: the icon's cell */
static const u8 CN_ICON[2][4] = { { 24, 23, 22, 21 }, { 95, 94, 93, 92 } };

void DWCi_ICONlInit(int type)
{
    if (MemIcon)
    {
        return;
    }
    MemIcon = DWCi_HEAPlAllocEx(sizeof(IconWork), 4);
    MemIcon->type = (s8)type;
    MemIcon->obj = DWCi_CEINlSetExObj(0, CN_ICON[type][0]);
    G2_SetOBJPosition(MemIcon->obj, C_ICON.x, C_ICON.y);
    G2_SetOBJPriority(MemIcon->obj, 2);
    MemIcon->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskRenew, NULL, 120);
}

void DWCi_ICONlEnd(void)
{
    if (!MemIcon)
    {
        return;
    }
    DWCi_TSKlDeleteEx(0, MemIcon->task);
    DWCi_OBJlDelete(MemIcon->obj);
    DWCi_HEAPlFree_((void **)&MemIcon);
}

static void taskRenew(void)
{
    WMLinkLevel lv = WM_LINK_LEVEL_0;
    BOOL enabled = OS_DisableIrq();

    if (WM_GetAllowedChannel() != 0x8000)
    {
        lv = WM_GetLinkLevel();
    }
    (void)OS_RestoreIrq(enabled);
    DWCi_CEINlSet(0, CN_ICON[MemIcon->type][lv], MemIcon->obj);
    G2_SetOBJPosition(MemIcon->obj, C_ICON.x, C_ICON.y);
    G2_SetOBJPriority(MemIcon->obj, 2);
}
