/* keyboard.c: the Wi-Fi setup utility's software keyboard (overlay 6). Library code.
 *
 * The keyboard is 47 character keys in rows of 12, 12, 12 and 11 (KEY_CHR: unshifted, shifted, caps lock), four
 * special keys (caps, shift, space, erase) and two buttons. The faces of a row's keys are one text canvas for each of
 * the three pages, drawn over the 47 key OBJs; `focus` is the key the +Control Pad moves over (MOVE_TBL: the next key
 * per direction, negative values pick a key of the row above or below by the column last left), `push` the key the
 * stylus went down on. The rows slide up one after another when the keyboard opens (taskStart0-4) and down when it
 * closes (taskEnd0-4). */
#include <stdbool.h>
#include "keyboard.h"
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

typedef struct tagMEMKB
{
    void *canv[3][4];           /* text canvases: [page][row] */
    GXOamAttr *key[47];
    GXOamAttr *skey[4];         /* caps, shift, space, erase */
    void *button[2];            /* cells */
    void *cellCanv[4];          /* the cells showing each row's canvas */
    void *cellFocus;
    void *task;
    char input;                 /* this frame's key, 0 for none */
    u8 page;                    /* 0 lower case, 1 shift, 2 caps lock */
    s8 push;                    /* the key the stylus went down on, -1 for none */
    s8 touchLast;               /* the key drawn pressed */
    s8 focusLast;               /* the key left for the special keys or buttons */
    s8 focus;
    u8 repeat;                  /* frames erase is held */
    bool eraseFlag;
    bool inputFlag;
    bool sound;                 /* the refusal sound for erase played */
} MEMKB;

