/* step.c: the Wi-Fi setup utility's step bar, the row of five cells at the top of the sub screen that shows
 * which step of the setup the user is on (overlay 6). Library code.
 *
 * DWCi_STEPlBegin slides the cells in from the left together, each stopping when it reaches its place
 * (taskBegin0-4). DWCi_STEPlEnd slides them out again, the last cell first and each other one as it is reached
 * (taskEnd0-4), and frees the bar. The bar's background screen (FILE_NAME) changes with the step. */
#include <stdbool.h>
#include "step.h"
#include "archive.h"
#include "cell.h"
#include "cellInfo.h"
#include "common.h"
#include "foundation.h"
#include "heap.h"
#include "sound.h"
#include "task.h"
#include <nitro.h>

typedef struct tagMEMSTEP
{
    void *cell[5];
    void *task;                                         /* the sliding task, NULL when the bar stands */
    bool end;                                           /* DWCi_STEPlEnd was called */
} MEMSTEP;

static void taskBegin0(void *task);
static void taskBegin1(void *task);
static void taskBegin2(void *task);
static void taskBegin3(void *task);
static void taskBegin4(void *task);
static void taskBegin5(void *task);
static void taskEnd0(void *task);
static void taskEnd1(void *task);
static void taskEnd2(void *task);
static void taskEnd3(void *task);
static void taskEnd4(void *task);
static void taskChange(void *task);

static void *File;                                      /* the bar's screen being loaded */
static MEMSTEP *MemStep;

static const u8 PL_CELL[3][5] = {                       /* each step's palettes for CELL_IDX's cells */
    { 2, 1, 3, 1, 3 },
    { 5, 1, 4, 1, 5 },
    { 7, 1, 7, 1, 6 },
};
static char *FILE_NAME[5] = {
    "char/jtStep1.nsc.l",
    "char/jtStep2.nsc.l",
    "char/jtStep3.nsc.l",
    "char/jtOption.nsc.l",
    "char/jtTop.nsc.l",
};
static const u8 CELL_IDX[3][5] = {                      /* each step's cells */
    { 1, 0, 5, 0, 6 },
    { 4, 0, 2, 0, 6 },
    { 4, 0, 5, 0, 3 },
};
static const COORD C_POS[5] = {
    { 32, 33 }, { 80, 48 }, { 104, 33 }, { 152, 48 }, { 176, 33 },
};

void DWCi_STEPlBegin(int step)
{
    int i;

    MemStep = DWCi_HEAPlAllocEx(sizeof(MEMSTEP), 4);
    for (i = 0; i < 5; i++)
    {
        MemStep->cell[i] = DWCi_CEINlSetExCell(1, CELL_IDX[step][i], true);
        DWCi_CELLlSetPriority(MemStep->cell[i], -1, 0);
        DWCi_CELLlSetPosition(MemStep->cell[i], -1, -42, C_POS[i].y);
        DWCi_CELLlSetPalette(MemStep->cell[i], -1, GX_OAM_MODE_NORMAL, PL_CELL[step][i]);
    }
    MemStep->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskBegin0, NULL, 120);
    DWCi_STEPlChangeScr(step);
    DWCi_SNDlPlay(13);
}

/* taskBegin<n>: cells n-4 move right with cell n until it stands at X, then taskBegin<n + 1> takes over. */
#define TASK_BEGIN(n, X, next) \
    static void taskBegin##n(void *task) \
    { \
        int i, x, y; \
        DWCi_CELLlGetPosition(MemStep->cell[n], 0, &x, &y); \
        x += 8; \
        if (x < (X) || x > 256) \
        { \
            for (i = (n); i < 5; i++) \
            { \
                DWCi_CELLlSetPosition(MemStep->cell[i], -1, x, C_POS[i].y); \
            } \
        } \
        else \
        { \
            x = (X); \
            for (i = (n); i < 5; i++) \
            { \
                DWCi_CELLlSetPosition(MemStep->cell[i], -1, x, C_POS[i].y); \
            } \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))(next)); \
        } \
    }
/* taskBegin4: the last cell alone. */
#define TASK_BEGIN_LAST(n, X, Y, next) \
    static void taskBegin##n(void *task) \
    { \
        int x, y; \
        DWCi_CELLlGetPosition(MemStep->cell[n], 0, &x, &y); \
        x += 8; \
        if (x < (X) || x > 256) \
        { \
            DWCi_CELLlSetPosition(MemStep->cell[n], -1, x, (Y)); \
        } \
        else \
        { \
            x = (X); \
            DWCi_CELLlSetPosition(MemStep->cell[n], -1, x, (Y)); \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))(next)); \
        } \
    }

