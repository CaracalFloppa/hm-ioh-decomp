/* window.c: the Wi-Fi setup utility's message window (overlay 6). Library code.
 *
 * A window is one of six layouts (`type`): a frame cell, a text canvas with the message and up to two buttons.
 * It slides up from the bottom of the main screen inside display window 0 while window 1 darkens or keeps the
 * planes behind it (EFF), optionally after the screen has faded dark (taskV); DWCi_WINlGet reports the button
 * the stylus or A / B chose. Type 5 has no buttons and closes itself after two seconds (taskMain1). */
#include <stdbool.h>
#include "window.h"
#include "foundation.h"
#include "heap.h"
#include "cell.h"
#include "cellInfo.h"
#include "common.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "message.h"
#include "sceneInit.h"
#include "task.h"
#include <nitro.h>

typedef struct tagMEMWIN
{
    void *frameCell;            /* the frame */
    void *textCell;             /* the cell showing the text canvas */
    void *button[2];            /* cells */
    void *messageCanvas;        /* the message's text canvas */
    void *task;
    u16 shownFrames;            /* frames type 5 has been up */
    s8 count;                   /* the darkening's brightness, 0 .. -12 */
    s8 input;                   /* the button chosen, -1 none, -2 not up yet */
    u8 type;
    u8 wait;                    /* frames since DWCi_WINlEnd, before the window slides down */
    bool dimBehind;             /* fade the screen dark behind the window */
} WindowWork;

static void taskV(void *task);
static void taskMove(void *task);
static void taskMain(void);
static void taskMain1(void *task);
static void disp(int y);
static void dispCell(void *cell, int y);
static void pushButton(int idx);
static void taskEnd(void *task);
static void taskEnd1(void *task);
static void taskEnd2(void *task);
static void taskEnd3(void *task);

/* per type: the frame and button cells (CELL_), the buttons, the window's position and size (C_WIN, S_WIN), the
 * text area, the buttons' positions (C_BUTTON, by POS_TBL: which of the two places each button takes) and size,
 * and the button A and B choose (IPT_KEY) */
static const u8 BUTTON_NUM[6] = { 2, 1, 2, 1, 2, 0 };
static const u8 CELL_WINDOW[6] = { 0, 0, 70, 70, 79, 47 };
static const COORD C_CHAR = { 8, 8 };
static const RECT R_WIN1 = { 4, 29, 252, 68 };
static const u8 POS_TBL[5][2] = { { 0, 1 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 0, 1 } };
static const s8 IPT_KEY[5][2] = { { 1, 0 }, { 0, -1 }, { 1, 0 }, { 0, -1 }, { 1, 0 } };
static const u8 CELL_BUTTON[5][2] = { { 27, 25 }, { 87, 0 }, { 35, 29 }, { 89, 0 }, { 35, 29 } };
static const Extent S_BUTTON[5] = { { 108, 16 }, { 108, 16 }, { 120, 16 }, { 120, 16 }, { 120, 16 } };
static const Extent S_CHAR[6] = { { 216, 80 }, { 216, 80 }, { 230, 79 }, { 230, 79 }, { 230, 72 }, { 218, 92 } };
static const COORD C_WIN[6] = { { 11, 39 }, { 11, 39 }, { 4, 76 }, { 4, 76 }, { 4, 84 }, { 11, 39 } };
static const Extent S_WIN[6] = { { 234, 114 }, { 234, 114 }, { 248, 112 }, { 248, 112 }, { 100, 112 }, { 234, 114 } };
static const COORD C_BUTTON[5][2] = {
    { { 16, 132 }, { 132, 132 } }, { { 16, 132 }, { 132, 132 } }, { { 9, 167 }, { 131, 167 } },
    { { 9, 167 }, { 131, 167 } }, { { 9, 167 }, { 131, 167 } },
};

static WindowWork *MemWin;