static void taskStart0(void *task);
static void taskStart1(void *task);
static void taskStart2(void *task);
static void taskStart3(void *task);
static void taskStart4(void *task);
static void taskMain(void);
static void touchTriger(void);
static void touchRelease(void);
static void pushCaps(void);
static void pushShift(void);
static void touch(void);
static void exchangeBack(int idx);
static void key(void);
static void disp(int page, int line, int y);
static void changePage(int page);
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
static const COORD C_BTN[2] = { { 4, 170 }, { 132, 170 } };
static const COORD C_SKEY[4] = { { 4, 103 }, { 4, 125 }, { 4, 147 }, { 220, 81 } };
static const COORD C_KEY[47] = {
    { 4, 81 }, { 22, 81 }, { 40, 81 }, { 58, 81 }, { 76, 81 }, { 94, 81 },
    { 112, 81 }, { 130, 81 }, { 148, 81 }, { 166, 81 }, { 184, 81 }, { 202, 81 },
    { 32, 103 }, { 50, 103 }, { 68, 103 }, { 86, 103 }, { 104, 103 }, { 122, 103 },
    { 140, 103 }, { 158, 103 }, { 176, 103 }, { 194, 103 }, { 212, 103 }, { 230, 103 },
    { 37, 125 }, { 55, 125 }, { 73, 125 }, { 91, 125 }, { 109, 125 }, { 127, 125 },
    { 145, 125 }, { 163, 125 }, { 181, 125 }, { 199, 125 }, { 217, 125 }, { 235, 125 },
    { 45, 147 }, { 63, 147 }, { 81, 147 }, { 99, 147 }, { 117, 147 }, { 135, 147 },
    { 153, 147 }, { 171, 147 }, { 189, 147 }, { 207, 147 }, { 225, 147 },
};
static const COORD C_FOCUS[53] = {
    { 2, 79 }, { 20, 79 }, { 38, 79 }, { 56, 79 }, { 74, 79 }, { 92, 79 },
    { 110, 79 }, { 128, 79 }, { 146, 79 }, { 164, 79 }, { 182, 79 }, { 200, 79 },
    { 30, 101 }, { 48, 101 }, { 66, 101 }, { 84, 101 }, { 102, 101 }, { 120, 101 },
    { 138, 101 }, { 156, 101 }, { 174, 101 }, { 192, 101 }, { 210, 101 }, { 228, 101 },
    { 35, 123 }, { 53, 123 }, { 71, 123 }, { 89, 123 }, { 107, 123 }, { 125, 123 },
    { 143, 123 }, { 161, 123 }, { 179, 123 }, { 197, 123 }, { 215, 123 }, { 233, 123 },
    { 43, 145 }, { 61, 145 }, { 79, 145 }, { 97, 145 }, { 115, 145 }, { 133, 145 },
    { 151, 145 }, { 169, 145 }, { 187, 145 }, { 205, 145 }, { 223, 145 },
    { 2, 101 }, { 2, 123 }, { 2, 145 }, { 218, 79 }, { 2, 168 }, { 130, 168 },
};
static const COORD S_CANV = { 28, 2 };
static const COORD S_BTN = { 120, 18 };
static const COORD S_KEY = { 17, 18 };
static const COORD S_SKEY[4] = { { 27, 18 }, { 32, 18 }, { 40, 18 }, { 32, 18 } };
static u16 *KEY_CHR[3] = {
    L"1234567890-=qwertyuiop[]asdfghjkl;'`zxcvbnm,./\\ ",
    L"!@#$%^&*()_+QWERTYUIOP{}ASDFGHJKL:\"~ZXCVBNM<>?| ",
    L"1234567890-=QWERTYUIOP[]ASDFGHJKL;'`ZXCVBNM,./\\ ",
};
static char *KEY_OUT[3] = {
    "1234567890-=qwertyuiop[]asdfghjkl;'`zxcvbnm,./\\",
    "!@#$%^&*()_+QWERTYUIOP{}ASDFGHJKL:\"~ZXCVBNM<>?|",
    "1234567890-=QWERTYUIOP[]ASDFGHJKL;'`ZXCVBNM,./\\",
};
static const u8 CN_BTN[2] = { 60, 61 };
static const u8 CN_SKEY[4] = { 58, 59, 53, 57 };
static const char BUTTON_INPUT_CODES[3] = { 0x82, 0x83, 0x00 };
static const char SKEY_OUT[5] = { 0xff, 0xff, 0x20, 0x80, 0x00 };
static int SKEY_TOUCH_SND[4] = { 0, 0, 0, 2 };
static MEMKB *MemKb = NULL;
static const s8 MOVE_TBL[53][4] = {
    { 50, 51, 1, 47 }, { 0, 51, 2, 12 }, { 1, 51, 3, 13 }, { 2, 51, 4, 14 },
    { 3, 51, 5, 15 }, { 4, 51, 6, 16 }, { 5, 52, 7, 17 }, { 6, 52, 8, 18 },
    { 7, 52, 9, 19 }, { 8, 52, 10, 20 }, { 9, 52, 11, 21 }, { 10, 52, 50, 22 },
    { 47, 1, 13, 24 }, { 12, 2, 14, 25 }, { 13, 3, 15, 26 }, { 14, 4, 16, 27 },
    { 15, 5, 17, 28 }, { 16, 6, 18, 29 }, { 17, 7, 19, 30 }, { 18, 8, 20, 31 },
    { 19, 9, 21, 32 }, { 20, 10, 22, 33 }, { 21, 11, 23, 34 }, { 22, 50, 47, 35 },
    { 48, 12, 25, 36 }, { 24, 13, 26, 37 }, { 25, 14, 27, 38 }, { 26, 15, 28, 39 },
    { 27, 16, 29, 40 }, { 28, 17, 30, 41 }, { 29, 18, 31, 42 }, { 30, 19, 32, 43 },
    { 31, 20, 33, 44 }, { 32, 21, 34, 45 }, { 33, 22, 35, 46 }, { 34, 23, 48, 46 },
    { 49, 24, 37, 51 }, { 36, 25, 38, 51 }, { 37, 26, 39, 51 }, { 38, 27, 40, 51 },
    { 39, 28, 41, 51 }, { 40, 29, 42, 52 }, { 41, 30, 43, 52 }, { 42, 31, 44, 52 },
    { 43, 32, 45, 52 }, { 44, 33, 46, 52 }, { 45, -1, 49, 52 }, { 23, 0, 12, 48 },
    { 35, 47, 24, 49 }, { 46, 48, 36, 51 }, { 11, 52, 0, 23 }, { 52, -2, 52, -4 },
    { 51, -3, 51, -5 },
};

