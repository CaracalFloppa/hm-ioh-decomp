/* sceneSetUsbReady.c: the Wi-Fi setup utility's first Nintendo Wi-Fi USB Connector scene (overlay 6). Library
 * code.
 *
 * The scene explains the connector setup with two buttons: going on (A) leads to sceneSetUsbReady1, going back (B)
 * to the choice of a connection setting. Choose records which. */
#include <stdbool.h>
#include "sceneSetUsbReady.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "sound.h"
#include "sceneSetSelectAp.h"
#include "sceneSetUsbReady1.h"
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

static u8 Choose; /* 1 once the player went on to sceneSetUsbReady1 */

void DWCi_SceneSetUsbReady(void)
{
    Choose = 0;
    initGraphics();

    DWCi_HLlLoad(8);
    DWCi_COMMENTlDispEx(56, -1, 0);
    DWCi_CMNlStep(1);

    DWCi_CMNlMsgDraw(39);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jbBgStep2.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep2.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/xb3Multi.nsc.l", GX_LoadBG2Scr);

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

    DWCi_CMNlButton(6);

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
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        DWCi_BTNlSet(1);
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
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

    DWCi_FNTlDeleteBgLcd(0);
    if (!Choose)
    {
        DWCi_COMMENTlDelete();
        DWCi_GXlInvisible(1, 1);
    }
    DWCi_GXlInvisible(0, 21);

    if (!Choose)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
    }
    else
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetUsbReady1);
    }
}
