/* sceneSetTestConfirm.c: the Wi-Fi setup utility's notice before the connection test (overlay 6). Library
 * code.
 *
 * The scene ends the access point search, stores a setting that a search, AOSS or Raku Raku Musen Start made (prm 1),
 * shows the window that announces the test and, once it is closed, starts the test. */
#include <stdbool.h>
#include "sceneSetTestConfirm.h"
#include "foundation.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "graphics.h"
#include "headline.h"
#include "main.h"
#include "search.h"
#include "setting.h"
#include "sound.h"
#include "window.h"
#include "sceneSetTest.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);

void DWCi_SceneSetTestConfirm(void)
{
    int prm;

    DWCi_SEARCHlEnd();
    DWCi_GetParam2_(NULL, (void **)&prm);
    initGraphics();
    DWCi_COMMENTlDispEx(49, -1, 0);
    if (prm != 2)
    {
        DWCi_HLlLoadSet();
    }
    if (prm == 1)
    {
        DWCi_SETTINGlSet();
    }
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/xb4None.nsc.l", GX_LoadBG2Scr);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 1, 1, 8);
    DWCi_EFFlFade(2, 0, 20, 8);
    DWCi_GXlVisible(1, 1);
    DWCi_GXlVisible(0, 20);
    DWCi_ChangeScene(procInit1);
}

static void procInit1(void)
{
    int MESSAGE_IDS[3] = { 43, 43, 73 };
    int prm;

    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_GetParam2_(NULL, (void **)&prm);
    DWCi_WINlInitEx(MESSAGE_IDS[prm], 1, TRUE, -1, 0);
    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();
    if (DWCi_WINlGet() != 0)
    {
        return;
    }
    DWCi_SNDlPlay(6);
    DWCi_WINlEnd();
    DWCi_SNDlPlay(6);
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
    DWCi_EFFlFade(3, 0, 20, 8);
    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_GXlInvisible(0, 20);
    DWCi_SetParam_(NULL, (void *)1);
    DWCi_ChangeScene(DWCi_SceneSetTest);
}
