/* sceneSetApList.c: the Wi-Fi setup utility's list of the access points a search found (overlay 6). Library
 * code.
 *
 * The list shows four access points at a time, 28 pixels a row, with each one's security and signal strength as
 * objects; Pos is the list's scroll position in pixels and Focus the row chosen (4 is the "search again" button).
 * The scroll bar, the d-pad and L / R scroll it four pixels a frame (taskUp, taskDown). Choosing an access point
 * takes its SSID into the setting being made and goes on to the WEP key entry or straight to the connection
 * test; one whose security the utility cannot set up shows an error window instead. */
#include <stdbool.h>
#include "sceneSetApList.h"
#include "foundation.h"
#include "heap.h"
#include "archive.h"
#include "button.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "obj.h"
#include "screen.h"
#include "scrollBar.h"
#include "search.h"
#include "setting.h"
#include "sound.h"
#include "str.h"
#include "task.h"
#include "window.h"
#include "sceneSetEdit32.h"
#include "sceneSetSearch.h"
#include "sceneSetSelectWay.h"
#include "sceneSetTestConfirm.h"
#include <nitro.h>

typedef struct tagMEMSSAL
{
    APINFO *info;               /* the access points found */
    void *back;                 /* the list's background screen */
    void *pltt;                 /* the button palettes */
    void *canv;                 /* the text canvas the SSIDs are drawn on */
    GXOamAttr *objWep[5];       /* per row shown: the security object */
    GXOamAttr *objLevel[5];     /* and the signal strength object */
    void *task;                 /* the scroll task running */
    void *taskV;                /* the V-blank task */
    u16 distScroll;             /* the scroll range in pixels */
    u16 nameWep[3];             /* the security objects' characters, per security kind */
    u16 nameLv[4];              /* the signal objects' characters, per strength */
    s8 push;                    /* the row the stylus came down on */
    u8 apNum;
    u8 apIdx;                   /* the access point chosen */
    u8 distBar;                 /* the scroll bar's range */
    u8 choose;                  /* the list was left by choosing (not by B) */
    u8 disp;                    /* frames until the list redraws while the bar is dragged */
    bool renew;                 /* the scroll offset changed (taskVBlank sets the registers) */
    bool scroll;                /* the bar is being dragged */
    bool sound[2];              /* the "can't" sound has played (bar, keys) */
} MEMSSAL;

