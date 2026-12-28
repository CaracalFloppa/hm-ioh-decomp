/* anime.c: the Wi-Fi setup utility's waiting animation, a spinning mark in the bottom screen's corner
 * (overlay 6). Library code.
 *
 * The mark is one OBJ (cells 71-78 of the bottom screen's cell bank, a new one every 5 frames over a 40-frame
 * cycle), drawn with the OBJ palette PLT_ANIME[color] at C_ANIME. */
#include <stdbool.h>
#include "anime.h"
#include "foundation.h"
#include "cellInfo.h"
#include "heap.h"
#include "obj.h"
#include "task.h"
#include <nitro.h>

typedef struct AnimationWork
{
    void *task;                 /* taskAnime's task */
    GXOamAttr *obj;             /* the mark */
    u8 color;                   /* the PLT_ANIME entry */
    u8 count;                   /* the frame in the 40-frame cycle */
} AnimationWork;

static void taskAnime(void);

/* per color: the mark's OBJ palette */
static const u8 PLT_ANIME[3] = { 14, 4, 5 };
/* where the mark is drawn */
static const COORD C_ANIME = { 230, 139 };
static AnimationWork *MemAni;

void DWCi_ANIMElInitEx(int color)
{
    MemAni = DWCi_HEAPlAllocEx(sizeof(AnimationWork), 4);
    MemAni->color = (u8)color;
    MemAni->obj = DWCi_CEINlSetExObj(0, 71);
    G2_SetOBJPriority(MemAni->obj, 1);
    G2_SetOBJMode(MemAni->obj, GX_OAM_MODE_NORMAL, PLT_ANIME[color]);
    G2_SetOBJPosition(MemAni->obj, C_ANIME.x, C_ANIME.y);
    MemAni->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskAnime, NULL, 120);
}

void DWCi_ANIMElEnd(void)
{
    DWCi_TSKlDeleteEx(1, MemAni->task);
    DWCi_OBJlDelete(MemAni->obj);
    DWCi_HEAPlFree_((void **)&MemAni);
}

static void taskAnime(void)
{
    int name;

    MemAni->count = (u8)FX_ModS32(MemAni->count + 1, 40);
    name = FX_DivS32(MemAni->count, 5) + 71;
    DWCi_CEINlSet(0, name, MemAni->obj);
    G2_SetOBJPriority(MemAni->obj, 1);
    G2_SetOBJMode(MemAni->obj, GX_OAM_MODE_NORMAL, PLT_ANIME[MemAni->color]);
    G2_SetOBJPosition(MemAni->obj, C_ANIME.x, C_ANIME.y);
}
