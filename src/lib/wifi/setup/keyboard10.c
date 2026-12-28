/* keyboard10.c: the Wi-Fi setup utility's numeric keypad (overlay 6). Library code.
 *
 * keyboard.c's ten-key sibling: ten digit keys in four rows of three (KEY_CHR: the faces, one text canvas per row),
 * two special keys (erase and a second one the caller can disable with DWCi_KB10lSetShift) and two buttons.
 * `focus` is the key the +Control Pad moves over (MOVE_TBL: the next key per direction, negative values pick a key
 * by the column last left), `push` the key the stylus went down on. The rows slide up one after another when the
 * keypad opens (taskStart0-4) and down when it closes (taskEnd0-4). */
#include <stdbool.h>
#include "keyboard10.h"
#include "foundation.h"
#include "heap.h"
#include "cell.h"
#include "cellInfo.h"
#include "font.h"
#include "input.h"
#include "obj.h"
#include "sound.h"
#include "task.h"
#include <nitro.h>

typedef struct tagMEMKB10
{
    void *canv[4];              /* text canvases, one per row */
    GXOamAttr *key[10];
    GXOamAttr *skey[2];         /* erase, the second special key */
    void *button[2];            /* cells */
    void *cellCanv[4];          /* the cells showing each row's canvas */
    void *cellFocus;
    void *task;
    char input;                 /* this frame's key, 0 for none */
    s8 push;                    /* the key the stylus went down on, -1 for none */
    s8 touchLast;               /* the key drawn pressed */
    s8 focus;
    s8 focusLast;               /* the key left for the buttons */
    u8 repeat;                  /* frames erase is held */
    bool eraseFlag;
    bool inputFlag;
    bool shiftFlag;
    bool sound;                 /* the refusal sound for erase played */
} MEMKB10;

static void taskStart0(void *task);
static void taskStart1(void *task);
static void taskStart2(void *task);
static void taskStart3(void *task);
static void taskStart4(void *task);
static void taskMain(void);
static void touchTriger(void);
static void touchRelease(void);
static void touch(void);
static void exchangeBack(int idx);
static void key(void);
static void disp(int line, int y);
static void changeColor(int idx, bool push);
static void dispFocus(void);
static void moveFocus(int dir);
static void taskEnd0(void *task);
static void taskEnd1(void *task);
static void taskEnd2(void *task);
static void taskEnd3(void *task);
static void taskEnd4(void *task);
static void taskEnd5(void *task);

/* positions (C_) and sizes (S_) of the buttons, special keys and keys; C_FOCUS: the focus frame on each */
static const COORD C_SKEY[2] = { { 114, 145 }, { 146, 145 } };
static const COORD S_CANV = { 12, 4 };
static const COORD C_BTN[2] = { { 4, 170 }, { 132, 170 } };
static const COORD C_FOCUS[14] = {
    { 80, 74 }, { 112, 74 }, { 144, 74 },
    { 80, 97 }, { 112, 97 }, { 144, 97 },
    { 80, 120 }, { 112, 120 }, { 144, 120 },
    { 80, 143 }, { 112, 143 }, { 144, 143 },
    { 2, 168 }, { 130, 168 },
};
static const COORD C_KEY[10] = {
    { 82, 76 }, { 114, 76 }, { 146, 76 },
    { 82, 99 }, { 114, 99 }, { 146, 99 },
    { 82, 122 }, { 114, 122 }, { 146, 122 },
    { 82, 145 },
};
static const COORD S_BTN = { 120, 18 };
static const COORD S_SKEY = { 28, 20 };
static const COORD S_KEY = { 28, 20 };
static const u16 KEY_CHR[13] = L"7894561230  ";
static const char KEY_OUT[11] = "7894561230";
static const u8 CN_BTN[2] = { 60, 61 };
static const u8 CN_SKEY[2] = { 55, 56 };
static const char BTN_OUT[3] = { 0x12, 0x13, 0x00 };
static MEMKB10 *MemKb10 = NULL;
static const s8 MOVE_TBL[14][4] = {
    { 2, 12, 1, 3 }, { 0, 13, 2, 4 }, { 1, 13, 0, 5 },
    { 5, 0, 4, 6 }, { 3, 1, 5, 7 }, { 4, 2, 3, 8 },
    { 8, 3, 7, 9 }, { 6, 4, 8, 10 }, { 7, 5, 6, 11 },
    { 11, 6, 10, 12 }, { 9, 7, 11, 13 }, { 10, 8, 9, 13 },
    { 13, 9, 13, 0 }, { 12, -1, 12, -2 },
};
static const char SKEY_OUT[3] = { 0x10, 0x11, 0x00 };

