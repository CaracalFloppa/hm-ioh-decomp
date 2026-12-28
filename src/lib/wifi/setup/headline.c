/* headline.c: the Wi-Fi setup utility's headline, the bar across the bottom screen's top that names the
 * current step (overlay 6). Library code.
 *
 * FILE_NAME holds the headline screens (BG1 of the bottom screen); DWCi_HLlLoad reads one into Buffer and a task
 * copies it to VRAM in the next frame. DWCi_HLlLoadList / DWCi_HLlLoadSet pick the connection slot's own list or
 * settings headline (2-4, 5-7, by the slot in SETTINGINFO.idx). */
#include <stdbool.h>
#include "headline.h"
#include "archive.h"
#include "common.h"
#include "heap.h"
#include "main.h"
#include "setting.h"
#include "task.h"
#include <nitro.h>

static void taskLoad(void *task);

static u16 *Buffer;             /* the headline's screen, 0x20 x 3 characters */
static char *FILE_NAME[20] = {
    "char/jb2HlWiFi.nsc.l",   "char/jb2HlAp.nsc.l",    "char/jb3HlList1.nsc.l", "char/jb3HlList2.nsc.l",
    "char/jb3HlList3.nsc.l",  "char/jb4HlSet1.nsc.l",  "char/jb4HlSet2.nsc.l",  "char/jb4HlSet3.nsc.l",
    "char/jb4HlUsb.nsc.l",    "char/jb4HlSsid.nsc.l",  "char/jb4HlWep.nsc.l",   "char/jb4HlIp.nsc.l",
    "char/jb4HlMask.nsc.l",   "char/jb4HlGateway.nsc.l", "char/jb4HlDns0.nsc.l", "char/jb4HlDns1.nsc.l",
    "char/jb5HlOption.nsc.l", "char/jb5HlInfo.nsc.l",  "char/jb5HlErase.nsc.l", "char/jb5HlMove.nsc.l",
};

void DWCi_HLlInit(void)
{
    Buffer = DWCi_HEAPlAllocEx(192, 4);

    DWCi_CMNlLoadResource("char/jbBgHl.ncg.l", GX_LoadBG1Char);

    switch (DWCi_Entry())
    {
    case 0:
        DWCi_CMNlLoadResource(FILE_NAME[0], GX_LoadBG1Scr);
        break;

    case 1:
        DWCi_CMNlLoadResource(FILE_NAME[1], GX_LoadBG1Scr);
        break;
    }
}

void DWCi_HLlEnd(void)
{
    DWCi_HEAPlFree_((void **)&Buffer);
}

void DWCi_HLlLoad(int idx)
{
    char *n;

    n = DWCi_Char(FILE_NAME[idx]);
    n = DWCi_ARClReadEx(n, NULL, 4);
    MI_CpuCopyFast(n, Buffer, 192);
    DWCi_ARClRelease(n);
    DWCi_TSKlForm(1, (void (*)(void *, void *))taskLoad, NULL, 120);
}

void DWCi_HLlLoadSet(void)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();

    DWCi_HLlLoad(info->idx + 5);
}

void DWCi_HLlLoadList(void)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();

    DWCi_HLlLoad(info->idx + 2);
}

static void taskLoad(void *task)
{
    DC_FlushRange(Buffer, 192);
    GX_LoadBG1Scr(Buffer, 0, 192);
    DWCi_TSKlDelete(1, task);
}
