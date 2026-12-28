/* sceneSetEdit32.c: the Wi-Fi setup utility's entry of a 32-character string on the software keyboard: the
 * SSID of the setting being made by hand, or the WEP key of an access point (overlay 6). Library code.
 *
 * The scene's two parameters: prm 0 edits the SSID, 1 the WEP key; sce 1 means the scene was entered from the
 * access point list (the WEP key of a found access point), 0 from the setting list. The string shows on two rows
 * of sixteen characters; a space shows as the visible-space glyph 0xE01D. */
#include <stdbool.h>
#include "sceneSetEdit32.h"
#include "foundation.h"
#include "heap.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "keyboard.h"
#include "main.h"
#include "obj.h"
#include "setting.h"
#include "sound.h"
#include "str.h"
#include "window.h"
#include "sceneSetApList.h"
#include "sceneSetList.h"
#include "sceneSetTestConfirm.h"
#include <nitro.h>

typedef struct tagMEMSSE
{
    void *canv;                 /* the text canvas the string is drawn on */
    GXOamAttr *caret;           /* the caret under the next character */
    char ssid[33];              /* the string being typed */
    u8 pos;                     /* its length */
    u8 choose;                  /* 0: canceled, 1: OK with a valid string, 2: OK with an invalid one */
} MEMSSE;

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procInit2(void);
static void procScene(void);
static void input(void);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void endScene3(void);
static void drawSsid(void);
static void dispCaret(void);
static void procWin(void);
static void procWin1(void);
static bool isCorrect(void);
static void procError(void);
static void procError1(void);

static MEMSSE *MemSse;
/* each column's x and each row's y on the screen */
static const u8 X_IPT[16] = { 8, 23, 38, 53, 68, 83, 98, 113, 128, 143, 158, 173, 188, 203, 218, 233 };
static const u8 Y_IPT[2] = { 32, 49 };
static const COORD S_IPT = { 14, 16 };

void DWCi_SceneSetEdit32(void)
{
    u8 MSG[2] = { 62, 61 };
    int prm, sce;

    MemSse = DWCi_HEAPlAllocEx(sizeof(MEMSSE), 4);
    DWCi_GetParam2_((void **)&prm, (void **)&sce);
    if (prm == 0)
    {
        DWCi_SETTINGlGetSsid(MemSse->ssid);
        MemSse->pos = DWCi_STRlNLen(MemSse->ssid, 32);
    }
    initGraphics();
    DWCi_HLlLoad(prm + 9);
    if (sce == 1)
    {
        DWCi_COMMENTlDispEx(53, -1, 0);
    }
    else
    {
        DWCi_COMMENTlDispEx(MSG[prm], -1, 0);
    }
    DWCi_CMNlStep(2);
    MemSse->canv = DWCi_FNTlFormBgEx(0, 0);
    MemSse->caret = DWCi_CEINlSetExObj(0, 62);
    G2_SetOBJPriority(MemSse->caret, 3);
    dispCaret();
    drawSsid();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/ybObjKb.ncl.l", GX_LoadOBJPltt);
    DWCi_CMNlLoadResource("char/jbBgStep3.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep3.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/xb4Edit.nsc.l", GX_LoadBG2Scr);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(2);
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
    DWCi_KBlInit();
    DWCi_SNDlPlay(20);
    if (MemSse->pos == 0)
    {
        DWCi_KBlSetErase(FALSE);
    }
    if (MemSse->pos == 32)
    {
        DWCi_KBlSetInput(FALSE);
    }
    DWCi_ChangeScene(procInit2);
}

static void procInit2(void)
{
    if (DWCi_KBlGet() == 255)
    {
        return;
    }
    DWCi_ChangeScene(procScene);
}

static void procScene(void)
{
    input();
    draw();
}

static void input(void)
{
    int p;

    p = DWCi_KBlGet();
    switch (p)
    {
    case 0:
        break;
    case 0x80:  /* erase */
        if (MemSse->pos == 0)
        {
            break;
        }
        DWCi_SNDlPlay(3);
        MemSse->pos--;
        MemSse->ssid[MemSse->pos] = 0;
        if (MemSse->pos == 0)
        {
            DWCi_KBlSetErase(FALSE);
        }
        DWCi_KBlSetInput(TRUE);
        break;
    case 0x82:  /* cancel */
        DWCi_SNDlPlay(7);
        MemSse->choose = 0;
        DWCi_ChangeScene(endScene);
        return;
    case 0x83:  /* OK */
        if (isCorrect())
        {
            DWCi_SNDlPlay(6);
            MemSse->choose = 1;
        }
        else
        {
            MemSse->choose = 2;
            DWCi_SNDlPlay(9);
        }
        G2_SetOBJEffect(MemSse->caret, GX_OAM_EFFECT_NODISPLAY, 0);
        DWCi_ChangeScene(endScene);
        return;
    case 0xE01D:    /* the space key */
    default:        /* a character */
        if (MemSse->pos == 32)
        {
            break;
        }
        DWCi_SNDlPlay(1);
        MemSse->ssid[MemSse->pos] = p;
        MemSse->pos++;
        DWCi_KBlSetErase(TRUE);
        if (MemSse->pos == 32)
        {
            DWCi_KBlSetInput(FALSE);
        }
        break;
    }
    drawSsid();
    dispCaret();
}

static void draw(void)
{
}

