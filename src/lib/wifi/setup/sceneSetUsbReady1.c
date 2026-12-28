/* sceneSetUsbReady1.c: the Wi-Fi setup utility's wait for the Nintendo Wi-Fi USB Connector to register this
 * DS (overlay 6). Library code.
 *
 * The scene shows the owner's nickname and asks them to press the register button on the PC; the connector search
 * (usbap.c) reports through cbUsb. Choose records how the scene ends. */
#include <stdbool.h>
#include "sceneSetUsbReady1.h"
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
#include "sound.h"
#include "usbap.h"
#include "window.h"
#include "sceneSetSelectAp.h"
#include "sceneSetUsbComplete.h"
#include "sceneSetUsbReady.h"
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
static void cbUsb(int state);
static void procNotFound(void);
static void procNotFound1(void);
static void procBoth(void);
static void procBoth1(void);

static u8 Choose; /* 0 while waiting; 1 registered, 2 back to the choice of a connection setting, 3 try again */

void DWCi_SceneSetUsbReady1(void)
{
    OSOwnerInfo info;
    u16 buf[OS_OWNERINFO_NICKNAME_MAX + 1];

    Choose = 0;
    initGraphics();

    DWCi_HLlLoad(8);
    DWCi_CMNlStep(2);

    OS_GetOwnerInfo(&info);
    MI_CpuClear16(buf, sizeof(buf));
    MI_CpuCopy16(info.nickName, buf, info.nickNameLength * sizeof(u16));
    DWCi_CMNlMsgNameDraw(buf, 40);

    DWCi_ANIMElInitEx(0);

    DWCi_USBAPlBegin(cbUsb);

    DWCi_SNDlPlay(11);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jbBgStep3.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep3.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jb4Usb.nsc.l", GX_LoadBG2Scr);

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

    DWCi_CMNlButton(2);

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
    if (Choose)
    {
        return;
    }

    if (DWCi_BTNlGet() == 0)
    {
        Choose = 2;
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

    if (Choose == 2 || Choose == 3)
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
    if (Choose == 2 && DWCi_EFFlCheck(1))
    {
        return;
    }
    if (!DWCi_BTNlIsEnd())
    {
        return;
    }

    DWCi_USBAPlEnd();
    DWCi_ANIMElEnd();

    DWCi_FNTlDeleteBgLcd(0);
    if (Choose == 2 || Choose == 3)
    {
        DWCi_COMMENTlDelete();
        DWCi_GXlInvisible(1, 1);
    }
    DWCi_GXlInvisible(0, 21);

    if (Choose == 2)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
    }
    else if (Choose == 3)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetUsbReady);
    }
    else
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetUsbComplete);
    }
}

static void cbUsb(int state)
{
    if (Choose)
    {
        return;
    }

    switch (state)
    {
    case 0:
        Choose = 3;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(18);
        DWCi_WINlInitEx(16, 1, true, -1, 0);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procNotFound);
        break;
    case 1:
        Choose = 1;
        DWCi_SNDlStop();
        DWCi_ChangeScene(endScene);
        break;
    case 2:
        DWCi_SNDlStop();
        DWCi_USBAPlSetCallback(NULL);
        DWCi_WINlInitEx(17, 0, true, -1, 0);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procBoth);
        break;
    case 3:
        Choose = 2;
        DWCi_SNDlStop();
        DWCi_SNDlPlay(9);
        DWCi_ChangeScene(endScene);
        break;
    }
}

static void procNotFound(void)
{
    if (DWCi_WINlGet())
    {
        return;
    }

    DWCi_SNDlPlay(6);
    DWCi_WINlEnd();

    DWCi_ChangeScene(procNotFound1);
}

static void procNotFound1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }

    DWCi_ChangeScene(endScene);
}

static void procBoth(void)
{
    switch (DWCi_WINlGet())
    {
    case 1:
        Choose = 3;
        DWCi_SNDlPlay(6);
        break;
    case 0:
        Choose = 1;
        DWCi_SNDlPlay(7);
        break;
    default:
        return;
    }

    DWCi_WINlEnd();

    DWCi_ChangeScene(procBoth1);
}

static void procBoth1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }

    if (Choose == 1)
    {
        DWCi_ChangeScene(endScene);
        return;
    }

    DWCi_SNDlPlay(11);
    DWCi_BTNlEnable();
    Choose = 0;
    DWCi_USBAPlSetCallback(cbUsb);

    DWCi_ChangeScene(procScene);
}
