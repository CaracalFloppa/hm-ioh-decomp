/* sceneSetSelectWay.c: the Wi-Fi setup utility's choice of how to set up a connection (overlay 6). Library
 * code.
 *
 * The four ways (FocusPos): 0 search for an access point, 1 AOSS, 2 Raku Raku Musen Start, 3 set it up by hand.
 * DWCi_Flag(1) picks one of two screen layouts (the first has no button for way 2); outside Japanese the focus
 * never starts on way 2. */
#include <stdbool.h>
#include "sceneSetSelectWay.h"
#include "foundation.h"
#include "archive.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "screen.h"
#include "setting.h"
#include "sound.h"
#include "sceneSetAossButton.h"
#include "sceneSetList.h"
#include "sceneSetRakuReady.h"
#include "sceneSetSearch.h"
#include "sceneSetSelectAp.h"
#include <nitro.h>
#include <dwc.h>

static void initGraphics(void);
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
static void moveFocus(int dir);
static void dispPush(void);

static s8 FocusLast;            /* the way the focus returns to (-2 in MOVE_TBL) */
static s8 FocusPos;             /* the way the focus stands on */
static u8 Choose;               /* 1 once a way was chosen */
static void *Palette;           /* the push palettes */
static const s8 MSG_IDX[7] = { 3, -1, -1, -1, -1, -1, 6 };
/* per layout and way: the way left, up, right and down of it (-1 none, -2 FocusLast) */
static const s8 MOVE_TBL[2][4][4] = {
    { { -1, -2, -1, -2 }, { 3, 0, 3, 0 }, { -1, -1, -1, -1 }, { 1, 0, 1, 0 } },
    { { -1, -2, -1, -2 }, { 3, 0, 2, 0 }, { 1, 0, 3, 0 }, { 2, 0, 1, 0 } },
};
/* per layout and way: its focus frame and its touch area */
static const RECT R_FOCUS[2][4] = {
    { { 6, 30, 234, 78 }, { 6, 98, 112, 146 }, { 0, 0, 0, 0 }, { 128, 98, 234, 146 } },
    { { 6, 30, 234, 78 }, { 6, 98, 86, 146 }, { 102, 98, 182, 146 }, { 198, 98, 234, 146 } },
};
static const RECT R_TOUCH[2][4] = {
    { { 8, 32, 248, 92 }, { 8, 100, 126, 160 }, { 0, 0, 0, 0 }, { 131, 100, 248, 160 } },
    { { 8, 32, 248, 92 }, { 8, 100, 100, 160 }, { 104, 100, 196, 160 }, { 200, 100, 248, 160 } },
};

void DWCi_SceneSetSelectWay(void)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();

    Choose = 0;
    if (FocusLast == 0)
    {
        FocusLast = 1;
    }
    if (DWCi_Language() != DWC_LANGUAGE_JAPANESE)
    {
        if (FocusPos == 2)
        {
            FocusPos = 0;
        }
        if (FocusLast == 2)
        {
            FocusLast = 1;
        }
    }
    initGraphics();
    DWCi_HLlLoadSet();
    DWCi_COMMENTlDispEx(50, MSG_IDX[DWCi_Language()], info->idx + 1);
    DWCi_CMNlStep(1);
    DWCi_FOCUSlDisp4(R_FOCUS[DWCi_Flag(1)][FocusPos].l, R_FOCUS[DWCi_Flag(1)][FocusPos].r,
                     R_FOCUS[DWCi_Flag(1)][FocusPos].t, R_FOCUS[DWCi_Flag(1)][FocusPos].b);
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    char PALETTE_FILE[] = "char/ybBgStep21.ncl.l";
    char *n;

    DWCi_CMNlLoadResource("char/jbBgStep2.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep2.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jb3Way.nsc.l", GX_LoadBG2Scr);
    n = DWCi_Char(PALETTE_FILE);
    Palette = DWCi_ARClReadEx(n, NULL, 4);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 1, 1, 8);
    DWCi_EFFlFade(2, 0, 20, 8);
    DWCi_GXlVisible(1, 1);
    DWCi_GXlVisible(0, 20);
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

    for (i = 0; i < sizeof(R_TOUCH[0]) / sizeof(R_TOUCH[0][0]); i++)
    {
        if (DWCi_TPlCheckTrigger(&R_TOUCH[DWCi_Flag(1)][i]))
        {
            DWCi_BTNlSet(1);
            FocusPos = i;
            DWCi_FOCUSlDisp4(R_FOCUS[DWCi_Flag(1)][FocusPos].l, R_FOCUS[DWCi_Flag(1)][FocusPos].r,
                             R_FOCUS[DWCi_Flag(1)][FocusPos].t, R_FOCUS[DWCi_Flag(1)][FocusPos].b);
            return;
        }
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        DWCi_BTNlSet(1);
    }
    else if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_UP))
    {
        moveFocus(1);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_DOWN))
    {
        moveFocus(3);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_LEFT))
    {
        moveFocus(0);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_RIGHT))
    {
        moveFocus(2);
    }
}

static void draw(void)
{
}

static void button(void)
{
    switch (DWCi_BTNlGet())
    {
    case 0:
        DWCi_SNDlPlay(7);
        break;
    case 1:
        DWCi_SNDlPlay(6);
        dispPush();
        Choose = 1;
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
    if (Choose)
    {
        DWCi_BTNlEnd();
    }
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 20, 8);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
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
    DWCi_FOCUSlDelete();
    DWCi_COMMENTlDelete();
    DWCi_ARClRelease(Palette);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 20);
    if (!Choose)
    {
        DWCi_SetParam_((void *)2, NULL);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
        return;
    }
    switch (FocusPos)
    {
    case 0:
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSearch);
        break;
    case 1:
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetAossButton);
        break;
    case 2:
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetRakuReady);
        break;
    case 3:
        DWCi_SetParam_((void *)2, NULL);
        DWCi_SetParam2_(NULL, NULL);
        DWCi_SetListReturn(1);
        DWCi_ChangeScene(DWCi_SceneSetList);
        break;
    }
}

static void moveFocus(int dir)
{
    s8 prev;
    s8 next;

    prev = FocusPos;
    next = MOVE_TBL[DWCi_Flag(1)][prev][dir];
    if (next == -1)
    {
        return;
    }
    if (next == 0)
    {
        FocusLast = prev;
    }
    if (next == -2)
    {
        FocusPos = FocusLast;
    }
    else
    {
        FocusPos = next;
    }
    DWCi_SNDlPlay(8);
    DWCi_FOCUSlDisp4(R_FOCUS[DWCi_Flag(1)][FocusPos].l, R_FOCUS[DWCi_Flag(1)][FocusPos].r,
                     R_FOCUS[DWCi_Flag(1)][FocusPos].t, R_FOCUS[DWCi_Flag(1)][FocusPos].b);
}

static void dispPush(void)
{
    u8 PUSHED_PALETTE_NO[4] = { 1, 2, 3, 4 };

    DWCi_SCREENlCopyPalette(Palette, PUSHED_PALETTE_NO[FocusPos], PUSHED_PALETTE_NO[FocusPos]);
}
