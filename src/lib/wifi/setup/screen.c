/* screen.c: the Wi-Fi setup utility's BG2 screen buffer and BG palette copies, done by tasks on the next
 * frame (overlay 6). Library code.
 *
 * The game's link dropped DWCi_SCREENlInitFromFiles and DWCi_SCREENlGetEntries. */
#include <stdbool.h>
#include "screen.h"
#include "archive.h"
#include "common.h"
#include "heap.h"
#include "task.h"
#include <nitro.h>

typedef struct ScreenWork
{
    void *task;                 /* taskLoad's task */
    u32 data[384];              /* the BG2 screen (32 x 24 entries) */
    bool loadPending;           /* load data into VRAM on the next frame */
} ScreenWork;

typedef struct PaletteCopy
{
    void *src;                  /* the palette to copy */
    void *dst;                  /* where in BG palette RAM */
} PaletteCopy;

static void taskLoad(void);
static void taskCopyPltt(void *task);
static void taskSetPltt(void *task);

static ScreenWork *MemScr;
static PaletteCopy Pltt;

void DWCi_SCREENlInit(void *scr)
{
    MemScr = DWCi_HEAPlAllocEx(sizeof(ScreenWork), 4);
    MI_CpuCopyFast(scr, MemScr->data, sizeof(MemScr->data));
    MemScr->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskLoad, NULL, 120);
}

void *DWCi_SCREENlInitFromFiles(char *screenFile, char *nextFile)
{
    char *n;

    n = DWCi_Char(screenFile);
    n = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_SCREENlInit(n);
    DWCi_ARClRelease(n);
    n = DWCi_Char(nextFile);
    n = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_SCREENlRenew();
    return n;
}

void DWCi_SCREENlEnd(void)
{
    DWCi_TSKlDeleteEx(1, MemScr->task);
    DWCi_HEAPlFree_((void **)&MemScr);
}

void DWCi_SCREENlRenew(void)
{
    MemScr->loadPending = true;
}

void *DWCi_SCREENlGetEntries(void)
{
    return MemScr->data;
}

void DWCi_SCREENlCopy(void *src, int pos, int w, int h)
{
    u16 *sr;
    u16 *dst;
    int i;

    sr = src;
    dst = (u16 *)MemScr->data + pos;
    for (i = 0; i < h; i++)
    {
        MI_CpuCopy16(sr, dst, w * 2);
        sr += 32;
        dst += 32;
    }
}

static void taskLoad(void)
{
    if (MemScr->loadPending)
    {
        DC_FlushRange(MemScr->data, sizeof(MemScr->data));
        GX_LoadBG2Scr(MemScr->data, 0, sizeof(MemScr->data));
        MemScr->loadPending = false;
    }
}

void DWCi_SCREENlCopyPalette(void *src, int sColor, int dColor)
{
    Pltt.src = (u8 *)src + sColor * 32;
    Pltt.dst = (void *)(HW_BG_PLTT + dColor * 32);
    DWCi_TSKlForm(1, (void (*)(void *, void *))taskCopyPltt, NULL, 120);
}

static void taskCopyPltt(void *task)
{
    MI_CpuCopy16(Pltt.src, Pltt.dst, 32);
    DWCi_TSKlDelete(1, task);
}

void DWCi_SCREENlSetPalette(void *src)
{
    Pltt.src = src;
    DWCi_TSKlForm(1, (void (*)(void *, void *))taskSetPltt, NULL, 120);
}

static void taskSetPltt(void *task)
{
    MI_CpuCopy16(Pltt.src, (void *)HW_BG_PLTT, 0x200);
    DWCi_TSKlDelete(1, task);
}
