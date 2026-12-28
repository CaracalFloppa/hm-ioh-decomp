/* sceneOptMovFailure.c: the Wi-Fi setup utility's report that sending the settings to another DS failed
 * (overlay 6). Library code.
 *
 * The scene shows the message, waits for the transfer to end and offers two buttons (Choose): 0 goes back to the
 * options menu, 1 waits for a DS again. Comment keeps what DWCi_COMMENTlDispEx returned: when it is set, the
 * comment screen fades in with the scene. */
#include <stdbool.h>
#include "sceneOptMovFailure.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "main.h"
#include "move.h"
#include "sound.h"
#include "sceneOptMenu.h"
#include "sceneOptMovWait.h"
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

static u8 Choose;
static u8 Comment;

void DWCi_SceneOptMovFailure(void)
{
    initGraphics();

    DWCi_CMNlMsgDraw(32);

    Comment = DWCi_COMMENTlDispEx(60, -1, 0);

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
    DWCi_EFFlFade(2, 0, 21, 8);

    DWCi_GXlVisible(0, 21);

    if (Comment)
    {
        DWCi_EFFlFade(2, 1, 1, 8);

        DWCi_GXlVisible(1, 1);
    }

    DWCi_ChangeScene(procInit1);
}

static void procInit1(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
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
    if (!DWCi_MOVlIsEnd())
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
    case 1:
        Choose = 1;
        DWCi_SNDlPlay(6);
        break;
    case 0:
        Choose = 0;
        DWCi_SNDlPlay(7);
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
    if (Choose == 0)
    {
        DWCi_EFFlFade(3, 1, 1, 8);
    }

    DWCi_EFFlFade(3, 0, 21, 8);

    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0) || !DWCi_BTNlIsEnd())
    {
        return;
    }

    DWCi_FNTlDeleteBgLcd(0);
    if (Choose == 0)
    {
        DWCi_COMMENTlDelete();
        DWCi_GXlInvisible(1, 1);
    }

    DWCi_GXlInvisible(0, 21);

    if (Choose == 0)
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMenu);
    }
    else
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMovWait);
    }
}
