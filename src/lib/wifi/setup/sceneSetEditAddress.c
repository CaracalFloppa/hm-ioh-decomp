/* sceneSetEditAddress.c: the Wi-Fi setup utility's entry of an address (the IP address, subnet mask, gateway
 * or a DNS server of the setting being made) on the ten-key keyboard (overlay 6). Library code.
 *
 * The address is four three-digit fields typed right to left ("  1" then " 12" then "123"); pos is the field being
 * typed, 0-3 (OK sets it to 3). OK checks each field against 255 (and a subnet mask for one contiguous run of ones),
 * then asks whether to keep the address; an invalid one shows an error. */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "sceneSetEditAddress.h"
#include "foundation.h"
#include "heap.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "keyboard10.h"
#include "main.h"
#include "obj.h"
#include "setting.h"
#include "sound.h"
#include "window.h"
#include "sceneSetList.h"
#include <nitro.h>

typedef struct AddressEditWork
{
    void *addressCanvas;        /* the text canvas the address is drawn on */
    GXOamAttr *caret;           /* the caret under the field being typed */
    char address[12];           /* four fields of three characters, no terminator */
    u8 pos;                     /* the field being typed, 0-3 */
    u8 outcome;                 /* 0: canceled, 1: OK with a valid address, 2: OK with an invalid one */
} AddressEditWork;

static void initGraphics(void);
static void procInit(void);
static void procInit1(void);
static void procInit2(void);
static void procScene(void);
static void input(void);
static bool isOver(int val);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void endScene3(void);
static void drawAddress(void);
static void dispCaret(void);
static void procWin(void);
static void procWin1(void);
static void arrangeAddress(void);
static bool isCorrect(void);
static void procError(void);
static void procError1(void);

static AddressEditWork *MemSsea;
/* each address character's x on the screen */
static const u8 X_IPT[12] = { 49, 61, 73, 90, 102, 114, 131, 143, 155, 172, 184, 196 };
static const COORD S_IPT = { 11, 16 };

void DWCi_SceneSetEditAddress(void)
{
    void (*ADDRESS_GETTERS[5])(char *) = {
        DWCi_SETTINGlGetIp, DWCi_SETTINGlGetNetMask, DWCi_SETTINGlGetGateway, DWCi_SETTINGlGetDnsP,
        DWCi_SETTINGlGetDnsS,
    };
    u8 COMMENT_IDS[5] = { 63, 64, 65, 66, 67 };
    int addressKind;

    MemSsea = DWCi_HEAPlAllocEx(sizeof(AddressEditWork), 4);
    DWCi_GetParam2_((void **)&addressKind, NULL);
    ADDRESS_GETTERS[addressKind](MemSsea->address);
    if (memcmp(MemSsea->address, "  0", 3) != 0)
    {
        MemSsea->pos = 3;
    }
    else
    {
        MI_CpuFill8(MemSsea->address, 0, sizeof(MemSsea->address));
        MemSsea->pos = 0;
    }
    initGraphics();
    DWCi_HLlLoad(addressKind + 11);
    DWCi_COMMENTlDispEx(COMMENT_IDS[addressKind], -1, 0);
    DWCi_CMNlStep(2);
    MemSsea->addressCanvas = DWCi_FNTlFormBgEx(0, 0);
    MemSsea->caret = DWCi_CEINlSetExObj(0, 63);
    G2_SetOBJPriority(MemSsea->caret, 3);
    dispCaret();
    drawAddress();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/ybObjKb.ncl.l", GX_LoadOBJPltt);
    DWCi_CMNlLoadResource("char/jbBgStep3.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/ybBgStep3.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/xb4EditAddr.nsc.l", GX_LoadBG2Scr);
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
    DWCi_KB10lInit();
    DWCi_SNDlPlay(20);
    if (MemSsea->pos == 0)
    {
        DWCi_KB10lSetErase(FALSE);
        DWCi_KB10lSetShift(FALSE);
    }
    else
    {
        if (isOver(26))
        {
            DWCi_KB10lSetInput(FALSE);
        }
        DWCi_KB10lSetShift(FALSE);
    }
    DWCi_ChangeScene(procInit2);
}