TASK_BEGIN(0, 32, taskBegin1)
TASK_BEGIN(1, 80, taskBegin2)
TASK_BEGIN(2, 104, taskBegin3)
TASK_BEGIN(3, 152, taskBegin4)
TASK_BEGIN_LAST(4, 176, 33, taskBegin5)

static void taskBegin5(void *task)
{
    DWCi_TSKlDelete(0, task);
    MemStep->task = NULL;
}

void DWCi_STEPlEnd(void)
{
    MemStep->end = true;
    MemStep->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskEnd0, NULL, 120);
}

void DWCi_STEPlChange(int step)
{
    int i;

    for (i = 0; i < 5; i += 2)
    {
        DWCi_CEINlSet(1, CELL_IDX[step][i], DWCi_CELLlGetObj(MemStep->cell[i], 0));
        DWCi_CELLlSetPriority(MemStep->cell[i], -1, 0);
        DWCi_CELLlSetPosition(MemStep->cell[i], -1, C_POS[i].x, C_POS[i].y);
        DWCi_CELLlSetPalette(MemStep->cell[i], -1, GX_OAM_MODE_NORMAL, PL_CELL[step][i]);
    }
    DWCi_STEPlChangeScr(step);
}

int DWCi_STEPlGet(void)
{
    return MemStep->task != NULL;
}

/* taskEnd0: the last cell moves left until it stands at X. */
#define TASK_END_FIRST(n, cel, X, Y, next) \
    static void taskEnd##n(void *task) \
    { \
        int x, y; \
        DWCi_CELLlGetPosition(MemStep->cell[cel], 0, &x, &y); \
        x -= 8; \
        if (x > (X)) \
        { \
            DWCi_CELLlSetPosition(MemStep->cell[cel], -1, x, (Y)); \
        } \
        else \
        { \
            x = (X); \
            DWCi_CELLlSetPosition(MemStep->cell[cel], -1, x, (Y)); \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))(next)); \
        } \
    }
/* taskEnd<n>: cells cel-4 move left with cell cel until it stands at X, then taskEnd<n + 1> takes over. */
#define TASK_END(n, cel, X, next) \
    static void taskEnd##n(void *task) \
    { \
        int i, x, y; \
        DWCi_CELLlGetPosition(MemStep->cell[cel], 0, &x, &y); \
        x -= 8; \
        if (x > (X)) \
        { \
            for (i = (cel); i < 5; i++) \
            { \
                DWCi_CELLlSetPosition(MemStep->cell[i], -1, x, C_POS[i].y); \
            } \
        } \
        else \
        { \
            x = (X); \
            for (i = (cel); i < 5; i++) \
            { \
                DWCi_CELLlSetPosition(MemStep->cell[i], -1, x, C_POS[i].y); \
            } \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))(next)); \
        } \
    }

TASK_END_FIRST(0, 4, 152, 33, taskEnd1)
TASK_END(1, 3, 104, taskEnd2)
TASK_END(2, 2, 80, taskEnd3)
TASK_END(3, 1, 32, taskEnd4)

/* taskEnd4: all five cells leave the screen to the left (OBJ x 256-470 is off screen), then the bar goes. */
static void taskEnd4(void *task)
{
    int x;
    int y;
    int i;

    DWCi_CELLlGetPosition(MemStep->cell[0], 0, &x, &y);
    x -= 8;
    for (i = 0; i < 5; i++)
    {
        DWCi_CELLlSetPosition(MemStep->cell[i], -1, x, C_POS[i].y);
    }
    if (x <= 470 && x >= 256)
    {
        DWCi_TSKlDelete(0, task);
        for (i = 0; i < 5; i++)
        {
            DWCi_CELLlDelete(MemStep->cell[i]);
        }
        DWCi_HEAPlFree_((void **)&MemStep);
    }
}

bool DWCi_STEPlIsEnd(void)
{
    if (MemStep == NULL)
    {
        return true;
    }

    return !MemStep->end;
}

void DWCi_STEPlChangeScr(int step)
{
    char *n;

    n = DWCi_Char(FILE_NAME[step]);
    File = DWCi_ARClReadEx(n, NULL, 4);
    (void)DWCi_TSKlForm(1, (void (*)(void *, void *))taskChange, NULL, 120);
}

static void taskChange(void *task)
{
    DC_FlushRange(File, 0x600);
    GXS_LoadBG1Scr(File, 0, 0x600);
    DWCi_ARClRelease(File);
    DWCi_TSKlDelete(1, task);
}