void DWCi_KB10lInit(void)
{
    AREA a = { 0, 1, S_KEY.x, S_KEY.y };
    int num;
    int ix;
    int i, j;
    u16 buf[2];

    MemKb10 = DWCi_HEAPlAllocEx(sizeof(MEMKB10), 4);

    MemKb10->input = 31;
    MemKb10->focus = 0;
    MemKb10->eraseFlag = true;
    MemKb10->inputFlag = true;
    MemKb10->shiftFlag = true;

    for (i = 0; i < 10; i++)
    {
        MemKb10->key[i] = DWCi_CEINlSetExObj(0, 54);
        G2_SetOBJEffect(MemKb10->key[i], GX_OAM_EFFECT_NODISPLAY, 0);
        G2_SetOBJPriority(MemKb10->key[i], 3);
    }
    for (i = 0; i < 2; i++)
    {
        MemKb10->skey[i] = DWCi_CEINlSetExObj(0, CN_SKEY[i]);
        G2_SetOBJEffect(MemKb10->skey[i], GX_OAM_EFFECT_NODISPLAY, 0);
        G2_SetOBJPriority(MemKb10->skey[i], 3);
    }
    for (i = 0; i < 2; i++)
    {
        MemKb10->button[i] = DWCi_CEINlSetExCell(0, CN_BTN[i], true);
        DWCi_CELLlSetEffect(MemKb10->button[i], -1, GX_OAM_EFFECT_NODISPLAY, 0);
        DWCi_CELLlSetPriority(MemKb10->button[i], -1, 3);
    }

    buf[1] = 0;

    for (i = 0; i < 4; i++)
    {
        MemKb10->canv[i] = DWCi_FNTlFormEx(0, S_CANV.x, S_CANV.y, false, &num, 0);
        a.l = 0;
        ix = i * 3;
        for (j = 0; j < 3; j++, ix++, a.l += 32)
        {
            buf[0] = KEY_CHR[ix];
            DWCi_FNTlDrawRect(MemKb10->canv[i], a.l, a.t, a.w, a.h, 2, 0x480, buf);
        }
        MemKb10->cellCanv[i] = DWCi_CELLlForm(0, num, false);
    }

    MemKb10->cellFocus = DWCi_CEINlSetExCell(0, 68, true);
    DWCi_CELLlSetEffect(MemKb10->cellFocus, -1, GX_OAM_EFFECT_NODISPLAY, 0);
    DWCi_CELLlSetPriority(MemKb10->cellFocus, -1, 2);

    MemKb10->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskStart0, NULL, 120);
    disp(0, 192);
}

void DWCi_KB10lEnd(void)
{
    DWCi_CELLlDelete(MemKb10->cellFocus);

    DWCi_TSKlChangeFunc(MemKb10->task, (void (*)(void *, void *))taskEnd0);
}

int DWCi_KB10lGet(void)
{
    return MemKb10->input;
}

void DWCi_KB10lSetErase(bool enable)
{
    MemKb10->eraseFlag = enable;
}

void DWCi_KB10lSetInput(bool enable)
{
    MemKb10->inputFlag = enable;
}

void DWCi_KB10lSetShift(bool enable)
{
    MemKb10->shiftFlag = enable;
}

bool DWCi_KB10lIsInit(void)
{
    return MemKb10 != NULL;
}

/* Row `line` slides up to its place, then the next row starts. */
#define TASK_START(line, next)                                                  \
    static void taskStart##line(void *task)                                     \
    {                                                                           \
        int x, y;                                                               \
                                                                                \
        G2_GetOBJPosition(MemKb10->key[(line) * 3], &x, &y);                    \
        y -= 12;                                                                \
        if (y > C_KEY[(line) * 3].y)                                            \
        {                                                                       \
            disp((line), y);                                                    \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            disp((line), C_KEY[(line) * 3].y);                                  \
            disp((line) + 1, 192);                                              \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))next);          \
        }                                                                       \
    }

TASK_START(0, taskStart1)
TASK_START(1, taskStart2)
TASK_START(2, taskStart3)
TASK_START(3, taskStart4)

static void taskStart4(void *task)
{
    /* the buttons' row */
    int x, y;

    DWCi_CELLlGetPosition(MemKb10->button[0], 0, &x, &y);
    y -= 12;
    if (y > C_BTN[0].y)
    {
        disp(4, y);
    }
    else
    {
        disp(4, C_BTN[0].y);
        dispFocus();
        DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))taskMain);
    }
}

static void taskMain(void)
{
    touchTriger();

    touchRelease();

    touch();

    key();
}

