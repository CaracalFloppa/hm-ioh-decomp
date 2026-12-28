/* sceneOptMovUser.c: the Wi-Fi setup utility's question whether to send the settings to the DS that asks for
 * them (overlay 6). Library code.
 *
 * The game's link dropped USER_NAME_RECT, which the code only reads as constants.
 *
 * The scene shows the name of the DS that asks for the settings and asks whether to send them (Choose: 0 no,
 * 1 yes). cbMov, the transfer's callback while the question is up, notes an error; then the scene goes to the
 * failure screen, back to the options menu (no) or on to the transfer (yes). */
#include <stdbool.h>
#include "sceneOptMovUser.h"
#include "foundation.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "main.h"
#include "move.h"
#include "sound.h"
#include "window.h"
#include "sceneOptMenu.h"
#include "sceneOptMovComm.h"
#include "sceneOptMovFailure.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procInit2(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void cbMov(int);

static u8 Choose;
static bool Error;

static const RECT USER_NAME_RECT = { 8, 53, 248, 81 };

void DWCi_SceneOptMovUser(void)
{
    MBUserInfo *info = DWCi_MOVlGetChild();
    void *canv = DWCi_FNTlFormBgEx(0, 0);
    u16 buf[11];

    Choose = 0;
    Error = FALSE;

    initGraphics();

    MI_CpuClear16(buf, sizeof(buf));
    MI_CpuCopy16(info->name, buf, info->nameLength * 2);
    DWCi_FNTlDrawRect(canv, USER_NAME_RECT.l, USER_NAME_RECT.t, USER_NAME_RECT.r - USER_NAME_RECT.l,
                      USER_NAME_RECT.b - USER_NAME_RECT.t, 2, 0x480, buf);
    DWCi_FNTlRenewBg(canv);

    DWCi_MOVlChangeCallback(cbMov);
    DWCi_WINlInitEx(29, 4, FALSE, -1, 0);
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jb5Move.nsc.l", GX_LoadBG2Scr);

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
    DWCi_ChangeScene(procInit2);
}

static void procInit2(void)
{
    if (DWCi_WINlGet() == -2)
    {
        return;
    }
    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();

    switch (DWCi_WINlGet())
    {
    case 0:
        Choose = 0;
        DWCi_SNDlPlay(7);
        break;
    case 1:
        Choose = 1;
        DWCi_SNDlPlay(14);
        break;
    default:
        return;
    }

    DWCi_MOVlChangeCallback(NULL);
    DWCi_WINlEnd();
    DWCi_ChangeScene(endScene);
}

static void input(void)
{
}

static void draw(void)
{
}

static void endScene(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }

    if (Choose == 0)
    {
        DWCi_EFFlFade(3, 1, 1, 8);
    }
    DWCi_EFFlFade(3, 0, 21, 8);

    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    if (!Error && Choose == 1)
    {
        DWCi_MOVlAdmitChild();
    }
    else
    {
        DWCi_MOVlEnd();
    }
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    if ((Error || Choose == 0) && !DWCi_MOVlIsEnd())
    {
        return;
    }

    DWCi_FNTlDeleteBgLcd(0);
    DWCi_GXlInvisible(0, 21);
    if (Choose == 0)
    {
        DWCi_COMMENTlDelete();
        DWCi_GXlInvisible(1, 1);
    }
    DWCi_SetParam_(NULL, (void *)1);

    if (Error)
    {
        DWCi_ChangeScene(DWCi_SceneOptMovFailure);
    }
    else if (Choose == 0)
    {
        DWCi_GXlInvisible(1, 1);
        DWCi_ChangeScene(DWCi_SceneOptMenu);
    }
    else
    {
        DWCi_ChangeScene(DWCi_SceneOptMovComm);
    }
}

static void cbMov(int)
{
    Error = TRUE;
}
