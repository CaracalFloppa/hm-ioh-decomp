/* sceneOptMenu.c: the Wi-Fi setup utility's options menu: the connection information, erasing the settings
 * and moving the settings to another DS (overlay 6). Library code.
 *
 * The three options (FocusPos): 0 the connection information, 1 erase the settings, 2 move the settings. Until the
 * DS has a user ID (DWCi_BM_GetWiFiInfo's attestedUserId) the last two are drawn with BG palettes 6 and 7 in
 * place of 2 and 3, and choosing them plays sound 9 instead. */
#include <stdbool.h>
#include "sceneOptMenu.h"
#include "foundation.h"
#include "archive.h"
#include "button.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "obj.h"
#include "screen.h"
#include "sound.h"
#include "step.h"
#include "sceneMenu.h"
#include "sceneOptErase.h"
#include "sceneOptInfo.h"
#include "sceneOptMovConfirm1.h"
#include <nitro.h>
#include <dwc.h>
#include <bm/dwc_backup.h>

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
static void moveFocus(int dir);
static void dispPush(void);

static u8 Choose;               /* 1 once an option was chosen */
static u8 FocusPos;             /* the option the focus stands on */
/* per option: the palette its pushed button is drawn with */
static const u8 PALETTE_NUM[3] = { 1, 2, 3 };
/* where the DS wireless mark is drawn: on the option that moves the settings to another DS */
static const COORD C_ICON = { 224, 132 };
static void *Palette;           /* the push palettes */
static GXOamAttr *Icon;         /* the DS wireless mark: an open DS with radio waves */
/* per option: its focus frame and its touch area */
static const RECT R_FOCUS[3] = { { 6, 34, 234, 54 }, { 6, 78, 234, 98 }, { 6, 122, 234, 142 } };
static const RECT R_TOUCH[3] = { { 8, 36, 248, 68 }, { 8, 80, 248, 112 }, { 8, 124, 248, 156 } };

void DWCi_SceneOptMenu(void)
{
    Choose = 0;
    initGraphics();
    DWCi_HLlLoad(16);
    DWCi_STEPlChangeScr(3);
    DWCi_COMMENTlDispEx(57, -1, 0);
    Icon = DWCi_CEINlSetExObj(0, 91);
    G2_SetOBJPosition(Icon, C_ICON.x, C_ICON.y);
    G2_SetOBJPriority(Icon, 3);
    DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    char PLLT0[] = "char/ybBgOption.ncl.l";
    char PLLT1[] = "char/ybBgOption1.ncl.l";
    u8 *src;
    u8 *dst;
    char *n;
    DWCWiFiInfo info;
    int i;

    DWCi_CMNlLoadResource("char/jbBgOption.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/jb5OptMenu.nsc.l", GX_LoadBG2Scr);
    n = DWCi_Char(PLLT1);
    Palette = DWCi_ARClReadEx(n, NULL, 4);

    n = DWCi_Char(PLLT0);
    n = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_BM_GetWiFiInfo(&info);
    /* no user ID yet: BG palettes 2 and 3 (options 1 and 2, which button() then refuses) take 6 and 7 */
    if (info.attestedUserId == 0)
    {
        src = (u8 *)n + 0xC0;
        dst = (u8 *)n + 0x40;
        for (i = 0; i < 2; i++)
        {
            MI_CpuCopy8(src, dst, 32);
            src += 32;
            dst += 32;
        }
    }
    DC_FlushRange(n, 0x200);
    GX_LoadBGPltt(n, 0, 0x200);
    DWCi_ARClRelease(n);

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
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_CMNlButton(0);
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
    int i;

    for (i = 0; i < sizeof(R_TOUCH) / sizeof(R_TOUCH[0]); i++)
    {
        if (DWCi_TPlCheckTrigger(&R_TOUCH[i]))
        {
            DWCi_BTNlSet(1);
            FocusPos = i;
            DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
            return;
        }
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        DWCi_BTNlSet(1);
    }
    else if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_UP))
    {
        moveFocus(1);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_DOWN))
    {
        moveFocus(3);
    }
}

static void draw(void)
{
}

static void button(void)
{
    DWCWiFiInfo info;

    switch (DWCi_BTNlGet())
    {
    case 0:
        DWCi_SNDlPlay(7);
        break;
    case 1:
        DWCi_BM_GetWiFiInfo(&info);
        if (FocusPos != 0 && info.attestedUserId == 0)
        {
            DWCi_SNDlPlay(9);
            DWCi_BTNlSetForce(-1);
            return;
        }
        DWCi_SNDlPlay(6);
        dispPush();
        Choose = 1;
        break;
    default:
        return;
    }
    DWCi_ChangeScene(endScene);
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
    if (Choose)
    {
        DWCi_BTNlEnd();
    }
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 20, 8);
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
    DWCi_OBJlDelete(Icon);
    DWCi_FOCUSlDelete();
    DWCi_COMMENTlDelete();
    DWCi_ARClRelease(Palette);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 20);
    if (!Choose)
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneMenu);
        return;
    }
    switch (FocusPos)
    {
    case 0:
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptInfo);
        break;
    case 1:
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptErase);
        break;
    case 2:
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneOptMovConfirm1);
        break;
    }
}

static void moveFocus(int dir)
{
    if (dir == 1)
    {
        FocusPos = (u8)FX_ModS32(FocusPos + 2, 3);
    }
    else
    {
        FocusPos = (u8)FX_ModS32(FocusPos + 1, 3);
    }
    DWCi_SNDlPlay(8);
    DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
}

static void dispPush(void)
{
    DWCi_SCREENlCopyPalette(Palette, PALETTE_NUM[FocusPos], PALETTE_NUM[FocusPos]);
}