static void touchTriger(void)
{
    RECT r;
    int i;

    if (!DWCi_TPlCheckTrigger(&DWCi_R_SCR))
    {
        return;
    }

    MemKb10->push = -1;

    for (i = 0; i < 10; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            if (!MemKb10->inputFlag)
            {
                DWCi_SNDlPlay(9);
                return;
            }
            DWCi_SNDlPlay(0);
            MemKb10->push = i;
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY, &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            if ((i == 0 && !MemKb10->eraseFlag) || (i == 1 && !MemKb10->shiftFlag))
            {
                DWCi_SNDlPlay(9);
                return;
            }
            DWCi_SNDlPlay(0);
            MemKb10->push = i + 10;
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            DWCi_SNDlPlay(0);
            MemKb10->push = i + 12;
            return;
        }
    }
}

static void touchRelease(void)
{
    RECT r;
    int i;

    MemKb10->input = 0;
    if (!DWCi_TPlCheckRelease(&DWCi_R_SCR))
    {
        return;
    }

    for (i = 0; i < 10; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb10->push != i)
            {
                return;
            }
            MemKb10->input = KEY_OUT[i];
            MemKb10->focus = i;
            dispFocus();
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY, &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb10->push != i + 10)
            {
                return;
            }
            MemKb10->input = SKEY_OUT[i];
            MemKb10->focus = i + 10;
            dispFocus();
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb10->push != i + 12)
            {
                return;
            }
            MemKb10->input = BTN_OUT[i];
            MemKb10->focus = i + 12;
            dispFocus();
            return;
        }
    }
}

static void touch(void)
{
    RECT r;
    int i;

    if (!DWCi_TPlCheck(&DWCi_R_SCR))
    {
        goto release;
    }

    for (i = 0; i < 10; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb10->push != i) goto release;
        exchangeBack(i);
        goto end;
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY, &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb10->push != i + 10) goto release;
        exchangeBack(i + 10);
        if (i != 0) goto end;
        /* erase held: repeats after 40 frames, then every 7 */
        if (++MemKb10->repeat < 40) return;
        if (!MemKb10->eraseFlag)
        {
            DWCi_SNDlPlay(9);
            MemKb10->push = -1;
            return;
        }
        MemKb10->input = 0x10;
        MemKb10->repeat -= 7;
        return;
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb10->push != i + 12) goto release;
        exchangeBack(i + 12);
        goto end;
    }

/* the stylus is off the pushed key */
release:
    exchangeBack(-1);
end:
    MemKb10->repeat = 0;
}

static void exchangeBack(int idx)
{
    if (idx != MemKb10->touchLast)
    {
        changeColor(idx, true);
        changeColor(MemKb10->touchLast, false);
        MemKb10->touchLast = idx;
    }
}

static void key(void)
{
    int ix;

    if (DWCi_IPTlCheckRepeat(PAD_KEY_LEFT)) moveFocus(0);
    if (DWCi_IPTlCheckRepeat(PAD_KEY_UP)) moveFocus(1);
    if (DWCi_IPTlCheckRepeat(PAD_KEY_RIGHT)) moveFocus(2);
    if (DWCi_IPTlCheckRepeat(PAD_KEY_DOWN)) moveFocus(3);

    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        ix = MemKb10->focus;
        if (ix < 10)
        {
            if (MemKb10->inputFlag)
            {
                MemKb10->input = KEY_OUT[ix];
            }
            else
            {
                DWCi_SNDlPlay(9);
            }
            return;
        }
        else if (ix - 10 < 2)
        {
            if ((ix - 10 == 0 && !MemKb10->eraseFlag) || (ix - 10 == 1 && !MemKb10->shiftFlag))
            {
                DWCi_SNDlPlay(9);
                return;
            }
            MemKb10->input = SKEY_OUT[ix - 10];
            return;
        }
        else
        {
            MemKb10->input = BTN_OUT[ix - 12];
        }
    }

    if (DWCi_IPTlCheckRepeat(PAD_BUTTON_B))
    {
        if (!MemKb10->eraseFlag)
        {
            if (!MemKb10->sound)
            {
                DWCi_SNDlPlay(9);
                MemKb10->sound = true;
            }
            return;
        }
        MemKb10->input = 0x10;
    }
    else if (DWCi_IPTlCheckRelease(PAD_BUTTON_B))
    {
        MemKb10->sound = false;
    }
}

