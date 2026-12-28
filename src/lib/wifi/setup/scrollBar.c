/* scrollBar.c: the Wi-Fi setup utility's scroll bar (overlay 6). Library code.
 *
 * The bar is a cell on the main screen's right edge in one of three sizes (`kind`), `pos` pixels below the top of
 * its track (`coord`, `max` pixels long). The stylus drags it (the bar's touch rectangle, then anywhere right of
 * the track's left edge less 30; not the longest bar, kind 0) or sets it where the track is tapped; dragging
 * plays a tone whose volume and pitch follow the distance. The arrows above and below the track (held:
 * repeat) don't move the bar here: they are reported to the scene. DWCi_SBlGetState reports what happened this
 * frame: 1 grabbed, 2 dragged, 3 let go or set, 4 / 6 an arrow pressed (up / down), 5 / 7 that arrow released. */
#include <stdbool.h>
#include "scrollBar.h"
#include "foundation.h"
#include "heap.h"
#include "cell.h"
#include "cellInfo.h"
#include "input.h"
#include "sound.h"
#include "task.h"
#include <nitro.h>

typedef struct ScrollBarWork
{
    void *cell;                 /* the bar */
    GXOamAttr *obj[2];
    void *task;
    COORD coord;                /* the track's top left */
    COORD grabPoint;            /* where the stylus grabbed the bar */
    u8 posAtGrab;               /* pos when it was grabbed */
    u8 max;                     /* the track's length */
    u8 pos;                     /* the bar's offset into the track */
    u8 kind;
    u8 last;                    /* 0 idle, 1 dragging, 2 / 3 an arrow held */
    u8 state;                   /* this frame's event, DWCi_SBlGetState */
    bool locked;
} ScrollBarWork;

static void taskMain(void);
static void moveBar(void);
static void playSound(int pos);
static void stepBar(int idx);
static void setBar(void);
static int isTrigger(void);
/* declared without a prototype: taskMain passes the arrow it checks (2, 3), which this version no longer reads */
static int isTouch();
static void calcRect(int idx, RECT *r);
static void disp(int pos);

/* per kind: the bar's cell and its length */
static const u8 BAR_LENGTH[3] = { 85, 54, 30 };
static const u8 CELL_BAR[3] = { 16, 15, 14 };
static ScrollBarWork *MemSb;

void DWCi_SBlInit(int kind, int max, int x, int y, int pos)
{
    MemSb = DWCi_HEAPlAllocEx(sizeof(ScrollBarWork), 4);

    MemSb->kind = kind;
    MemSb->max = max;
    MemSb->pos = pos;
    DWCi_InputCoord(x, y, &MemSb->coord);

    MemSb->cell = DWCi_CEINlSetExCell(0, CELL_BAR[kind], 1);

    DWCi_CELLlSetPosition(MemSb->cell, -1, x, y + pos);
    DWCi_CELLlSetPriority(MemSb->cell, -1, 1);

    MemSb->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskMain, NULL, 128);
}

void DWCi_SBlEnd(void)
{
    DWCi_TSKlDeleteEx(0, MemSb->task);

    DWCi_CELLlDelete(MemSb->cell);

    DWCi_HEAPlFree_((void **)&MemSb);
}

int DWCi_SBlGet(void)
{
    return MemSb->pos;
}

int DWCi_SBlGetState(void)
{
    return MemSb->state;
}

void DWCi_SBlSet(int pos)
{
    disp(pos);
}

void DWCi_SBlEnable(void)
{
    MemSb->locked = false;
}

void DWCi_SBlDisable(void)
{
    MemSb->locked = true;
}