void DWCi_KBlInit(void)
{
    AREA a = { 0, 0, S_KEY.x, S_KEY.y };
    int num;
    int ix;
    int i, j, k;
    u16 buf[2];

    MemKb = DWCi_HEAPlAllocEx(sizeof(MEMKB), 4);

    MemKb->input = -1;
    MemKb->focus = 0;
    MemKb->eraseFlag = true;
    MemKb->inputFlag = true;

    for (i = 0; i < 47; i++)
    {
        MemKb->key[i] = DWCi_CEINlSetExObj(0, 52);
        G2_SetOBJEffect(MemKb->key[i], GX_OAM_EFFECT_NODISPLAY, 0);
        G2_SetOBJPriority(MemKb->key[i], 3);
    }
    for (i = 0; i < 4; i++)
    {
        MemKb->skey[i] = DWCi_CEINlSetExObj(0, CN_SKEY[i]);
        G2_SetOBJEffect(MemKb->skey[i], GX_OAM_EFFECT_NODISPLAY, 0);
        G2_SetOBJPriority(MemKb->skey[i], 3);
    }
    for (i = 0; i < 2; i++)
    {
        MemKb->button[i] = DWCi_CEINlSetExCell(0, CN_BTN[i], true);
        DWCi_CELLlSetEffect(MemKb->button[i], -1, GX_OAM_EFFECT_NODISPLAY, 0);
        DWCi_CELLlSetPriority(MemKb->button[i], -1, 3);
    }

    buf[1] = 0;

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 4; j++)
        {
            MemKb->canv[i][j] = DWCi_FNTlFormEx(0, S_CANV.x, S_CANV.y, false, &num, 0);
            a.l = 0;
            ix = j * 12;
            for (k = 0; k < 12; k++, ix++, a.l += 18)
            {
                buf[0] = KEY_CHR[i][ix];
                DWCi_FNTlDrawRect(MemKb->canv[i][j], a.l, a.t, a.w, a.h, 2, 0x480, buf);
            }
            if (i == 0)
            {
                MemKb->cellCanv[j] = DWCi_CELLlForm(0, num, true);
            }
        }
    }

    MemKb->cellFocus = DWCi_CEINlSetExCell(0, 64, true);
    DWCi_CELLlSetEffect(MemKb->cellFocus, -1, GX_OAM_EFFECT_NODISPLAY, 0);
    DWCi_CELLlSetPriority(MemKb->cellFocus, -1, 2);

    MemKb->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskStart0, NULL, 120);
    disp(MemKb->page, 0, 192);
}

void DWCi_KBlEnd(void)
{
    DWCi_CELLlDelete(MemKb->cellFocus);

    DWCi_TSKlChangeFunc(MemKb->task, (void (*)(void *, void *))taskEnd0);
}

int DWCi_KBlGet(void)
{
    return MemKb->input;
}

void DWCi_KBlSetErase(bool enable)
{
    MemKb->eraseFlag = enable;
}

void DWCi_KBlSetInput(bool enable)
{
    MemKb->inputFlag = enable;
}

bool DWCi_KBlIsInit(void)
{
    return MemKb != NULL;
}

