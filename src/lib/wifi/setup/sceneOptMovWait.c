/* sceneOptMovWait.c: the Wi-Fi setup utility's wait for a DS that asks for the connection settings (overlay
 * 6). Library code.
 *
 * The scene starts the settings transfer module (move.c) and waits; cbMov hears whether a DS asked (on to
 * sceneOptMovUser) or the module failed (sceneOptMovFailure). The back button, or closing the lid, stops the module
 * and returns to the options menu. */
#include <stdbool.h>
#include "sceneOptMovWait.h"
#include "anime.h"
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
#include "sceneOptMovFailure.h"
#include "sceneOptMovUser.h"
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
static void cbMov(int state);

static u8 Choose; /* 0 back to the options menu, 1 a DS asked, 2 the transfer module failed */

void DWCi_SceneOptMovWait(void)
{
    DWCi_MOVlInit(cbMov);

    Choose = 0;
    initGraphics();

    DWCi_CMNlMsgDraw(28);

    DWCi_ANIMElInitEx(0);

    DWCi_SNDlPlay(11);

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
    if (!Choose)
    {
        DWCi_MOVlEnd();
    }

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
    if (!Choose && !DWCi_MOVlIsEnd())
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
    if (!Choose && !DWCi_MOVlIsEnd())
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
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMenu);
    }
    else if (Choose == 2)
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMovFailure);
    }
    else
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMovUser);
    }
}

static void cbMov(int state)
{
    DWCi_SNDlStop();

    if (state == 0)
    {
        Choose = 1;
        DWCi_SNDlPlay(16);
    }
    else
    {
        Choose = 2;
        DWCi_SNDlPlay(18);
    }

    DWCi_MOVlChangeCallback(NULL);

    DWCi_ChangeScene(endScene);
}
