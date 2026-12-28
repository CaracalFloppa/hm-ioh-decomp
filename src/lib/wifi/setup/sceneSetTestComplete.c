/* sceneSetTestComplete.c: the Wi-Fi setup utility's report that the connection test succeeded (overlay 6).
 * Library code.
 *
 * The scene reports a successful connection test for 180 frames (Count). When the utility was entered at the
 * connection settings and the test did not come from the settings list, it then ends the utility; otherwise it fades
 * out (ending the step display when there is one) and goes back to the settings list, or to the menu. */
#include <stdbool.h>
#include "sceneSetTestComplete.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "main.h"
#include "sceneEnd.h"
#include "sceneMenu.h"
#include "sceneSetList.h"
#include "step.h"
#include <nitro.h>

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void wait(void);

static u8 Count; /* the frames the message has shown */

void DWCi_SceneSetTestCompletet(void)
{
    Count = 0;
    initGraphics();

    DWCi_CMNlMsgDraw(45);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/xb4Multi.nsc.l", GX_LoadBG2Scr);

    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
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

    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    wait();
    draw();
}

static void draw(void)
{
}

static void endScene(void)
{
    int scene;

    DWCi_GetParam2_(NULL, (void **)&scene);
    if (scene)
    {
        DWCi_STEPlEnd();
    }

    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 21, 8);

    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    int scene;

    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }
    if (!DWCi_STEPlIsEnd())
    {
        return;
    }

    DWCi_FNTlDeleteBgLcd(0);
    DWCi_COMMENTlDelete();

    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);

    DWCi_SetParam_((void *)2, (void *)1);
    DWCi_GetParam2_(NULL, (void **)&scene);
    if (scene == 0)
    {
        DWCi_SetParam2_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetList);
    }
    else
    {
        DWCi_ChangeScene(DWCi_SceneMenu);
    }
}

static void wait(void)
{
    int scene;

    if (++Count < 180)
    {
        return;
    }

    DWCi_GetParam2_(NULL, (void **)&scene);
    switch (DWCi_Entry())
    {
    case 0:
        break;
    case 1:
        if (scene)
        {
            DWCi_ChangeScene(DWCi_SceneEnd);
            return;
        }
        break;
    }

    DWCi_ChangeScene(endScene);
}
