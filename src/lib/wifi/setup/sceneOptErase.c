/* sceneOptErase.c: the Wi-Fi setup utility's erase-the-settings screen: a confirmation, then the erasing
 * itself (overlay 6). Library code.
 *
 * A asks the question in a window (message 24); a yes (Choose) keeps the top screen and goes on to
 * DWCi_SceneOptErase1, which erases; B or a no goes back to the options menu. */
#include <stdbool.h>
#include "sceneOptErase.h"
#include "foundation.h"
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
#include "window.h"
#include "sceneOptMenu.h"
#include "sceneOptErase1.h"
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
static void procConfirm(void);
static void procConfirm1(void);

static u8 Choose;               /* 1 once the erasing was confirmed */

void DWCi_SceneOptErase(void)
{
    Choose = 0;
    initGraphics();
    DWCi_HLlLoad(18);
    DWCi_COMMENTlDispEx(59, -1, 0);
    DWCi_CMNlMsgDraw(23);
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/yb5Multi.nsc.l", GX_LoadBG2Scr);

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
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_CMNlButton(3);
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
        DWCi_ChangeScene(endScene);
        break;
    case 1:
        DWCi_SNDlPlay(6);
        DWCi_WINlInitEx(24, 0, true, -1, 0);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procConfirm);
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
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMenu);
    }
    else
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptErase1);
    }
}

static void procConfirm(void)
{
    switch (DWCi_WINlGet())
    {
    case 1:
        DWCi_SNDlPlay(14);
        Choose = 1;
        break;
    case 0:
        DWCi_SNDlPlay(7);
        break;
    default:
        return;
    }
    DWCi_WINlEnd();
    DWCi_ChangeScene(procConfirm1);
}

static void procConfirm1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }
    DWCi_ChangeScene(endScene);
}
