/* sceneSetRakuComplete.c: the Wi-Fi setup utility's report that Raku Raku Musen Start set the connection up
 * (overlay 6). Library code.
 *
 * The scene plays the success sound, shows its message for 120 frames (Count), then fades out and goes on to the
 * connection test (sceneSetTestConfirm). */
#include <stdbool.h>
#include "sceneSetRakuComplete.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "main.h"
#include "sceneSetTestConfirm.h"
#include "sound.h"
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

void DWCi_SceneSetRakuComplete(void)
{
    Count = 0;
    initGraphics();
    DWCi_HLlLoadSet();

    DWCi_CMNlMsgDraw(38);
    DWCi_SNDlPlay(16);

    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/xb4Multi.nsc.l", GX_LoadBG2Scr);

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
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 21, 8);

    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1) || DWCi_EFFlCheck(0))
    {
        return;
    }

    DWCi_FNTlDeleteBgLcd(0);
    DWCi_COMMENTlDelete();

    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);

    DWCi_SetParam_(NULL, NULL);
    DWCi_SetParam2_(NULL, (void *)1);
    DWCi_ChangeScene(DWCi_SceneSetTestConfirm);
}

static void wait(void)
{
    if (++Count < 120)
    {
        return;
    }

    DWCi_ChangeScene(endScene);
}