void DWCi_WINlInitEx(int msg, int type, bool dark, int n, int num)
{
    bool EFF[6] = { true, true, false, false, true, true };
    u16 *ms;
    int obj;
    int i;

    ms = DWCi_MSGlGetEx(DWCiMsgCmn, msg, n, num);
    MemWin = DWCi_HEAPlAllocEx(sizeof(WindowWork), 4);
    MemWin->type = (u8)type;
    MemWin->input = -2;
    MemWin->dimBehind = dark;
    G2_SetBlendBrightness(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                          GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, 0);

    MemWin->frameCell = DWCi_CEINlSetExCell(0, CELL_WINDOW[type], false);
    DWCi_CELLlSetPosition(MemWin->frameCell, -1, 256, 0);
    DWCi_CELLlSetPriority(MemWin->frameCell, -1, 0);
    for (i = 0; i < BUTTON_NUM[type]; i++)
    {
        MemWin->button[i] = DWCi_CEINlSetExCell(0, CELL_BUTTON[type][i], false);
        DWCi_CELLlSetPosition(MemWin->button[i], -1, 256, 0);
        DWCi_CELLlSetPriority(MemWin->button[i], -1, 0);
    }

    MemWin->messageCanvas = DWCi_FNTlFormEx(0, 32, 12, true, &obj, 0);
    MemWin->textCell = DWCi_CELLlForm(0, obj, false);
    DWCi_FNTlDrawRect(MemWin->messageCanvas, 0, 0, S_CHAR[type].x, S_CHAR[type].y, 2, DWCi_CMNlFontFlag(), ms);
    DWCi_FNTlDisp(MemWin->messageCanvas, 256, 0, MemWin->textCell, 0);

    DWCi_GXlSetWndPlane(0, 0, GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                        GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, false);
    DWCi_GXlSetWndPlane(0, 1, GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                        GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, EFF[MemWin->type]);
    DWCi_GXlSetWndPlane(0, 3, GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                        GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, true);
    DWCi_GXlSetWndPosition(0, 1, (RECT *)&R_WIN1);
    disp(192);
    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);

    if (dark)
    {
        MemWin->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskV, NULL, 120);
    }
    else
    {
        MemWin->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskMove, NULL, 120);
    }
}

void DWCi_WINlEnd(void)
{
    DWCi_TSKlDelete(0, MemWin->task);
    MemWin->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskEnd, NULL, 120);
}

int DWCi_WINlGet(void)
{
    return MemWin->input;
}

bool DWCi_WINlIsInit(void)
{
    return MemWin != NULL;
}

/* darken the screen behind the window, then slide it up */
static void taskV(void *task)
{
    MemWin->count--;
    G2_ChangeBlendBrightness(MemWin->count);
    if (MemWin->count <= -12)
    {
        DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskMove);
    }
}

static void taskMove(void *task)
{
    int x, y;

    DWCi_CELLlGetPosition(MemWin->frameCell, 0, &x, &y);
    y -= 12;
    if (y > C_WIN[MemWin->type].y)
    {
        disp(y);
        return;
    }
    disp(C_WIN[MemWin->type].y);
    if (MemWin->type == 5)
    {
        MemWin->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskMain1, NULL, 120);
    }
    else
    {
        MemWin->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskMain, NULL, 120);
    }
    DWCi_TSKlDelete(1, task);
}

static void taskMain(void)
{
    RECT r;
    int i;

    for (i = 0; i < BUTTON_NUM[MemWin->type]; i++)
    {
        DWCi_Coord2Rect(&C_BUTTON[MemWin->type][POS_TBL[MemWin->type][i]], &S_BUTTON[MemWin->type], &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            MemWin->input = (s8)i;
            break;
        }
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        MemWin->input = IPT_KEY[MemWin->type][0];
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        MemWin->input = IPT_KEY[MemWin->type][1];
    }
    for (i = 0; i < BUTTON_NUM[MemWin->type]; i++)
    {
        if (MemWin->input == i)
        {
            pushButton(i);
            return;
        }
    }
    MemWin->input = -1;
}

/* type 5: no buttons, close after 120 frames */
static void taskMain1(void *task)
{
    MemWin->input = -1;
    MemWin->shownFrames++;
    if (MemWin->shownFrames >= 120)
    {
        DWCi_TSKlDelete(0, task);
        MemWin->task = DWCi_TSKlForm(1, (void (*)(void *, void *))taskEnd, NULL, 120);
    }
}