/* Row `line` slides up to its place, then the next row starts. */
#define TASK_START(line, next)                                                  \
    static void taskStart##line(void *task)                                     \
    {                                                                           \
        int x, y;                                                               \
                                                                                \
        G2_GetOBJPosition(MemKb->key[(line) * 12], &x, &y);                     \
        y -= 12;                                                                \
        if (y > C_KEY[(line) * 12].y)                                           \
        {                                                                       \
            disp(MemKb->page, (line), y);                                       \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            disp(MemKb->page, (line), C_KEY[(line) * 12].y);                    \
            disp(MemKb->page, (line) + 1, 192);                                 \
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

    DWCi_CELLlGetPosition(MemKb->button[0], 0, &x, &y);
    y -= 12;
    if (y > C_BTN[0].y)
    {
        disp(MemKb->page, 4, y);
    }
    else
    {
        disp(MemKb->page, 4, C_BTN[0].y);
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

    MemKb->push = -1;

    for (i = 0; i < 47; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            if (!MemKb->inputFlag)
            {
                DWCi_SNDlPlay(9);
                return;
            }
            DWCi_SNDlPlay(0);
            MemKb->push = i;
            return;
        }
    }
    for (i = 0; i < 4; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY[i], &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            if ((i == 3 && !MemKb->eraseFlag) || (i == 2 && !MemKb->inputFlag))
            {
                DWCi_SNDlPlay(9);
                return;
            }
            DWCi_SNDlPlay(SKEY_TOUCH_SND[i]);
            MemKb->push = i + 47;
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (DWCi_TPlCheckTrigger(&r))
        {
            DWCi_SNDlPlay(0);
            MemKb->push = i + 51;
            return;
        }
    }
}

static void touchRelease(void)
{
    RECT r;
    int i;

    MemKb->input = 0;
    if (!DWCi_TPlCheckRelease(&DWCi_R_SCR))
    {
        return;
    }

    for (i = 0; i < 47; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb->push != i)
            {
                return;
            }
            MemKb->input = KEY_OUT[MemKb->page][i];
            if (MemKb->page == 1)
            {
                changePage(0);
            }
            MemKb->focus = i;
            dispFocus();
            return;
        }
    }
    for (i = 2; i < 4; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY[i], &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb->push != i + 47)
            {
                return;
            }
            MemKb->input = SKEY_OUT[i];
            if (MemKb->page == 1)
            {
                changePage(0);
            }
            MemKb->focus = i + 47;
            dispFocus();
            return;
        }
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (DWCi_TPlCheckRelease(&r))
        {
            if (MemKb->push != i + 51)
            {
                return;
            }
            MemKb->input = BUTTON_INPUT_CODES[i];
            MemKb->focus = i + 51;
            dispFocus();
            return;
        }
    }

    DWCi_Coord2Rect(&C_SKEY[0], &S_SKEY[0], &r);
    if (DWCi_TPlCheckRelease(&r))
    {
        if (MemKb->push != 47)
        {
            return;
        }
        pushCaps();
        MemKb->focus = 47;
        dispFocus();
        return;
    }
    DWCi_Coord2Rect(&C_SKEY[1], &S_SKEY[1], &r);
    if (DWCi_TPlCheckRelease(&r))
    {
        if (MemKb->push != 48)
        {
            return;
        }
        pushShift();
        MemKb->focus = 48;
        dispFocus();
    }
}

static void pushCaps(void)
{
    changePage(MemKb->page == 2 ? 0 : 2);

    DWCi_SNDlPlay(1);
}

static void pushShift(void)
{
    changePage(MemKb->page == 1 ? 0 : 1);

    DWCi_SNDlPlay(1);
}

static void touch(void)
{
    RECT r;
    int i;

    if (!DWCi_TPlCheck(&DWCi_R_SCR))
    {
        goto release;
    }

    for (i = 0; i < 47; i++)
    {
        DWCi_Coord2Rect(&C_KEY[i], &S_KEY, &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb->push != i) goto release;
        exchangeBack(i);
        goto end;
    }
    for (i = 2; i < 4; i++)
    {
        DWCi_Coord2Rect(&C_SKEY[i], &S_SKEY[i], &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb->push != i + 47) goto release;
        exchangeBack(i + 47);
        if (i != 3) return;
        /* erase held: repeats after 40 frames, then every 7 */
        if (++MemKb->repeat < 40) return;
        if (!MemKb->eraseFlag)
        {
            DWCi_SNDlPlay(9);
            MemKb->push = -1;
            return;
        }
        MemKb->input = 0x80;
        MemKb->repeat -= 7;
        return;
    }
    for (i = 0; i < 2; i++)
    {
        DWCi_Coord2Rect(&C_BTN[i], &S_BTN, &r);
        if (!DWCi_TPlCheck(&r)) continue;
        if (MemKb->push != i + 51) goto release;
        exchangeBack(i + 51);
        goto end;
    }

/* the stylus is off the pushed key */
release:
    exchangeBack(-1);
end:
    MemKb->repeat = 0;
}