static void disp(int line, int y)
{
    u8 N_KEY[5] = { 3, 3, 3, 1, 0 };
    u8 N_SKEY[5] = { 0, 0, 0, 2, 0 };
    u8 N_BTN[5] = { 0, 0, 0, 0, 2 };

    int ix;
    int i;

    ix = line * 3;
    for (i = 0; i < N_KEY[line]; i++)
    {
        G2_SetOBJEffect(MemKb10->key[ix], GX_OAM_EFFECT_NONE, 0);
        G2_SetOBJPosition(MemKb10->key[ix], C_KEY[ix].x, y);
        ix++;
    }

    if (line < 4)
    {
        DWCi_FNTlDisp(MemKb10->canv[line], C_KEY[line * 3].x, y, MemKb10->cellCanv[line], 2);
    }

    for (i = 0; i < N_SKEY[line]; i++)
    {
        G2_SetOBJEffect(MemKb10->skey[i], GX_OAM_EFFECT_NONE, 0);
        G2_SetOBJPosition(MemKb10->skey[i], C_SKEY[i].x, y);
    }

    for (i = 0; i < N_BTN[line]; i++)
    {
        DWCi_CELLlSetEffect(MemKb10->button[i], -1, GX_OAM_EFFECT_NONE, 0);
        DWCi_CELLlSetPosition(MemKb10->button[i], -1, C_BTN[i].x, y);
    }
}

/* the key and button palettes: released, pushed */
static const u8 CL_KEY[2] = { 2, 3 };
static const u8 CL_BTN[2] = { 4, 5 };

static void changeColor(int idx, bool push)
{
    if (idx < 0)
    {
        return;
    }
    if (idx < 10)
    {
        G2_SetOBJMode(MemKb10->key[idx], GX_OAM_MODE_NORMAL, CL_KEY[push]);
        return;
    }
    if (idx - 10 < 2)
    {
        G2_SetOBJMode(MemKb10->skey[idx - 10], GX_OAM_MODE_NORMAL, CL_KEY[push]);
        return;
    }
    DWCi_CELLlSetPalette(MemKb10->button[idx - 12], -1, GX_OAM_MODE_NORMAL, CL_BTN[push]);
}

static void dispFocus(void)
{
    int type;

    if (MemKb10->focus <= 11)
    {
        type = 68;
    }
    else
    {
        type = 69;
    }

    DWCi_CEINlSet(0, type, DWCi_CELLlGetObj(MemKb10->cellFocus, 0));
    DWCi_CELLlSetPriority(MemKb10->cellFocus, -1, 2);
    DWCi_CELLlSetPosition(MemKb10->cellFocus, -1, C_FOCUS[MemKb10->focus].x, C_FOCUS[MemKb10->focus].y);
}

static void moveFocus(int dir)
{
    s8 focus = MemKb10->focus;

    MemKb10->focus = MOVE_TBL[focus][dir];

    if (MemKb10->focus == 13 && (dir == 1 || dir == 3))
    {
        MemKb10->focusLast = focus;
    }
    else if (MemKb10->focus == -1)
    {
        if (MemKb10->focusLast == 1 || MemKb10->focusLast == 10)
        {
            MemKb10->focus = 10;
        }
        else
        {
            MemKb10->focus = 11;
        }
    }
    else if (MemKb10->focus == -2)
    {
        if (MemKb10->focusLast == 1 || MemKb10->focusLast == 10)
        {
            MemKb10->focus = 1;
        }
        else
        {
            MemKb10->focus = 2;
        }
    }

    dispFocus();
    DWCi_SNDlPlay(8);
}

/* Row 4 - `line` slides down off the screen, then the row above; `first` is the row's first OBJ. */
#define TASK_END(line, first, next)                                             \
    static void taskEnd##line(void *task)                                       \
    {                                                                           \
        GXOamAttr *obj = (first);                                               \
        int x, y;                                                               \
                                                                                \
        G2_GetOBJPosition(obj, &x, &y);                                         \
        y += 12;                                                                \
        disp(4 - (line), y);                                                    \
        if (y >= 192)                                                           \
        {                                                                       \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))next);          \
        }                                                                       \
    }

TASK_END(0, DWCi_CELLlGetObj(MemKb10->button[0], 0), taskEnd1)
TASK_END(1, MemKb10->key[9], taskEnd2)
TASK_END(2, MemKb10->key[6], taskEnd3)
TASK_END(3, MemKb10->key[3], taskEnd4)
TASK_END(4, MemKb10->key[0], taskEnd5)

static void taskEnd5(void *task)
{
    /* the keypad is down: free everything */
    int i;

    DWCi_TSKlDelete(0, task);

    for (i = 0; i < 4; i++)
    {
        DWCi_CELLlDelete(MemKb10->cellCanv[i]);
        DWCi_FNTlDelete(MemKb10->canv[i]);
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_CELLlDelete(MemKb10->button[i]);
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_OBJlDelete(MemKb10->skey[i]);
    }
    for (i = 0; i < 10; i++)
    {
        DWCi_OBJlDelete(MemKb10->key[i]);
    }

    DWCi_HEAPlFree_((void **)&MemKb10);
}