static void initGraphics(void);
static void initScrollBar(void);
static void getCharName(void);
static void procInit(void);
static void procInit1(void);
static void procInit2(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void button(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void drawApInfo(void);
static void drawAp(int ap, int column);
static void drapApObj(int apNo, int column);
static void setOffset(void);
static void taskUp(void *task);
static void taskDown(void *task);
static void taskVBlank(void);
static void dispFocus(void);
static void moveFocus(int dir);
static void scrollUp(void);
static void scrollDown(void);
static void dispPushButton(void);
static void procError(void);
static void procError1(void);

static u8 Focus;
static u16 Pos;
static const u8 CELL_WEP[3] = { 46, 45, 51 };
static MEMSSAL *MemSsal;
static const u8 CELL_LV[4] = { 24, 23, 22, 21 };
/* the rows' and the search button's touch areas and focus frames */
static const RECT R_FOCUS[5] = {
    { 4, 46, 219, 63 }, { 4, 74, 219, 91 }, { 4, 102, 219, 119 }, { 4, 130, 219, 147 }, { 130, 24, 240, 44 },
};
static const RECT R_TOUCH[5] = {
    { 7, 50, 208, 76 }, { 7, 78, 208, 104 }, { 7, 106, 208, 132 }, { 7, 134, 208, 160 }, { 133, 27, 253, 44 },
};

void DWCi_SceneSetApList(void)
{
    int prm;

    MemSsal = DWCi_HEAPlAllocEx(sizeof(MEMSSAL), 4);
    DWCi_GetParam2_((void **)&prm, NULL);
    if (prm == 0)
    {
        Focus = 0;
        Pos = 0;
    }
    MemSsal->apNum = DWCi_SEARCHlGetApInfo(&MemSsal->info);
    initGraphics();
    DWCi_HLlLoadSet();
    DWCi_COMMENTlDispEx(52, -1, 0);
    DWCi_CMNlStep(2);
    initScrollBar();
    getCharName();
    MemSsal->canv = DWCi_FNTlFormBgEx(0, 0);
    MemSsal->taskV = DWCi_TSKlForm(1, (void (*)(void *, void *))taskVBlank, NULL, 110);
    drawApInfo();
    dispFocus();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    char BACKGROUND_FILE[] = "char/xb4ApListBack.nsc.l";
    char PUSHED_PALETTE_FILE[] = "char/ybBgStep31.ncl.l";
    char *n;

    DWCi_CMNlLoadResource("char/jb4ApList.nsc.l", GX_LoadBG3Scr);
    n = DWCi_Char(BACKGROUND_FILE);
    MemSsal->back = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_SCREENlInit(MemSsal->back);
    DWCi_SCREENlRenew();
    n = DWCi_Char(PUSHED_PALETTE_FILE);
    MemSsal->pltt = DWCi_ARClReadEx(n, NULL, 4);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(3);
    G2_SetBG1Priority(2);
    G2_SetBG2Priority(3);
    G2_SetBG3Priority(2);
}

static void initScrollBar(void)
{
    int kind;
    int pos = 0;

    MemSsal->distScroll = (MemSsal->apNum - 4) * 28;
    if (MemSsal->apNum <= 4)
    {
        kind = 0;
        MemSsal->distBar = 0;
    }
    else if (MemSsal->apNum <= 8)
    {
        kind = 1;
        MemSsal->distBar = 31;
    }
    else
    {
        kind = 2;
        MemSsal->distBar = 55;
    }
    if (kind != 0)
    {
        pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll);
    }
    DWCi_SBlInit(kind, 85, 236, 63, pos);
}

static void getCharName(void)
{
    int num;
    int i;

    num = MemSsal->apNum;
    if (num > 5)
    {
        num = 5;
    }
    for (i = 0; i < num; i++)
    {
        MemSsal->objWep[i] = DWCi_CEINlSetExObj(0, 46);
        MemSsal->objLevel[i] = DWCi_CEINlSetExObj(0, 24);
    }
    for (i = 0; i < sizeof(CELL_WEP); i++)
    {
        DWCi_CEINlSet(0, CELL_WEP[i], MemSsal->objWep[0]);
        MemSsal->nameWep[i] = G2_GetOBJCharName(MemSsal->objWep[0]);
    }
    for (i = 0; i < sizeof(CELL_LV); i++)
    {
        DWCi_CEINlSet(0, CELL_LV[i], MemSsal->objLevel[0]);
        MemSsal->nameLv[i] = G2_GetOBJCharName(MemSsal->objLevel[0]);
    }
    for (i = 0; i < num; i++)
    {
        G2_SetOBJPriority(MemSsal->objWep[i], 3);
        G2_SetOBJPriority(MemSsal->objLevel[i], 3);
    }
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 1, 1, 8);
    DWCi_EFFlFade(2, 0, 29, 8);
    DWCi_GXlVisible(1, 1);
    DWCi_GXlVisible(0, 29);
    DWCi_ChangeScene(procInit1);
}

static void procInit1(void)
{
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_CMNlButton(0);
    DWCi_ChangeScene(procInit2);
}

static void procInit2(void)
{
    if (DWCi_BTNlGet() == -2)
    {
        return;
    }
    DWCi_BTNlEnable();
    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();
    button();
}