static void exchangeBack(int idx)
{
    if (idx != MemKb->touchLast)
    {
        changeColor(idx, true);
        changeColor(MemKb->touchLast, false);
        MemKb->touchLast = idx;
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
        ix = MemKb->focus;
        if (ix < 47)
        {
            if (!MemKb->inputFlag)
            {
                DWCi_SNDlPlay(9);
                return;
            }
            MemKb->input = KEY_OUT[MemKb->page][ix];
            if (MemKb->page == 1) changePage(0);
            return;
        }
        else if (ix - 47 < 4)
        {
            switch (ix - 47)
            {
            case 0:
                pushCaps();
                return;
            case 1:
                pushShift();
                return;
            case 2:
                if (!MemKb->inputFlag)
                {
                    DWCi_SNDlPlay(9);
                    return;
                }
                break;
            case 3:
                if (!MemKb->eraseFlag)
                {
                    DWCi_SNDlPlay(9);
                    return;
                }
                break;
            }
            if (MemKb->page == 1) changePage(0);
            MemKb->input = SKEY_OUT[ix - 47];
            return;
        }
        else
        {
            MemKb->input = BUTTON_INPUT_CODES[ix - 51];
        }
    }

    if (DWCi_IPTlCheckRepeat(PAD_BUTTON_B))
    {
        if (!MemKb->eraseFlag)
        {
            if (!MemKb->sound)
            {
                DWCi_SNDlPlay(9);
                MemKb->sound = true;
            }
            return;
        }
        MemKb->input = 0x80;
    }
    else if (DWCi_IPTlCheckRelease(PAD_BUTTON_B))
    {
        MemKb->sound = false;
    }

    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_X))
    {
        pushCaps();
    }

    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_Y))
    {
        pushShift();
    }
}

static void disp(int page, int line, int y)
{
    u8 N_KEY[5] = { 12, 12, 12, 11, 0 };
    u8 N_SKEY[5] = { 1, 1, 1, 1, 0 };
    u8 N_BTN[5] = { 0, 0, 0, 0, 2 };

    int ix;
    int i;

    ix = line * 12;
    for (i = 0; i < N_KEY[line]; i++)
    {
        G2_SetOBJEffect(MemKb->key[ix], GX_OAM_EFFECT_NONE, 0);
        G2_SetOBJPosition(MemKb->key[ix], C_KEY[ix].x, y);
        ix++;
    }

    if (line < 4)
    {
        DWCi_FNTlDisp(MemKb->canv[page][line], C_KEY[line * 12].x, y, MemKb->cellCanv[line], 2);
    }

    ix = FX_ModS32(line + 3, 4);
    for (i = 0; i < N_SKEY[line]; i++)
    {
        G2_SetOBJEffect(MemKb->skey[ix], GX_OAM_EFFECT_NONE, 0);
        G2_SetOBJPosition(MemKb->skey[ix], C_SKEY[ix].x, y);
    }

    for (i = 0; i < N_BTN[line]; i++)
    {
        DWCi_CELLlSetEffect(MemKb->button[i], -1, GX_OAM_EFFECT_NONE, 0);
        DWCi_CELLlSetPosition(MemKb->button[i], -1, C_BTN[i].x, y);
    }
}

static void changePage(int page)
{
    int i;
    bool c = false;
    bool s = false;

    MemKb->page = page;
    for (i = 0; i < 4; i++)
    {
        disp(page, i, C_KEY[i * 12].y);
    }

    if (page == 2) c = true; else if (page == 1) s = true;
    changeColor(47, c);
    changeColor(48, s);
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
    if (idx < 47)
    {
        G2_SetOBJMode(MemKb->key[idx], GX_OAM_MODE_NORMAL, CL_KEY[push]);
        return;
    }
    if (idx - 47 < 4)
    {
        G2_SetOBJMode(MemKb->skey[idx - 47], GX_OAM_MODE_NORMAL, CL_KEY[push]);
        return;
    }
    DWCi_CELLlSetPalette(MemKb->button[idx - 51], -1, GX_OAM_MODE_NORMAL, CL_BTN[push]);
}

static void dispFocus(void)
{
    int type;

    switch (MemKb->focus)
    {
    case 47: type = 66; break;
    case 48: type = 65; break;
    case 49: type = 67; break;
    case 50: type = 65; break;
    case 51:
    case 52: type = 69; break;
    default: type = 64; break;
    }

    DWCi_CEINlSet(0, type, DWCi_CELLlGetObj(MemKb->cellFocus, 0));
    DWCi_CELLlSetPriority(MemKb->cellFocus, -1, 2);
    DWCi_CELLlSetPosition(MemKb->cellFocus, -1, C_FOCUS[MemKb->focus].x, C_FOCUS[MemKb->focus].y);
}