static void procInit2(void)
{
    if (DWCi_KB10lGet() == 31)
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
    char *digits;

    p = DWCi_KB10lGet();
    switch (p)
    {
    case 0:
        return;
    case 16:    /* erase */
        if (MemSsea->pos != 0 || MemSsea->address[2] != 0)
        {
            DWCi_SNDlPlay(3);
            if (MemSsea->address[MemSsea->pos * 3 + 2] == 0)
            {
                MemSsea->pos--;
            }
            MI_CpuFill8(&MemSsea->address[MemSsea->pos * 3], 0, 3);
            if (MemSsea->pos == 0 && MemSsea->address[2] == 0)
            {
                DWCi_KB10lSetErase(FALSE);
            }
            DWCi_KB10lSetInput(TRUE);
            DWCi_KB10lSetShift(FALSE);
        }
        break;
    case 17:    /* on to the next field */
        if (MemSsea->pos < 3 && MemSsea->address[MemSsea->pos * 3 + 2] != 0)
        {
            DWCi_SNDlPlay(1);
            MemSsea->pos++;
            DWCi_KB10lSetShift(FALSE);
        }
        break;
    case 18:    /* cancel */
        MemSsea->outcome = 0;
        DWCi_SNDlPlay(7);
        DWCi_ChangeScene(endScene);
        return;
    case 19:    /* OK */
        if (isCorrect())
        {
            DWCi_SNDlPlay(6);
            MemSsea->outcome = 1;
        }
        else
        {
            MemSsea->outcome = 2;
            DWCi_SNDlPlay(9);
        }
        MemSsea->pos = 3;
        G2_SetOBJEffect(MemSsea->caret, GX_OAM_EFFECT_NODISPLAY, 0);
        dispCaret();
        arrangeAddress();
        DWCi_ChangeScene(endScene);
        return;
    default:    /* a digit */
    {
        int n;  /* the field's first place */

        if (MemSsea->pos == 3 && isOver(26))
        {
            break;
        }
        DWCi_SNDlPlay(1);
        digits = MemSsea->address;
        n = MemSsea->pos * 3;
        if (digits[n + 2] == 0)
        {
            digits[n + 2] = p;
        }
        else if (digits[n + 1] == 0)
        {
            digits[n + 1] = digits[n + 2];
            digits[n + 2] = p;
            if (isOver(26))
            {
                if (MemSsea->pos < 3)
                {
                    MemSsea->pos++;
                }
            }
        }
        else
        {
            digits[n] = digits[n + 1];
            digits[n + 1] = digits[n + 2];
            digits[n + 2] = p;
            if (MemSsea->pos < 3)
            {
                MemSsea->pos++;
            }
        }
        DWCi_KB10lSetErase(TRUE);
        if (MemSsea->pos < 3)
        {
            DWCi_KB10lSetShift(TRUE);
        }
        else
        {
            DWCi_KB10lSetShift(FALSE);
        }
        if (MemSsea->pos == 3 && isOver(26))
        {
            DWCi_KB10lSetInput(FALSE);
        }
        break;
    }
    }
    drawAddress();
    dispCaret();
}

/* Whether the field being typed is full: its three places are taken, or its value is val or more (with
 * 26, a third digit would pass 255). */
static bool isOver(int val)
{
    char *c;
    char buf[4];
    int v;
    int i;

    c = &MemSsea->address[MemSsea->pos * 3];
    if (c[0] != 0 && c[0] != ' ')
    {
        return TRUE;
    }
    MI_CpuCopy8(c, buf, 3);
    buf[3] = 0;
    for (i = 0; i < 3; i++)
    {
        if (buf[i] != 0)
        {
            break;
        }
        buf[i] = ' ';
    }
    v = atoi(buf);
    return v >= val;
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
    DWCi_KB10lEnd();
    DWCi_SNDlPlay(21);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    if (DWCi_KB10lIsInit())
    {
        return;
    }
    if (MemSsea->outcome == 0)
    {
        DWCi_ChangeScene(endScene3);
    }
    else if (MemSsea->outcome == 2)
    {
        DWCi_WINlInitEx(6, 3, TRUE, -1, 0);
        DWCi_ChangeScene(procError);
    }
    else
    {
        DWCi_WINlInitEx(71, 2, TRUE, -1, 0);
        DWCi_ChangeScene(procWin);
    }
}

