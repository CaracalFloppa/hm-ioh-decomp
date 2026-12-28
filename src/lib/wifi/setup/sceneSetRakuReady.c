/* sceneSetRakuReady.c: the Wi-Fi setup utility's Raku Raku Musen Start setup, first scene: the start of Raku
 * Raku Musen Start (overlay 6). Library code.
 *
 * The scene starts Raku Raku Musen Start (DWCi_RAKUlInit) and polls its state every frame: state 1 (ready) goes on
 * to sceneSetRakuButton, state 4 shows the failure window (13). */
#include <stdbool.h>
#include "sceneSetRakuReady.h"
#include "anime.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "rakuraku.h"
#include "sound.h"
#include "window.h"
#include "sceneSetRakuButton.h"
#include "sceneSetSelectWay.h"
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
static void checkRaku(void);
static void procError(void);
static void procError1(void);

static u8 Choose; /* 1 once the scene went on */

void DWCi_SceneSetRakuReady(void)
{
    Choose = 0;
    initGraphics();

    DWCi_HLlLoadSet();
    DWCi_COMMENTlDispEx(55, -1, 0);
    DWCi_CMNlStep(2);
    DWCi_CMNlMsgDraw(36);

    DWCi_ANIMElInitEx(0);

    DWCi_SNDlPlay(11);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jbBgStep3.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep3.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/xb4Multi.nsc.l", GX_LoadBG2Scr);

    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 1, 1, 8);
    DWCi_EFFlFade(2, 0, 21, 8);

    DWCi_GXlVisible(1, 1);
    DWCi_GXlVisible(0, 21);

    DWCi_ChangeScene(procInit1);
}

static void procInit1(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    DWCi_RAKUlInit();

    DWCi_CMNlButton(1);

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
    OS_Sleep(10);

    checkRaku();
    input();
    draw();
    button();
}

static void input(void)
{
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
        return;
    }

    if (DWCi_IsLidClosed())
    {
        DWCi_BTNlSet(0);
    }
}

static void draw(void)
{
}

static void button(void)
{
    if (DWCi_BTNlGet() == 0)
    {
        DWCi_SNDlStop();
        DWCi_SNDlPlay(7);
        DWCi_ChangeScene(endScene);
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

    if (!Choose)
    {
        DWCi_BTNlEnd();
    }

    if (!Choose)
    {
        DWCi_EFFlFade(3, 1, 1, 8);
    }
    DWCi_EFFlFade(3, 0, 20, 8);

    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    if (!Choose && DWCi_EFFlCheck(1))
    {
        return;
    }
    if (!DWCi_BTNlIsEnd())
    {
        return;
    }

    DWCi_ANIMElEnd();

    DWCi_FNTlDeleteBgLcd(0);
    if (!Choose)
    {
        DWCi_COMMENTlDelete();
        DWCi_GXlInvisible(1, 1);
    }
    DWCi_GXlInvisible(0, 21);

    if (!Choose)
    {
        DWCi_RAKUlEnd();
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectWay);
    }
    else
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetRakuButton);
    }
}

static void checkRaku(void)
{
    switch (DWCi_RAKUlGetState())
    {
    case 1:
        Choose = 1;
        DWCi_ChangeScene(endScene);
        break;
    case 4:
        Choose = 0;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(9);
        DWCi_WINlInitEx(13, 1, true, -1, 0);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procError);
        break;
    }
}

static void procError(void)
{
    if (DWCi_WINlGet())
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

    DWCi_ChangeScene(endScene);
}
