/* sceneSetTest.c: the Wi-Fi setup utility's connection test (overlay 6). Library code.
 *
 * The scene starts the DWC auto connection with the setting being edited (the connection slot's type, or type 4 for
 * the USB connector) and a task that waits for it. On success (Choose) it goes on to sceneSetTestComplete; on failure
 * it stores the error code and goes to sceneSetError. Either way it first copies the backup's Wi-Fi data into the
 * first two pages of the settings map. */
#include <stdbool.h>
#include "sceneSetTest.h"
#include "anime.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "heap.h"
#include "icon.h"
#include "main.h"
#include "sceneSetError.h"
#include "sceneSetTestComplete.h"
#include "setting.h"
#include "sound.h"
#include "task.h"
#include <nitro.h>
#include <dwc.h>
#include "dwc_ac_internal.h"

static void initGraphics(void);
static void initAc(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void button(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void taskAc(void *task);
static void *acAlloc(u32, s32 size);
static void acFree(u32, void *ptr, s32);

static u8 Choose; /* the test succeeded */

static const DWCACConfig AC_CONFIG = { acAlloc, acFree, 3, 1, { 0, 0 } };

void DWCi_SceneSetTest(void)
{
    int scene;

    Choose = 0;
    initGraphics();
    DWCi_GetParam2_(NULL, (void **)&scene);
    if (scene == 0)
    {
        DWCi_COMMENTlDispEx(49, -1, 0);
    }
    DWCi_CMNlStep(2);
    if (scene == 0)
    {
        DWCi_HLlLoadSet();
    }
    DWCi_CMNlMsgDraw(44);
    DWCi_ANIMElInitEx(0);
    initAc();
    DWCi_ICONlInit(0);
    DWCi_SNDlPlay(12);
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

static void initAc(void)
{
    SETTINGINFO *info;
    DWCACConfig config;
    int scene;

    info = DWCi_SETTIGNlGet();
    MI_CpuCopy32(&AC_CONFIG, &config, sizeof(DWCACConfig));
    DWCi_GetParam2_(NULL, (void **)&scene);
    if (scene == 2)
    {
        config.option.connectType = 4;
    }
    else
    {
        config.option.connectType = (u8)(info->idx + 1);
    }
    if (!DWC_AC_Create(&config))
    {
        OS_Terminate();
    }
    if (scene == 0)
    {
        DWCi_AC_InsertApInfo(info->idx, &info->ap);
    }
    DWCi_TSKlForm(0, (void (*)(void *, void *))taskAc, NULL, 120);
}

static void procInit(void)
{
    int scene;

    DWCi_EFFlFade(2, 0, 21, 8);
    DWCi_GXlVisible(0, 21);
    DWCi_GetParam2_(NULL, (void **)&scene);
    if (scene == 0)
    {
        DWCi_EFFlFade(2, 1, 1, 8);
        DWCi_GXlVisible(1, 1);
    }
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
}

static void draw(void)
{
}

static void button(void)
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
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    DWCMemMap *map;

    map = DWCi_SETTINGlGetMemMap();
    if (!DWC_AC_Destroy())
    {
        return;
    }
    MI_CpuCopy8(DWCi_BACKUPlGetWifi(), map->page[0].wifi, sizeof(map->page[0].wifi));
    MI_CpuCopy8(DWCi_BACKUPlGetWifi(), map->page[1].wifi, sizeof(map->page[1].wifi));
    DWCi_ANIMElEnd();
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_GXlInvisible(0, 21);
    if (Choose == 0)
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetError);
    }
    else
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetTestCompletet);
    }
}

static void taskAc(void *task)
{
    int rs;

    rs = DWC_AC_Process();
    if (rs == 0)
    {
        return;
    }
    DWCi_ICONlEnd();
    DWCi_SNDlStop();
    if (rs > 0)
    {
        Choose = 1;
        DWCi_SNDlPlay(17);
    }
    else
    {
        DWCi_SetErrorCode(DWC_AC_GetStatus());
        DWCi_SNDlPlay(18);
    }
    DWCi_ChangeScene(endScene);
    DWCi_TSKlDelete(0, task);
}

static void *acAlloc(u32, s32 size)
{
    return DWCi_HEAPlAllocEx((u32)size, 32);
}

static void acFree(u32, void *ptr, s32)
{
    DWCi_HEAPlFree2(ptr);
}