static void input(void)
{
    int i;

    if (MemSsal->task != NULL || MemSsal->scroll)
    {
        return;
    }
    if (DWCi_TPlCheckTrigger(&DWCi_R_SCR))
    {
        MemSsal->push = -1;
        for (i = 0; i < sizeof(R_TOUCH) / sizeof(R_TOUCH[0]); i++)
        {
            if (DWCi_TPlCheckTrigger(&R_TOUCH[i]))
            {
                if (i < 4)
                {
                    MemSsal->push = i;
                    break;
                }
                DWCi_BTNlSet(1);
                Focus = i;
                dispFocus();
                return;
            }
        }
    }
    if (DWCi_TPlCheckRelease(&DWCi_R_SCR))
    {
        for (i = 0; i < 4; i++)
        {
            if (DWCi_TPlCheckRelease(&R_TOUCH[i]))
            {
                if (MemSsal->push != i)
                {
                    break;
                }
                if (i >= MemSsal->apNum)
                {
                    DWCi_SNDlPlay(9);
                    break;
                }
                DWCi_BTNlSet(1);
                Focus = i;
                dispFocus();
                return;
            }
        }
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        DWCi_BTNlSet(1);
        DWCi_SBlDisable();
        return;
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
        return;
    }
    if (DWCi_IPTlCheckRepeat(PAD_BUTTON_L))
    {
        scrollDown();
        return;
    }
    if (DWCi_IPTlCheckRelease(PAD_BUTTON_L))
    {
        MemSsal->sound[1] = false;
        return;
    }
    if (DWCi_IPTlCheckRepeat(PAD_BUTTON_R))
    {
        scrollUp();
        return;
    }
    if (DWCi_IPTlCheckRelease(PAD_BUTTON_R))
    {
        MemSsal->sound[1] = false;
        return;
    }
    if (DWCi_IPTlCheckRepeat(PAD_KEY_UP))
    {
        moveFocus(1);
        return;
    }
    if (DWCi_IPTlCheckRelease(PAD_KEY_UP))
    {
        MemSsal->sound[1] = false;
        return;
    }
    if (DWCi_IPTlCheckRepeat(PAD_KEY_DOWN))
    {
        moveFocus(3);
        return;
    }
    if (DWCi_IPTlCheckRelease(PAD_KEY_DOWN))
    {
        MemSsal->sound[1] = false;
    }
}

static void draw(void)
{
    int def;

    if (MemSsal->task != NULL)
    {
        return;
    }
    if (MemSsal->disp != 0)
    {
        MemSsal->disp--;
    }
    switch (DWCi_SBlGetState())
    {
    case 1:
        MemSsal->scroll = true;
        DWCi_BTNlDisable();
        break;
    case 2:
        if (MemSsal->disp != 0)
        {
            break;
        }
        DWCi_FOCUSlDelete();
        Pos = FX_DivS32(DWCi_SBlGet() * MemSsal->distScroll, MemSsal->distBar);
        drawApInfo();
        MemSsal->disp = 4;
        break;
    case 3:
        MemSsal->scroll = false;
        DWCi_BTNlEnable();
        Pos = FX_DivS32(DWCi_SBlGet() * MemSsal->distScroll, MemSsal->distBar);
        DWCi_SNDlPlay(19);
        drawApInfo();
        def = FX_ModS32(Pos, 28);
        if (def == 0)
        {
            dispFocus();
        }
        else if (def < 14)
        {
            MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
        }
        else
        {
            MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
        }
        break;
    case 4:
        if (Pos == 0)
        {
            if (!MemSsal->sound[0])
            {
                DWCi_SNDlPlay(9);
                MemSsal->sound[0] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
        }
        break;
    case 6:
        if (MemSsal->apNum <= 4 || Pos == MemSsal->distScroll)
        {
            if (!MemSsal->sound[0])
            {
                DWCi_SNDlPlay(9);
                MemSsal->sound[0] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
        }
        break;
    case 5:
    case 7:
        MemSsal->sound[0] = false;
        break;
    }
}

static void button(void)
{
    int idx;

    if (MemSsal->task != NULL || MemSsal->scroll)
    {
        return;
    }
    switch (DWCi_BTNlGet())
    {
    case 0:
        DWCi_SNDlPlay(7);
        break;
    case 1:
        if (Focus == 4)
        {
            MemSsal->choose = 1;
            DWCi_SNDlPlay(6);
            dispPushButton();
            break;
        }
        idx = Focus + FX_DivS32(Pos, 28);
        if (MemSsal->info[idx].wep == 2)
        {
            DWCi_SNDlPlay(9);
            DWCi_SBlDisable();
            DWCi_BTNlDisable();
            DWCi_WINlInitEx(14, 1, true, -1, 0);
            DWCi_ChangeScene(procError);
            return;
        }
        MemSsal->choose = 1;
        MemSsal->apIdx = idx;
        DWCi_SNDlPlay(6);
        break;
    default:
        return;
    }
    DWCi_ChangeScene(endScene);
}

static void endScene(void)
{
    DWCi_BTNlDisable();
    DWCi_EFFlWait(8);
    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (MemSsal->choose)
    {
        DWCi_BTNlEnd();
    }
    else
    {
        DWCi_BTNlDisable();
    }
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 29, 8);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    int i;

    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    if (!DWCi_BTNlIsEnd())
    {
        return;
    }
    DWCi_TSKlDeleteEx(1, MemSsal->taskV);
    for (i = 0; i < 5; i++)
    {
        if (MemSsal->objWep[i] != NULL)
        {
            DWCi_OBJlDelete(MemSsal->objWep[i]);
        }
        if (MemSsal->objLevel[i] != NULL)
        {
            DWCi_OBJlDelete(MemSsal->objLevel[i]);
        }
    }
    DWCi_FNTlDeleteBg(MemSsal->canv);
    DWCi_SBlEnd();
    DWCi_FOCUSlDelete();
    DWCi_COMMENTlDelete();
    DWCi_SCREENlEnd();
    DWCi_ARClRelease(MemSsal->back);
    DWCi_ARClRelease(MemSsal->pltt);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 29);
    G2_SetBG0Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    if (!MemSsal->choose)
    {
        DWCi_SEARCHlEnd();
        DWCi_SETTINGlSetSetting(DWCi_SETTIGNlGet()->idx);
        DWCi_SetParam_((void *)2, NULL);
        DWCi_ChangeScene(DWCi_SceneSetSelectWay);
    }
    else if (Focus == 4)
    {
        DWCi_SEARCHlEnd();
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSearch);
    }
    else
    {
        DWCi_SETTINGlSetSsid((char *)MemSsal->info[MemSsal->apIdx].ssid);
        DWCi_SetParam_(NULL, NULL);
        if (MemSsal->info[MemSsal->apIdx].wep)
        {
            DWCi_SetParam_(NULL, (void *)1);
            DWCi_SetParam2_((void *)1, (void *)1);
            DWCi_ChangeScene(DWCi_SceneSetEdit32);
        }
        else
        {
            DWCi_SetParam_(NULL, (void *)1);
            DWCi_SetParam2_(NULL, (void *)1);
            DWCi_ChangeScene(DWCi_SceneSetTestConfirm);
        }
    }
    DWCi_HEAPlFree_((void **)&MemSsal);
}

