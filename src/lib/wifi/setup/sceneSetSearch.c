/* sceneSetSearch.c: the Wi-Fi setup utility's search for access points (overlay 6). Library code.
 *
 * The search runs for 300 frames (B cancels it), then goes on to the access point list, or shows an error when
 * nothing was found or every access point found is one the utility cannot use (wep 2). */
#include <stdbool.h>
#include "sceneSetSearch.h"
#include "foundation.h"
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
#include "search.h"
#include "setting.h"
#include "sound.h"
#include "window.h"
#include "sceneSetApList.h"
#include "sceneSetSelectWay.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procInit2(void);
static void procScene(void);
static void isEnd(void);
static void input(void);
static void draw(void);
static void button(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void procError(void);
static void procError1(void);

static u8 Choose;               /* 1: access points found, 2: none found, 3: none usable; 0 canceled */
static u16 Count;               /* the frames the search has run */

void DWCi_SceneSetSearch(void)
{
    Count = 0;
    Choose = 0;
    initGraphics();
    DWCi_COMMENTlDispEx(51, -1, 0);
    DWCi_HLlLoadSet();
    DWCi_CMNlStep(2);
    DWCi_CMNlMsgDraw(51);
    DWCi_ANIMElInitEx(0);
    DWCi_SEARCHlInit();
    DWCi_SEARCHlBegin();
    DWCi_SNDlPlay(10);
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
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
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
    input();
    draw();
    button();
    isEnd();
}

static void isEnd(void)
{
    APINFO *info;
    int num;
    int i;

    if (++Count < 300)
    {
        return;
    }
    DWCi_SNDlStop();
    num = DWCi_SEARCHlGetApInfo(&info);
    if (num == 0)
    {
        Choose = 2;
        DWCi_WINlInitEx(15, 1, TRUE, -1, 0);
        DWCi_SNDlPlay(18);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procError);
        return;
    }
    for (i = 0; i < num; i++)
    {
        if (info[i].wep != 2)
        {
            break;
        }
    }
    if (i == num)
    {
        Choose = 3;
        DWCi_WINlInitEx(14, 1, TRUE, -1, 0);
        DWCi_SNDlPlay(18);
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procError);
        return;
    }
    Choose = 1;
    DWCi_SNDlPlay(15);
    DWCi_ChangeScene(endScene);
}

static void input(void)
{
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_SNDlStop();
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
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 21, 8);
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
    if (!DWCi_BTNlIsEnd())
    {
        return;
    }
    while (!DWCi_SEARCHlStop())
    {
    }
    DWCi_ANIMElEnd();
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_COMMENTlDelete();
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);
    if (Choose != 1)
    {
        DWCi_SEARCHlEnd();
        DWCi_SETTINGlSetSetting(DWCi_SETTIGNlGet()->idx);
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectWay);
        return;
    }
    DWCi_SetParam_(NULL, (void *)1);
    DWCi_SetParam2_(NULL, NULL);
    DWCi_ChangeScene(DWCi_SceneSetApList);
}

static void procError(void)
{
    if (DWCi_WINlGet() != 0)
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