static void taskMain(void)
{
    MemSb->state = 0;
    switch (MemSb->last)
    {
    case 0:
        if (MemSb->locked)
            break;
        switch (isTrigger())
        {
        case 1:
            if (!MemSb->kind)
                break;
            DWCi_SNDlPlay(22);
            DWCi_SNDlSetVolume(0);
            MemSb->state = 1;
            DWCi_TPlGet(&MemSb->grabPoint);
            MemSb->posAtGrab = MemSb->pos;
            MemSb->last = 1;
            break;
        case 2:
            stepBar(2);
            break;
        case 3:
            stepBar(3);
            break;
        case 4:
            setBar();
            break;
        }
        break;
    case 1:
        moveBar();
        break;
    case 2:
        if (isTouch(2) != 2)
        {
            MemSb->state = 5;
            MemSb->last = 0;
        }
        else if (isTrigger() == 2)
        {
            stepBar(2);
        }
        break;
    case 3:
        if (isTouch(3) != 3)
        {
            MemSb->state = 7;
            MemSb->last = 0;
        }
        else if (isTrigger() == 3)
        {
            stepBar(3);
        }
        break;
    }
}

static void moveBar(void)
{
    COORD c;
    int pos;
    int s;

    if (DWCi_TPlCheck(&DWCi_R_SCR))
    {
        DWCi_TPlGet(&c);
        if (c.x >= MemSb->coord.x - 30)
        {
            pos = MemSb->posAtGrab + (c.y - MemSb->grabPoint.y);
            if (pos < 0)
            {
                pos = 0;
            }
            else
            {
                s = MemSb->max - BAR_LENGTH[MemSb->kind];
                if (pos >= s)
                    pos = s;
            }
            playSound(pos);
            disp(pos);
            MemSb->state = 2;
            return;
        }
    }
    DWCi_SNDlStop();
    MemSb->last = 0;
    MemSb->state = 3;
}

static void playSound(int pos)
{
    int vol;
    int pit;

    pos = MATH_ABS(MemSb->pos - pos);

    if (pos < 2)
        vol = 0;
    else if (pos < 6)
        vol = FX_DivS32(127, 6 - pos);
    else
        vol = 127;
    DWCi_SNDlSetVolume(vol);

    if (pos < 2)
        pit = -256;
    else if (pos < 6)
        pit = FX_DivS32(512, 6 - pos) - 256;
    else
        pit = 256;
    DWCi_SNDlSetPitch(0xFFFF, pit);
}

static void stepBar(int idx)
{
    MemSb->last = idx;
    MemSb->state = idx == 2 ? 4 : 6;
}

static void setBar(void)
{
    COORD c;
    int pos;
    int s;

    DWCi_TPlGet(&c);
    pos = c.y - MemSb->coord.y - BAR_LENGTH[MemSb->kind] / 2;
    if (pos < 0)
    {
        pos = 0;
    }
    else
    {
        s = MemSb->max - BAR_LENGTH[MemSb->kind];
        if (pos >= s)
            pos = s;
    }
    disp(pos);
    MemSb->state = 3;
}

static int isTrigger(void)
{
    RECT r;
    int idx;

    calcRect(1, &r);
    if (DWCi_TPlCheckRepeat(&r))
        return 1;
    for (idx = 2; idx <= 3; idx++)
    {
        calcRect(idx, &r);
        if (DWCi_TPlCheckRepeat(&r))
            return idx;
    }
    calcRect(4, &r);
    if (DWCi_TPlCheckTrigger(&r))
        return 4;
    return 0;
}

static int isTouch()
{
    RECT r;
    int idx;

    for (idx = 2; idx <= 3; idx++)
    {
        calcRect(idx, &r);
        if (DWCi_TPlCheck(&r))
            return idx;
    }
    return 0;
}

static void calcRect(int idx, RECT *r)
{
    r->l = MemSb->coord.x;
    r->r = r->l + 12;
    switch (idx)
    {
    case 1:
        r->t = MemSb->coord.y + MemSb->pos;
        r->b = r->t + BAR_LENGTH[MemSb->kind];
        break;
    case 2:
        r->t = MemSb->coord.y - 13;
        r->b = MemSb->coord.y;
        break;
    case 3:
        r->t = MemSb->coord.y + MemSb->max;
        r->b = r->t + 13;
        break;
    case 4:
        r->t = MemSb->coord.y;
        r->b = r->t + MemSb->max;
        break;
    }
}

static void disp(int pos)
{
    DWCi_CELLlSetPosition(MemSb->cell, -1, MemSb->coord.x, pos + MemSb->coord.y);
    MemSb->pos = pos;
}