static void drawApInfo(void)
{
    int idx;
    int num;
    int n;
    int i;

    idx = FX_DivS32(Pos, 28);
    num = MemSsal->apNum;
    DWCi_FNTlClear(MemSsal->canv, 0);
    if (num > 5)
    {
        num = 5;
    }
    n = idx;
    for (i = 0; i < num; i++)
    {
        drawAp(n, i);
        n++;
    }
    for (i = 0; i < num; i++)
    {
        drapApObj(idx++, i);
    }
    DWCi_FNTlRenewBg(MemSsal->canv);
    setOffset();
}

static void drawAp(int ap, int column)
{
    int len;
    int y;
    int n;
    int i;
    u16 buf[17];

    len = DWCi_STRlNLen((char *)MemSsal->info[ap].ssid, 32);
    y = column * 28;
    if (ap >= MemSsal->apNum)
    {
        return;
    }
    if (len <= 16)
    {
        y += 6;
    }
    MI_CpuFill8(buf, 0, sizeof(buf));
    n = MATH_MIN(len, 16);
    for (i = 0; i < n; i++)
    {
        buf[i] = MemSsal->info[ap].ssid[i];
    }
    DWCi_FNTlDrawStringEx(MemSsal->canv, 10, y, 2, 10, buf, 1);
    if (len <= 16)
    {
        return;
    }
    MI_CpuFill8(buf, 0, sizeof(buf));
    n = len - 16;
    for (i = 0; i < n; i++)
    {
        buf[i] = MemSsal->info[ap].ssid[16 + i];
    }
    DWCi_FNTlDrawStringEx(MemSsal->canv, 10, y + 12, 2, 10, buf, 1);
}

static void drapApObj(int apNo, int column)
{
    if (apNo >= MemSsal->apNum)
    {
        return;
    }
    G2_SetOBJCharName(MemSsal->objWep[column], MemSsal->nameWep[MemSsal->info[apNo].wep]);
    G2_SetOBJCharName(MemSsal->objLevel[column], MemSsal->nameLv[MemSsal->info[apNo].level]);
}

static void setOffset(void)
{
    int y;
    int num;
    int i;

    y = 54 - FX_ModS32(Pos, 28);
    num = MemSsal->apNum;
    if (num > 5)
    {
        num = 5;
    }
    for (i = 0; i < num; i++)
    {
        G2_SetOBJPosition(MemSsal->objWep[i], 179, y - 2);
        G2_SetOBJPosition(MemSsal->objLevel[i], 210, y + 1);
        y += 28;
    }
    MemSsal->renew = true;
}

