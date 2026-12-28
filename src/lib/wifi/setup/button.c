/* button.c: the Wi-Fi setup utility's buttons along the bottom of the touch screen (back, OK, yes / no ...),
 * which slide up when a scene starts and down when it ends (overlay 6). Library code.
 *
 * DWCi_BTNlInit's kind picks one of seven layouts of one or two buttons (BUTTON_NUM, CELL_BUTTON, POS_TBL). A
 * touched button is drawn pushed (its cell + 1) for 16 frames (taskRelease); DWCi_BTNlGet gives the button touched
 * (-1 while none is, -2 until the buttons are up).
 *
 * taskMain and taskRelease read the cell before DWCi_CELLlGetObj's call and keep it in `cell`, as retail does. */
#include <stdbool.h>
#include "button.h"
#include "foundation.h"
#include "heap.h"
#include "cell.h"
#include "cellInfo.h"
#include "input.h"
#include "task.h"
#include <nitro.h>

typedef struct tagMEMBTN
{
    void *cellButton[2];        /* the buttons' cells */
    void *cellBack;             /* the bar behind them */
    void *task;                 /* the slide / input task */
    void *release;              /* taskRelease while a button is drawn pushed */
    u16 count;                  /* frames: the pause after the slide up, then a push's */
    s8 input;                   /* the button touched; -1 none, -2 not up yet */
    u8 kind;                    /* the layout */
    bool disable;               /* touches are ignored */
    bool end;                   /* DWCi_BTNlEnd was called */
} MEMBTN;

static void disp(int y);
static void taskStart(void *task);
static void taskStart1(void *task);
static void taskMain(void);
static void taskEnd(void *task);
static void taskEnd1(void *task);
static void taskRelease(void *task);

static MEMBTN *MemBtn;
static const Extent S_BUTTON = { 120, 16 };
/* where the bar behind the buttons sits once up */
static const COORD C_BUTTON_BACK = { 0, 168 };
/* per layout: its number of buttons */
static const u8 BUTTON_NUM[7] = { 2, 1, 1, 2, 1, 1, 2 };
/* the two button places: left, right */
static const COORD C_BUTTON[2] = { { 8, 172 }, { 132, 172 } };
/* per layout, each button's cell */
static const u8 CELL_BUTTON[7][2] = { { 39, 31 }, { 37, 0 }, { 39, 0 }, { 35, 29 }, { 33, 0 }, { 89, 0 }, { 39, 33 } };
/* per layout, each button's place (C_BUTTON) */
static const u8 POS_TBL[7][2] = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 }, { 0, 1 } };

void DWCi_BTNlInit(int kind)
{
    int btnNum = BUTTON_NUM[kind];
    int i;

    MemBtn = DWCi_HEAPlAllocEx(sizeof(MEMBTN), 4);
    MemBtn->input = -2;
    MemBtn->kind = kind;
    for (i = 0; i < btnNum; i++)
    {
        MemBtn->cellButton[i] = DWCi_CEINlSetExCell(0, CELL_BUTTON[kind][i], true);
        DWCi_CELLlSetPriority(MemBtn->cellButton[i], -1, 1);
    }
    MemBtn->cellBack = DWCi_CEINlSetExCell(0, 1, true);
    DWCi_CELLlSetPriority(MemBtn->cellBack, -1, 1);
    disp(192);
    MemBtn->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskStart, NULL, 120);
}

void DWCi_BTNlEnd(void)
{
    MemBtn->end = true;
    DWCi_TSKlChangeFunc(MemBtn->task, (void (*)(void *, void *))taskEnd);
}

int DWCi_BTNlGet(void)
{
    return MemBtn->input;
}

void DWCi_BTNlSet(int idx)
{
    if (MemBtn->input == -1)
    {
        MemBtn->input = idx;
    }
}

void DWCi_BTNlSetForce(int idx)
{
    MemBtn->input = idx;
}

bool DWCi_BTNlIsEnd(void)
{
    if (MemBtn == NULL)
    {
        return true;
    }
    return !MemBtn->end;
}

void DWCi_BTNlEnable(void)
{
    MemBtn->disable = false;
}

void DWCi_BTNlDisable(void)
{
    MemBtn->disable = true;
}

