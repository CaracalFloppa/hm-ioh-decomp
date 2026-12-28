/* sceneSetAossButton.c: the Wi-Fi setup utility's AOSS setup, first scene: the wait for the AOSS button on
 * the access point (overlay 6). Library code.
 *
 * The scene runs Buffalo's AOSS exchange (libAoss.c) while a v-blank task keeps the back button live; once AOSS
 * reports success the scene waits a further 1080 frames (Count) before it goes on to sceneSetAossComplete. */
#include <stdbool.h>
#include "sceneSetAossButton.h"
#include "anime.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "libAoss.h"
#include "main.h"
#include "sound.h"
#include "task.h"
#include "window.h"
#include "sceneSetAossComplete.h"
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
static void taskVBlank(void *, void *);
static void procError(void);
static void procError1(void);
static void procWait(void);
static void procCancel(void);

/* 1 once AOSS has set the connection up. Only procCancel clears it, so it is still 1 when the scene opens again. */
static u8 Choose;
static u16 Count;   /* the frames waited after AOSS succeeded */
static void *Task;  /* the v-blank task that reads the input while AOSS runs */

void DWCi_SceneSetAossButton(void)
{
    Count = 0;
    initGraphics();

    DWCi_HLlLoadSet();
    DWCi_COMMENTlDispEx(54, -1, 0);
    DWCi_CMNlStep(2);
    DWCi_CMNlMsgDraw(34);

    DWCi_ANIMElInitEx(0);

    DWCi_AOSSlInit();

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

    DWCi_CMNlButton(1);

    DWCi_ChangeScene(procInit2);
}

static void procInit2(void)
{
    if (DWCi_BTNlGet() == -2)
    {
        return;
    }

    Task = DWCi_TSKlForm(1, taskVBlank, NULL, 120);

    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();
    button();

    switch (DWCi_AOSSlStart())
    {
    case 0:
        return;
    case 1:
        if (Task == NULL)
        {
            return;
        }
        Choose = 1;
        DWCi_TSKlDeleteEx(1, Task);
        Task = NULL;
        DWCi_ChangeScene(procWait);
        break;
    case 2:
        if (Task == NULL)
        {
            return;
        }
        DWCi_SNDlStop();
        DWCi_WINlInitEx(12, 1, true, -1, 0);
        DWCi_SNDlPlay(9);
        DWCi_BTNlDisable();
        DWCi_TSKlDeleteEx(1, Task);
        Task = NULL;
        DWCi_ChangeScene(procError);
        break;
    }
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
    if (DWCi_BTNlGet() == 0 && Task != NULL)
    {
        DWCi_TSKlDelete(1, Task);
        Task = NULL;
        DWCi_BTNlDisable();
        DWCi_ChangeScene(procCancel);
    }
}

static void endScene(void)
{
    DWCi_BTNlDisable();
    if (Task != NULL)
    {
        DWCi_TSKlDeleteEx(1, Task);
    }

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

    DWCi_AOSSlEnd(Choose);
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
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectWay);
    }
    else
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetAossComplete);
    }
}

static void taskVBlank(void *, void *)
{
    DWCi_IPTlRead();
    DWCi_TSKlAct(0);

    input();
    button();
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

static void procWait(void)
{
    input();
    draw();
    button();

    if (++Count < 1080)
    {
        return;
    }

    DWCi_SNDlStop();
    DWCi_ChangeScene(endScene);
}

static void procCancel(void)
{
    DWCi_SNDlStop();
    DWCi_SNDlPlay(7);

    Choose = 0;

    DWCi_ChangeScene(endScene);
}