static void taskUp(void *task)
{
    int def;
    int pos;

    DWCi_SBlDisable();
    DWCi_FOCUSlDelete();
    if (Pos > 4)
    {
        Pos -= 4;
    }
    else
    {
        Pos = 0;
    }
    def = FX_ModS32(Pos, 28);
    if (def == 24)
    {
        drawApInfo();
        return;
    }
    if (def > 24)
    {
        Pos += 28 - def;
        def = 0;
    }
    setOffset();
    if (def != 0)
    {
        return;
    }
    pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll);
    DWCi_SBlSet(pos);
    DWCi_SBlEnable();
    dispFocus();
    MemSsal->task = NULL;
    DWCi_TSKlDelete(0, task);
}

static void taskDown(void *task)
{
    int def;
    int pos;

    DWCi_SBlDisable();
    DWCi_FOCUSlDelete();
    Pos += 4;
    def = FX_ModS32(Pos, 28);
    if (def >= 4)
    {
        setOffset();
        return;
    }
    Pos -= def;
    drawApInfo();
    pos = FX_DivS32(Pos * MemSsal->distBar, MemSsal->distScroll);
    DWCi_SBlSet(pos);
    DWCi_SBlEnable();
    dispFocus();
    MemSsal->task = NULL;
    DWCi_TSKlDelete(0, task);
}

static void taskVBlank(void)
{
    int ost;

    if (!MemSsal->renew)
    {
        return;
    }
    ost = FX_ModS32(Pos, 28) - 50;
    G2_SetBG0Offset(0, ost);
    G2_SetBG2Offset(0, ost);
    MemSsal->renew = false;
}

static void dispFocus(void)
{
    int kind;

    if (Focus < 4)
    {
        kind = 2;
    }
    else
    {
        kind = 3;
    }
    DWCi_FOCUSlDisp(kind, R_FOCUS[Focus].l, R_FOCUS[Focus].r, R_FOCUS[Focus].t);
}

static void moveFocus(int dir)
{
    bool move = true;

    switch (Focus)
    {
    case 0:
        if (dir == 1)
        {
            if (Pos == 0)
            {
                Focus = 4;
                break;
            }
            DWCi_SNDlPlay(19);
            MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
            return;
        }
        if (MemSsal->apNum > 1)
        {
            Focus++;
        }
        else
        {
            move = false;
        }
        break;
    case 1:
    case 2:
        if (dir == 1)
        {
            Focus--;
            break;
        }
        if (MemSsal->apNum > Focus + 1)
        {
            Focus++;
        }
        else
        {
            move = false;
        }
        break;
    case 3:
        if (dir == 1)
        {
            Focus--;
            break;
        }
        scrollDown();
        return;
    case 4:
        if (dir == 1)
        {
            move = false;
            break;
        }
        Pos = 0;
        Focus = 0;
        drawApInfo();
        DWCi_SBlSet(0);
        break;
    }
    if (!move)
    {
        if (!MemSsal->sound[1])
        {
            DWCi_SNDlPlay(9);
            MemSsal->sound[1] = true;
        }
        return;
    }
    DWCi_SNDlPlay(8);
    dispFocus();
}

static void scrollUp(void)
{
    if (Pos == 0)
    {
        if (!MemSsal->sound[1])
        {
            DWCi_SNDlPlay(9);
            MemSsal->sound[1] = true;
        }
        return;
    }
    DWCi_SNDlPlay(19);
    MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
}

static void scrollDown(void)
{
    if (Pos == MemSsal->distScroll || MemSsal->apNum <= 4)
    {
        if (!MemSsal->sound[1])
        {
            DWCi_SNDlPlay(9);
            MemSsal->sound[1] = true;
        }
        return;
    }
    DWCi_SNDlPlay(19);
    MemSsal->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
}

static void dispPushButton(void)
{
    u8 PALETTE[1] = { 2 };

    DWCi_SCREENlCopyPalette(MemSsal->pltt, PALETTE[0], PALETTE[0]);
}

static void procError(void)
{
    if (DWCi_WINlGet() != 0)
    {
        return;
    }
    DWCi_SNDlPlay(6);
    DWCi_WINlEnd();
    DWCi_ChangeScene(procError1);
}

static void procError1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }
    DWCi_BTNlEnable();
    DWCi_SBlEnable();
    DWCi_ChangeScene(procScene);
}
