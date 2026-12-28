/* sceneSetRakuButton1.c: the Wi-Fi setup utility's Raku Raku Musen Start setup, third scene: the exchange of
 * the settings (overlay 6). Library code.
 *
 * Raku Raku Musen Start's state (rakuraku.c) is polled every frame: state 3 (the settings arrived) saves them
 * (DWCi_RAKUlSetResult) and goes on to sceneSetRakuComplete; states 4 and 5 show the failure windows (13, 14). */
#include <stdbool.h>
#include "sceneSetRakuButton1.h"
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
#include "sceneSetRakuComplete.h"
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

void DWCi_SceneSetRakuButton1(void)
{
    Choose = 0;
    initGraphics();

    DWCi_HLlLoadSet();
    DWCi_CMNlMsgDraw(42);

    DWCi_ANIMElInitEx(2);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/xb4Multi.nsc.l", GX_LoadBG2Scr);

    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 0, 21, 8);

    DWCi_GXlVisible(0, 21);

    DWCi_ChangeScene(procInit1);
}

static void procInit1(void)
{
    if (DWCi_EFFlCheck(0))
    {
        return;
    }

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

    DWCi_BTNlEnd();

    if (!Choose)
    {
        DWCi_EFFlFade(3, 1, 1, 8);
    }
    DWCi_EFFlFade(3, 0, 21, 8);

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

    DWCi_RAKUlEnd();

    if (!Choose)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectWay);
    }
    else
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetRakuComplete);
    }
}

static void checkRaku(void)
{
    switch (DWCi_RAKUlGetState())
    {
    case 3:
        Choose = 1;
        DWCi_SNDlStop();
        DWCi_RAKUlSetResult();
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
    case 5:
        Choose = 0;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(18);
        DWCi_WINlInitEx(14, 1, true, -1, 0);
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