static void endScene(void)
{
    DWCi_EFFlWait(8);
    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    DWCi_KBlEnd();
    DWCi_SNDlPlay(21);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    int MSG[2] = { 71, 72 };
    int sce;

    if (DWCi_KBlIsInit())
    {
        return;
    }
    if (MemSse->choose == 0)
    {
        DWCi_ChangeScene(endScene3);
        return;
    }
    if (MemSse->choose == 2)
    {
        DWCi_WINlInitEx(6, 3, TRUE, -1, 0);
        DWCi_ChangeScene(procError);
    }
    else
    {
        DWCi_GetParam2_(NULL, (void **)&sce);
        DWCi_WINlInitEx(MSG[sce], 2, TRUE, -1, 0);
        DWCi_ChangeScene(procWin);
    }
}

static void endScene3(void)
{
    int p, s;

    DWCi_COMMENTlDelete();
    DWCi_OBJlDelete(MemSse->caret);
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_CMNlLoadResource("char/ybObjMain.ncl.l", GX_LoadOBJPltt);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);
    DWCi_GetParam2_((void **)&p, (void **)&s);
    if (s == 0)
    {
        DWCi_SetParam_((void *)2, (void *)1);
        DWCi_SetParam2_(NULL, (void *)p);
        DWCi_ChangeScene(DWCi_SceneSetList);
    }
    else if (MemSse->choose == 0)
    {
        DWCi_SetParam_(NULL, (void *)1);
        DWCi_SetParam2_((void *)1, NULL);
        DWCi_ChangeScene(DWCi_SceneSetApList);
    }
    else
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_SetParam2_(NULL, (void *)1);
        DWCi_ChangeScene(DWCi_SceneSetTestConfirm);
    }
    DWCi_HEAPlFree_((void **)&MemSse);
}

static void drawSsid(void)
{
    AREA a = { 0, Y_IPT[0], S_IPT.x, S_IPT.y };
    int x;
    int i;
    u16 buf[2];

    DWCi_FNTlClear(MemSse->canv, 0);
    buf[1] = 0;
    for (i = 0, x = 0; i < 32; i++, x++)
    {
        if (i == 16)
        {
            x = 0;
            a.t = Y_IPT[1];
        }
        if (MemSse->ssid[i] == ' ')
        {
            buf[0] = 0xE01D;
        }
        else
        {
            buf[0] = MemSse->ssid[i];
        }
        a.l = X_IPT[x];
        DWCi_FNTlDrawRect(MemSse->canv, a.l, a.t, a.w, a.h, 2, 0x480, buf);
    }
    DWCi_FNTlRenewBg(MemSse->canv);
}

static void dispCaret(void)
{
    int x = MemSse->pos & 15;
    int y = MemSse->pos >> 4;

    if (MemSse->pos >= 32)
    {
        x = 15;
        y = 1;
    }
    G2_SetOBJPosition(MemSse->caret, X_IPT[x], Y_IPT[y]);
}

static void procWin(void)
{
    MemSse->choose = DWCi_WINlGet();
    switch (MemSse->choose)
    {
    case 0:
        DWCi_SNDlPlay(7);
        break;
    case 1:
        DWCi_SNDlPlay(14);
        break;
    default:
        return;
    }
    DWCi_WINlEnd();
    DWCi_ChangeScene(procWin1);
}

static void procWin1(void)
{
    void (*FUNC[2])(char *) = { DWCi_SETTINGlSetSsid, DWCi_SETTINGlSetWep };
    int prm;

    if (DWCi_WINlIsInit())
    {
        return;
    }
    if (MemSse->choose == 0)
    {
        G2_SetOBJEffect(MemSse->caret, GX_OAM_EFFECT_NONE, 0);
        DWCi_ChangeScene(procInit1);
        return;
    }
    DWCi_GetParam2_((void **)&prm, NULL);
    FUNC[prm](MemSse->ssid);
    DWCi_ChangeScene(endScene3);
}

/* An SSID needs one character; a WEP key is 5 or 13 characters (or 16), or 10, 26 or 32 hexadecimal digits; from the
 * setting list it can also be empty. */
static bool isCorrect(void)
{
    int prm, sce;
    int i;
    char c;

    DWCi_GetParam2_((void **)&prm, (void **)&sce);
    if (sce == 1)
    {
        DWCi_COMMENTlDispEx(53, -1, 0);
    }
    DWCi_GetParam2_((void **)&prm, (void **)&sce);
    if (prm == 0)
    {
        return MemSse->ssid[0] != 0;
    }
    if (sce == 1 && MemSse->ssid[0] == 0)
    {
        return FALSE;
    }
    switch (i = DWCi_STRlNLen(MemSse->ssid, 32))
    {
    case 0:
    case 5:
    case 13:
    case 16:
        return TRUE;
    case 10:
    case 26:
    case 32:
    {
        int n = i;  /* the length */

        for (i = 0; i < n; i++)
        {
            c = MemSse->ssid[i];
            if ((c < '0' || c > '9') && (c < 'A' || c > 'F') && (c < 'a' || c > 'f'))
            {
                return FALSE;
            }
        }
        return TRUE;
    }
    default:
        return FALSE;
    }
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
    G2_SetOBJEffect(MemSse->caret, GX_OAM_EFFECT_NONE, 0);
    DWCi_ChangeScene(procInit1);
}
