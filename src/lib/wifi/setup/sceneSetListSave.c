/* sceneSetListSave.c: the Wi-Fi setup utility's saving of a connection's settings (overlay 6). Library code.
 *
 * The scene writes the settings (DWCi_SETTINGlSet) and shows window 68 until it closes, then fades out and returns to
 * the choice of a connection setting. */
#include <stdbool.h>
#include "sceneSetListSave.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "graphics.h"
#include "headline.h"
#include "main.h"
#include "setting.h"
#include "window.h"
#include "sceneSetSelectAp.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);

void DWCi_SceneSetListSave(void)
{
    initGraphics();

    DWCi_HLlLoadSet();
    DWCi_SETTINGlSet();

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jbBgStep3.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep3.ncl.l", GX_LoadBGPltt);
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
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    DWCi_WINlInitEx(68, 5, TRUE, -1, 0);

    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();

    if (DWCi_WINlIsInit())
    {
        return;
    }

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
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 20, 8);

    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    DWCi_COMMENTlDelete();

    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 20);

    DWCi_SetParam_((void *)2, (void *)1);
    DWCi_ChangeScene(DWCi_SceneSetSelectAp);
}
