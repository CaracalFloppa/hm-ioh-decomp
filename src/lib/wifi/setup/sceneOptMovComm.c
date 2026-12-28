/* sceneOptMovComm.c: the Wi-Fi setup utility's transfer of the settings to another DS (overlay 6). Library
 * code.
 *
 * The scene shows the message, the animation and the icon while the transfer runs. cbMov, the transfer's callback,
 * takes its end: state 2 (sent: this DS's settings are erased and it gets a new Wi-Fi Connection user ID), 3 (the
 * other DS broke off) or any other (failed), kept in Choose (1, 2, 0), which picks the scene that follows. */
#include <stdbool.h>
#include "sceneOptMovComm.h"
#include "anime.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "icon.h"
#include "main.h"
#include "move.h"
#include "setting.h"
#include "sound.h"
#include "sceneOptMovComplete.h"
#include "sceneOptMovDisconnect.h"
#include "sceneOptMovFailure.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void cbMov(int state);

static u8 Choose;

void DWCi_SceneOptMovComm(void)
{
    initGraphics();

    DWCi_CMNlMsgDraw(30);

    DWCi_ANIMElInitEx(0);

    DWCi_ICONlInit(1);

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

    DWCi_MOVlChangeCallback(cbMov);

    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();
}

static void input(void)
{
}

static void draw(void)
{
}

static void endScene(void)
{
    DWCi_EFFlFade(3, 0, 21, 8);

    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    if (!DWCi_MOVlIsEnd())
    {
        return;
    }

    DWCi_ICONlEnd();

    DWCi_ANIMElEnd();

    DWCi_FNTlDeleteBgLcd(0);

    DWCi_GXlInvisible(0, 21);

    DWCi_SetParam_(NULL, (void *)1);
    if (Choose == 0)
    {
        DWCi_ChangeScene(DWCi_SceneOptMovFailure);
    }
    else if (Choose == 2)
    {
        DWCi_ChangeScene(DWCi_SceneOptMovDisconnect);
    }
    else
    {
        DWCi_ChangeScene(DWCi_SceneOptMovComplete);
    }
}

static void cbMov(int state)
{
    if (state == 2)
    {
        DWCi_SETTINGlEraseAll();
        Choose = 1;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(16);
    }
    else if (state == 3)
    {
        Choose = 2;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(18);
    }
    else
    {
        Choose = 0;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(18);
    }

    DWCi_MOVlChangeCallback(NULL);
    DWCi_MOVlEnd();
    DWCi_ChangeScene(endScene);
}
