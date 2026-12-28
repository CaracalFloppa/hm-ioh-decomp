/* sceneSetError.c: the Wi-Fi setup utility's report that the connection test failed: the error code and the
 * message for it (overlay 6). Library code.
 *
 * drawMessage prints the code into a char string and copies that into the u16 buffer with
 * DWCi_STRlConvertStringAsciiToUnicode.
 *
 * sceneSetTest stores the failed connection's error code (DWCi_SetErrorCode) and changes to this scene. It shows the
 * code without its sign and the message of the code's range, waits for the button and returns to the choice of a
 * connection setting or, for a setting tested from the settings list, to that list. */
#include <stdbool.h>
#include "sceneSetError.h"
#include "foundation.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "input.h"
#include "main.h"
#include "message.h"
#include "sceneInit.h"
#include "sceneSetList.h"
#include "sceneSetSelectAp.h"
#include "sound.h"
#include "str.h"
#include <nitro.h>

static void initGraphics(void);
static void drawMessage(void);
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

static int ErrorCode;                                   /* the failed connection's error code */
static const u8 FONT_TBL[7] = { 0, 1, 1, 1, 1, 1, 0 };   /* per language: the code's font */
static const AREA A_MESSAGE = { 13, 60, 230, 94 };      /* the message's rectangle */
/* per language: where the code is drawn */
static const COORD C_CODE[7] = { { 98, 34 }, { 98, 34 }, { 61, 34 }, { 101, 34 }, { 108, 34 }, { 52, 34 }, { 78, 34 } };

void DWCi_SceneSetError(void)
{
    initGraphics();
    drawMessage();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jb4Error.nsc.l", GX_LoadBG2Scr);

    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void drawMessage(void)
{
    u16 *msg;
    void *canv;
    int id;
    int prm;
    u16 buf[8];
    char str[8];

    DWCi_GetParam2_(NULL, (void **)&prm);

    if (ErrorCode >= -20099)
        id = 0;
    else if (ErrorCode >= -20100)
        id = 2;
    else if (ErrorCode >= -20101)
        id = 19;
    else if (ErrorCode >= -20107)
        id = 2;
    else if (ErrorCode >= -20108)
        id = 18;
    else if (ErrorCode >= -20109)
        id = 2;
    else if (ErrorCode >= -20110)
        id = 3;
    else if (ErrorCode >= -20999)
        id = 2;
    else if (ErrorCode >= -22999)
        id = 0;
    else if (ErrorCode >= -23999)
        id = 19;
    else if (ErrorCode >= -49999)
        id = 0;
    else if (ErrorCode >= -50002)
        id = 7;
    else if (ErrorCode >= -50003)
        id = 5;
    else if (ErrorCode >= -50098)
        id = 0;
    else if (ErrorCode >= -50099)
        id = (prm == 2) ? 5 : 7;
    else if (ErrorCode >= -51098)
        id = 0;
    else if (ErrorCode >= -51099)
        id = (prm == 2) ? 5 : 8;
    else if (ErrorCode >= -51102)
        id = 9;
    else if (ErrorCode >= -51103)
        id = 5;
    else if (ErrorCode >= -51199)
        id = 0;
    else if (ErrorCode >= -51299)
        id = 20;
    else if (ErrorCode >= -51302)
        id = 21;
    else if (ErrorCode >= -51303)
        id = 4;
    else if (ErrorCode >= -51999)
        id = 0;
    else if (ErrorCode >= -52002)
        id = 10;
    else if (ErrorCode >= -52003)
        id = 22;
    else if (ErrorCode >= -52099)
        id = 0;
    else if (ErrorCode >= -52103)
        id = 11;
    else if (ErrorCode >= -52199)
        id = 0;
    else if (ErrorCode >= -52203)
        id = 11;
    else if (ErrorCode >= -52299)
        id = 0;
    else if (ErrorCode >= -52399)
        id = 2;
    else if (ErrorCode >= -52999)
        id = 0;
    else if (ErrorCode >= -53299)
        id = 2;
    else
        id = 0;

    canv = DWCi_FNTlFormBgEx(0, FONT_TBL[DWCi_Language()]);
    msg = DWCi_MSGlGet(DWCiMsgCmn, id);
    OS_SNPrintf(str, sizeof(str), "%d", -ErrorCode);
    DWCi_STRlConvertStringAsciiToUnicode(buf, str, sizeof(buf) / sizeof(buf[0]));
    {
        u16 x, y;

        y = C_CODE[DWCi_Language()].y;
        x = C_CODE[DWCi_Language()].x;
        DWCi_FNTlDrawStringEx(canv, x, y, 2, 10, buf, 0);
    }
    DWCi_FNTlDrawRect(canv, A_MESSAGE.l, A_MESSAGE.t, A_MESSAGE.w, A_MESSAGE.h, 2, DWCi_CMNlFontFlag(), msg);
    DWCi_FNTlRenewBg(canv);
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 0, 21, 8);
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
    DWCi_CMNlButton(4);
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
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        DWCi_BTNlSet(0);
    }
}

static void draw(void)
{
}

static void button(void)
{
    if (DWCi_BTNlGet() != 0)
    {
        return;
    }
    DWCi_SNDlPlay(6);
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
    DWCi_BTNlEnd();
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 21, 8);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    int prm;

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
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_COMMENTlDelete();
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);
    DWCi_GetParam2_(NULL, (void **)&prm);
    if (prm != 0)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetSelectAp);
    }
    else
    {
        DWCi_SetParam_((void *)2, NULL);
        DWCi_SetParam2_(NULL, NULL);
        DWCi_SetListReturn(0);
        DWCi_ChangeScene(DWCi_SceneSetList);
    }
}

void DWCi_SetErrorCode(int code)
{
    ErrorCode = code;
}
