/* sceneMenu.c: the Wi-Fi setup utility's top menu: the connection settings or the options (overlay 6).
 * Library code.
 *
 * The two choices (FocusPos) stand side by side: 0 the connection settings (DWCi_SceneSetSelectAp), 1 the options
 * (DWCi_SceneOptMenu); left and right swap them, up and down do nothing. */
#include <stdbool.h>
#include "sceneMenu.h"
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
#include "sound.h"
#include "step.h"
#include "sceneEnd.h"
#include "sceneOptMenu.h"
#include "sceneSetSelectAp.h"
#include <nitro.h>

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
static void dispPushButton(void);

static u8 FocusPos;             /* the choice the focus stands on */
static void *Palette;           /* the push palettes */
/* per choice: its touch area and its focus frame */
static const RECT R_TOUCH[2] = { { 8, 32, 172, 160 }, { 180, 32, 248, 160 } };
static const RECT R_FOCUS[2] = { { 6, 30, 158, 146 }, { 178, 30, 234, 146 } };

void DWCi_SceneMenu(void)
{
    initGraphics();
    DWCi_HLlLoad(0);
    DWCi_COMMENTlDispEx(46, -1, 0);
    DWCi_STEPlChangeScr(4);
    DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    char PALETTE_FILE[] = "char/ybBgStep11.ncl.l";
    char *n;

    DWCi_CMNlLoadResource("char/jbBgStep1.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/jbBgStep1.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jb2Menu.nsc.l", GX_LoadBG2Scr);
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

    for (i = 0; i < sizeof(R_TOUCH) / sizeof(R_TOUCH[0]); i++)
    {
        if (DWCi_TPlCheckTrigger(&R_TOUCH[i]))
        {
            DWCi_BTNlSet(1);
            FocusPos = i;
            DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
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
        DWCi_ChangeScene(DWCi_SceneEnd);
        break;
    case 1:
        DWCi_SNDlPlay(6);
        dispPushButton();
        DWCi_ChangeScene(endScene);
        break;
    }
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
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 22, 8);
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
    DWCi_FOCUSlDelete();
    DWCi_COMMENTlDelete();
    DWCi_ARClRelease(Palette);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 20);
    switch (FocusPos)
    {
    case 0:
        DWCi_SetParam_((void *)1, NULL);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
        break;
    case 1:
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneOptMenu);
        break;
    }
}

static void moveFocus(int dir)
{
    if (dir == 1 || dir == 3)
    {
        return;
    }
    FocusPos ^= 1;
    DWCi_SNDlPlay(8);
    DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
}

static void dispPushButton(void)
{
    u8 PALETTE[] = { 1, 2 };

    DWCi_SCREENlCopyPalette(Palette, PALETTE[FocusPos], PALETTE[FocusPos]);
}