static void endScene3(void)
{
    int addressKind;

    DWCi_COMMENTlDelete();
    DWCi_OBJlDelete(MemSsea->caret);
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_CMNlLoadResource("char/ybObjMain.ncl.l", GX_LoadOBJPltt);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 21);
    DWCi_GetParam2_((void **)&addressKind, NULL);
    if (addressKind >= 3)
    {
        addressKind++;
    }
    DWCi_SetParam_((void *)2, (void *)1);
    DWCi_SetParam2_(NULL, (void *)(addressKind + 3));
    DWCi_ChangeScene(DWCi_SceneSetList);
    DWCi_HEAPlFree_((void **)&MemSsea);
}

static void drawAddress(void)
{
    AREA a = { 0, 41, S_IPT.x, S_IPT.y };
    int i;
    u16 buf[2];

    DWCi_FNTlClear(MemSsea->addressCanvas, 0);
    buf[1] = 0;
    for (i = 0; i < 12; i++)
    {
        buf[0] = MemSsea->address[i];
        a.l = X_IPT[i];
        DWCi_FNTlDrawRect(MemSsea->addressCanvas, a.l, a.t, a.w, a.h, 2, 0x480, buf);
    }
    DWCi_FNTlRenewBg(MemSsea->addressCanvas);
}

static void dispCaret(void)
{
    int x = MemSsea->pos;

    if (x > 3)
    {
        x = 3;
    }
    G2_SetOBJPosition(MemSsea->caret, X_IPT[x * 3 + 2], 40);
}

static void procWin(void)
{
    MemSsea->outcome = DWCi_WINlGet();
    switch (MemSsea->outcome)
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
    void (*ADDRESS_SETTERS[5])(char *) = {
        DWCi_SETTINGlSetIp, DWCi_SETTINGlSetNetMask, DWCi_SETTINGlSetGateway, DWCi_SETTINGlSetDnsP,
        DWCi_SETTINGlSetDnsS,
    };
    int addressKind;

    if (DWCi_WINlIsInit())
    {
        return;
    }
    if (MemSsea->outcome == 0)
    {
        G2_SetOBJEffect(MemSsea->caret, GX_OAM_EFFECT_NONE, 0);
        DWCi_ChangeScene(procInit1);
        return;
    }
    DWCi_GetParam2_((void **)&addressKind, NULL);
    ADDRESS_SETTERS[addressKind](MemSsea->address);
    DWCi_ChangeScene(endScene3);
}

/* Fills each field's empty places: leading blanks, and 0 for a field left empty. */
static void arrangeAddress(void)
{
    char *c;
    int i, j;

    for (i = 0; i < 4; i++)
    {
        c = &MemSsea->address[i * 3];
        for (j = 0; j < 3; j++)
        {
            if (c[j] != '0' && c[j] != ' ' && c[j] != 0)
            {
                break;
            }
            c[j] = (j == 2) ? '0' : ' ';
        }
    }
    drawAddress();
}

static bool isCorrect(void)
{
    char LARGEST_FIELD[4] = "255";
    char *c;
    int addressKind;
    int i, j;
    u8 buf[4];
    bool b;

    for (i = 0; i < 4; i++)
    {
        c = &MemSsea->address[i * 3];
        if (c[0] == ' ')
        {
            continue;
        }
        for (j = 0; j < 3; j++)
        {
            if (c[j] > LARGEST_FIELD[j])
            {
                return FALSE;
            }
            if (c[j] < LARGEST_FIELD[j])
            {
                break;
            }
        }
    }
    DWCi_SETTINGlConvAddress(MemSsea->address, buf);
    DWCi_GetParam2_((void **)&addressKind, NULL);
    if (addressKind == 1)
    {
        /* a subnet mask: its ones, then only zeros */
        b = FALSE;
        for (i = 0; i < 4; i++)
        {
            for (j = 0; j < 8; j++)
            {
                if (b)
                {
                    if (buf[i] & (1 << (7 - j)))
                    {
                        return FALSE;
                    }
                }
                else if (!(buf[i] & (1 << (7 - j))))
                {
                    b = TRUE;
                }
            }
        }
        return TRUE;
    }
    return DWC_BACKUPlCheckAddress(buf);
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
    G2_SetOBJEffect(MemSsea->caret, GX_OAM_EFFECT_NONE, 0);
    DWCi_ChangeScene(procInit1);
}