static void moveFocus(int dir)
{
    s8 focus = MemKb->focus;

    MemKb->focus = MOVE_TBL[focus][dir];

    if (MemKb->focus == 46 && dir == 3)
    {
        MemKb->focusLast = focus;
    }
    else if (MemKb->focus == 51 && (dir == 1 || dir == 3))
    {
        MemKb->focusLast = focus;
    }
    else if (MemKb->focus == 52 && (dir == 1 || dir == 3))
    {
        if (focus != 46)
        {
            MemKb->focusLast = focus;
        }
    }
    else if (MemKb->focus == -1)
    {
        if (MemKb->focusLast == 35 || MemKb->focusLast == 50)
        {
            MemKb->focus = 35;
        }
        else
        {
            MemKb->focus = 34;
        }
    }
    else if (MemKb->focus == -2)
    {
        switch (MemKb->focusLast)
        {
        case 0:
        case 49:
            MemKb->focus = 49;
            break;
        case 1:
        case 36:
            MemKb->focus = 36;
            break;
        case 3:
        case 38:
            MemKb->focus = 38;
            break;
        case 4:
        case 39:
            MemKb->focus = 39;
            break;
        case 5:
        case 40:
            MemKb->focus = 40;
            break;
        default:
            MemKb->focus = 37;
            break;
        }
    }
    else if (MemKb->focus == -3)
    {
        switch (MemKb->focusLast)
        {
        case 6:
        case 41:
            MemKb->focus = 41;
            break;
        case 7:
        case 42:
            MemKb->focus = 42;
            break;
        case 9:
        case 44:
            MemKb->focus = 44;
            break;
        case 10:
        case 45:
            MemKb->focus = 45;
            break;
        case 11:
        case 34:
        case 35:
        case 50:
            MemKb->focus = 46;
            break;
        default:
            MemKb->focus = 43;
            break;
        }
    }
    else if (MemKb->focus == -4)
    {
        switch (MemKb->focusLast)
        {
        case 0:
        case 49:
            MemKb->focus = 0;
            break;
        case 1:
        case 36:
            MemKb->focus = 1;
            break;
        case 3:
        case 38:
            MemKb->focus = 3;
            break;
        case 4:
        case 39:
            MemKb->focus = 4;
            break;
        case 5:
        case 40:
            MemKb->focus = 5;
            break;
        default:
            MemKb->focus = 2;
            break;
        }
    }
    else if (MemKb->focus == -5)
    {
        switch (MemKb->focusLast)
        {
        case 6:
        case 41:
            MemKb->focus = 6;
            break;
        case 7:
        case 42:
            MemKb->focus = 7;
            break;
        case 9:
        case 44:
            MemKb->focus = 9;
            break;
        case 10:
        case 45:
            MemKb->focus = 10;
            break;
        case 11:
        case 34:
            MemKb->focus = 11;
            break;
        case 35:
        case 50:
            MemKb->focus = 50;
            break;
        default:
            MemKb->focus = 8;
            break;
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
        disp(MemKb->page, 4 - (line), y);                                       \
        if (y >= 192)                                                           \
        {                                                                       \
            DWCi_TSKlChangeFunc(task, (void (*)(void *, void *))next);          \
        }                                                                       \
    }

TASK_END(0, DWCi_CELLlGetObj(MemKb->button[0], 0), taskEnd1)
TASK_END(1, MemKb->key[36], taskEnd2)
TASK_END(2, MemKb->key[24], taskEnd3)
TASK_END(3, MemKb->key[12], taskEnd4)
TASK_END(4, MemKb->key[0], taskEnd5)

static void taskEnd5(void *task)
{
    /* the keyboard is down: free everything */
    int i, j;

    DWCi_TSKlDelete(0, task);

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 4; j++)
        {
            DWCi_FNTlDelete(MemKb->canv[i][j]);
            if (i == 0)
            {
                DWCi_CELLlDelete(MemKb->cellCanv[j]);
            }
        }
    }

    for (i = 0; i < 2; i++)
    {
        DWCi_CELLlDelete(MemKb->button[i]);
    }
    for (i = 0; i < 4; i++)
    {
        DWCi_OBJlDelete(MemKb->skey[i]);
    }
    for (i = 0; i < 47; i++)
    {
        DWCi_OBJlDelete(MemKb->key[i]);
    }

    DWCi_HEAPlFree_((void **)&MemKb);
}