/* Places the bar at y and the buttons on it. */
static void disp(int y)
{
    int btnNum = BUTTON_NUM[MemBtn->kind];
    int cy;
    int i;

    DWCi_CELLlSetPosition(MemBtn->cellBack, -1, C_BUTTON_BACK.x, y);
    for (i = 0; i < btnNum; i++)
    {
        cy = y + 4;
        DWCi_CELLlSetPosition(MemBtn->cellButton[i], -1, C_BUTTON[POS_TBL[MemBtn->kind][i]].x, cy);
    }
}

static void taskStart(void *task)
{
    int x, y;

    DWCi_CELLlGetPosition(MemBtn->cellBack, 0, &x, &y);
    y -= 4;
    disp(y);
    if (y > C_BUTTON_BACK.y)
    {
        return;
    }
    disp(C_BUTTON_BACK.y);
    DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskStart1);
}

static void taskStart1(void *task)
{
    MemBtn->input = -1;
    MemBtn->count++;
    if (MemBtn->count < 4)
    {
        return;
    }
    MemBtn->count = 0;
    DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskMain);
}

static void taskMain(void)
{
    RECT r;
    int btnNum = BUTTON_NUM[MemBtn->kind];
    int i;

    if (!MemBtn->disable)
    {
        if (MemBtn->input != -1)
        {
            return;
        }
        for (i = 0; i < btnNum; i++)
        {
            DWCi_Coord2Rect(&C_BUTTON[POS_TBL[MemBtn->kind][i]], &S_BUTTON, &r);
            if (DWCi_TPlCheckTrigger(&r))
            {
                int cell;

                if (MemBtn->release != NULL)
                {
                    break;
                }
                cell = CELL_BUTTON[MemBtn->kind][i];
                DWCi_CEINlSet(0, cell + 1, DWCi_CELLlGetObj(MemBtn->cellButton[i], 0));
                DWCi_CELLlSetPosition(MemBtn->cellButton[i], -1, C_BUTTON[POS_TBL[MemBtn->kind][i]].x,
                                      C_BUTTON[POS_TBL[MemBtn->kind][i]].y);
                DWCi_CELLlSetPriority(MemBtn->cellButton[i], -1, 1);
                MemBtn->release = DWCi_TSKlForm(0, (void (*)(void *, void *))taskRelease, NULL, 110);
                MemBtn->input = i;
                return;
            }
        }
    }
    MemBtn->input = -1;
}

static void taskEnd(void *task)
{
    int x, y;

    DWCi_CELLlGetPosition(MemBtn->cellBack, 0, &x, &y);
    y += 4;
    disp(y);
    if (y < 192)
    {
        return;
    }
    DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskEnd1);
}

static void taskEnd1(void *task)
{
    int i;

    DWCi_TSKlDelete(0, task);
    if (MemBtn->release != NULL)
    {
        DWCi_TSKlDelete(0, MemBtn->release);
    }
    for (i = 0; i < 2; i++)
    {
        if (MemBtn->cellButton[i] != NULL)
        {
            DWCi_CELLlDelete(MemBtn->cellButton[i]);
        }
    }
    DWCi_CELLlDelete(MemBtn->cellBack);
    DWCi_HEAPlFree_((void **)&MemBtn);
}

/* After 16 frames the pushed button is drawn released again. */
static void taskRelease(void *task)
{
    int btnNum;
    int i;

    MemBtn->count++;
    if (MemBtn->count < 16)
    {
        return;
    }
    btnNum = BUTTON_NUM[MemBtn->kind];
    for (i = 0; i < btnNum; i++)
    {
        int cell = CELL_BUTTON[MemBtn->kind][i];

        DWCi_CEINlSet(0, cell, DWCi_CELLlGetObj(MemBtn->cellButton[i], 0));
        DWCi_CELLlSetPriority(MemBtn->cellButton[i], -1, 1);
    }
    disp(C_BUTTON_BACK.y);
    MemBtn->count = 0;
    MemBtn->input = -1;
    if (MemBtn->release != NULL)
    {
        MemBtn->release = NULL;
        DWCi_TSKlDelete(0, task);
    }
}