/* place the window's cells with its top at y, show the OBJs inside the screen below y, and fit display window 0
 * to the part on screen */
static void disp(int y)
{
    RECT r;
    int y0, y1;
    int i;

    DWCi_CELLlSetPosition(MemWin->frameCell, -1, C_WIN[MemWin->type].x, y);
    DWCi_CELLlSetPosition(MemWin->textCell, -1, C_WIN[MemWin->type].x + C_CHAR.x, y + C_CHAR.y);
    dispCell(MemWin->frameCell, y);
    dispCell(MemWin->textCell, y);
    for (i = 0; i < BUTTON_NUM[MemWin->type]; i++)
    {
        DWCi_CELLlSetPosition(MemWin->button[i], -1, C_BUTTON[MemWin->type][POS_TBL[MemWin->type][i]].x,
                              y + C_BUTTON[MemWin->type][POS_TBL[MemWin->type][i]].y - C_WIN[MemWin->type].y);
        dispCell(MemWin->button[i], y);
    }

    y0 = y & 0xff;
    if (y0 >= 192)
    {
        y0 = y1 = 0;
    }
    else
    {
        y1 = y0 + S_WIN[MemWin->type].y;
    }
    if (y1 > 192)
    {
        y1 = 192;
    }
    DWCi_InputRect(C_WIN[MemWin->type].x, y0, C_WIN[MemWin->type].x + S_WIN[MemWin->type].x, y1, &r);
    DWCi_GXlSetWndPosition(0, 0, &r);
}

static void dispCell(void *cell, int y)
{
    GXOamEffect eff;
    int num;
    int x, cy;
    int i;

    num = DWCi_CELLlGetObjNum(cell);
    for (i = 0; i < num; i++)
    {
        DWCi_CELLlGetPosition(cell, i, &x, &cy);
        if (cy >= y && cy < 192)
        {
            eff = GX_OAM_EFFECT_NONE;
        }
        else
        {
            eff = GX_OAM_EFFECT_NODISPLAY;
        }
        DWCi_CELLlSetEffect(cell, i, eff, 0);
    }
}

/* show button idx pressed */
static void pushButton(int idx)
{
    DWCi_CEINlSet(0, CELL_BUTTON[MemWin->type][idx] + 1, DWCi_CELLlGetObj(MemWin->button[idx], 0));
    DWCi_CELLlSetPosition(MemWin->button[idx], -1, C_BUTTON[MemWin->type][POS_TBL[MemWin->type][idx]].x,
                          C_BUTTON[MemWin->type][POS_TBL[MemWin->type][idx]].y);
    DWCi_CELLlSetPriority(MemWin->button[idx], -1, 0);
}

static void taskEnd(void *task)
{
    MemWin->wait++;
    if (MemWin->wait >= 8)
    {
        DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskEnd1);
    }
}

static void taskEnd1(void *task)
{
    int x, y;

    DWCi_CELLlGetPosition(MemWin->frameCell, 0, &x, &y);
    y += 12;
    disp(y);
    if (y >= 192)
    {
        if (MemWin->dimBehind)
        {
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskEnd2);
        }
        else
        {
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskEnd3);
        }
    }
}

static void taskEnd2(void *task)
{
    MemWin->count++;
    G2_ChangeBlendBrightness(MemWin->count);
    if (MemWin->count >= 0)
    {
        DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskEnd3);
    }
}

static void taskEnd3(void *task)
{
    int i;

    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    DWCi_CELLlDelete(MemWin->frameCell);
    DWCi_CELLlDelete(MemWin->textCell);
    for (i = 0; i < BUTTON_NUM[MemWin->type]; i++)
    {
        if (MemWin->button[i] != NULL)
        {
            DWCi_CELLlDelete(MemWin->button[i]);
        }
    }
    DWCi_FNTlDelete(MemWin->messageCanvas);
    DWCi_TSKlDelete(1, task);
    DWCi_HEAPlFree_((void **)&MemWin);
}
