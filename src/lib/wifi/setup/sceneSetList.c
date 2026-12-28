/* sceneSetList.c: the Wi-Fi setup utility's list of a connection setting's entries (the SSID, the WEP key,
 * whether the IP address and the DNS servers are automatic, the addresses themselves) that the user scrolls
 * through and edits before the connection test (overlay 6). Library code.
 *
 * The list has nine rows, which the code calls columns (SSID, WEP key, IP auto yes / no, IP address, subnet mask,
 * gateway, DNS auto yes / no, primary and secondary DNS), 29 pixels each, four on the screen at a time; Pos is the
 * scroll position in pixels and FocusClm the focused column on the screen. Focus numbers the 14 things that can be
 * chosen: the columns' entries and yes / no buttons (0-10), the connection test above the list (11), save and back
 * below it (12, 13). */
#include <stdbool.h>
#include <string.h>
#include "sceneSetList.h"
#include "foundation.h"
#include "heap.h"
#include "archive.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "obj.h"
#include "screen.h"
#include "scrollBar.h"
#include "setting.h"
#include "sound.h"
#include "str.h"
#include "task.h"
#include "window.h"
#include "sceneSetEdit32.h"
#include "sceneSetEditAddress.h"
#include "sceneSetListSave.h"
#include "sceneSetSelectAp.h"
#include "sceneSetSelectWay.h"
#include "sceneSetTest.h"
#include <nitro.h>

typedef struct tagPUSH
{
    void *task;                 /* taskPushCount */
    u8 count[4];                /* frames each yes / no button stays drawn pushed (IP yes, no, DNS yes, no) */
} PUSH;

typedef struct tagMEMSSL
{
    PUSH push;
    void *back;                 /* the list's background screen */
    void *pltt[2];              /* the button palettes: released, pushed */
    void *canv;                 /* the text canvas the entries are drawn on */
    GXOamAttr *obj[7];          /* per row shown: the entry's button (a yes / no row's No); then the two Yes */
    GXOamAttr *icon;            /* the security mark of an easy-setup (Rakuraku / AOSS) setting */
    void *task;                 /* the scroll task running */
    void *taskV;                /* the V-blank task */
    u8 choose;                  /* the Focus the list was left by */
    u8 disp;                    /* frames until the list redraws while the bar is dragged */
    u8 focusLast;               /* the button below the list last focused */
    u8 lastDns;                 /* DNS auto as it was when IP auto was last on */
    bool renew;                 /* the scroll offset changed (taskVBlank sets the registers) */
    bool scroll;                /* the bar is being dragged */
    bool sound[2];              /* the "can't" sound has played (bar, keys) */
} MEMSSL;

static void initGraphics(void);
static void calcParam(void);
static void procInit(void);
static void procInit1(void);
static void procScene(void);
static void input(void);
static bool inputWinButton(void);
static void pushWinButton(int focus);
static void pushIpAuto(bool yes);
static void pushDnsAuto(bool yes);
static void draw(void);
static void endScene(void);
static void endScene1(void);
static void endScene2(void);
static void drawWindow(void);
static void drawColumnChar(int column, int idx);
static void drawColumnObj(int column, int idx);
static bool isEnablePush(int area);
static void dispObj(int kind, int st, int idx);
static void drawString(u8 *txt, int idx);
static void drawAddress(u8 *addr, int idx);
static void setOffset(void);
static int isPush(void);
static int calcColumnIdx(int column);
static int calcIdxColumn(int idx);
static void taskUp(void *task);
static void taskDown(void *task);
static void taskVBlank(void);
static void dispFocus(void);
static void applyForcus(void);
static void applyForcus1(int focus);
static void moveFocus(int dir);
static void dispPushButton(void);
static void taskPushCount(void);
static void pushButtonYesNo(void);
static bool isCorrect(void);
static void procError(void);
static void procError1(void);

static u8 Focus;
static u8 FocusClm;
static u8 RetScene;
static u16 Pos;
/* the button palettes of the connection test, save and back buttons */
static const u8 PALETTE_NUM[3] = { 6, 8, 7 };
static MEMSSL *MemSsl;
/* per language, the character of message 48 where the setting's number goes (-1: nowhere) */
static const s8 MSG_IDX[7] = { -1, 35, 39, -1, 35, 47, -1 };
/* the touch areas of a column's entry and of its yes / no buttons */
static const AREA A_EDIT = { 204, 52, 28, 24 };
static const AREA A_YES = { 192, 52, 44, 24 };
static const AREA A_NO = { 143, 52, 44, 24 };
/* per column, its Focus (14: the yes / no columns have two) */
static const u8 CLM2FCS_TBL[9] = { 0, 1, 14, 4, 5, 6, 14, 9, 10 };
/* per top column, the background's vertical offset in pixels */
static const u8 OFS_BACK[9] = { 0, 5, 2, 7, 4, 1, 6, 3, 0 };
/* per Focus, its column */
static const u8 FCS2CLM_TBL[11] = { 0, 1, 2, 2, 3, 4, 5, 6, 6, 7, 8 };
/* per dispObj kind, its cells: normal, pushed, disabled (0: no object) */
static const u8 CELL_IDX[5][3] = { { 0, 41, 44 }, { 82, 83, 48 }, { 0, 42, 48 }, { 84, 85, 0 }, { 0, 43, 0 } };
/* per top column, the background screen's first character row */
static const u16 BACK_POS[9] = { 0, 96, 224, 320, 448, 576, 672, 800, 928 };
/* the connection test, save and back buttons */
static const RECT R_BUTTON[3] = { { 132, 27, 252, 44 }, { 132, 172, 252, 189 }, { 4, 172, 124, 189 } };
/* the focus frames: entry, yes, no, then the three buttons outside the list */
static const RECT R_FOCUS[6] = {
    { 200, 49, 224, 77 }, { 188, 49, 224, 77 }, { 139, 49, 175, 77 },
    { 130, 24, 238, 44 }, { 130, 169, 238, 189 }, { 2, 169, 110, 189 },
};

void DWCi_SceneSetList(void)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();
    int i;

    MemSsl = DWCi_HEAPlAllocEx(sizeof(MEMSSL), 4);
    MemSsl->lastDns = info->dnsAuto;
    MemSsl->focusLast = 12;
    calcParam();
    initGraphics();
    if (RetScene == 0)
    {
        DWCi_COMMENTlDispEx(48, MSG_IDX[DWCi_Language()], info->idx + 1);
    }
    else
    {
        DWCi_COMMENTlDispEx(69, -1, 0);
    }
    DWCi_CMNlStep(1);
    DWCi_HLlLoadList();
    DWCi_SBlInit(2, 85, 241, 65, Pos * 55 / 145);
    MemSsl->canv = DWCi_FNTlFormBgEx(0, 1);
    for (i = 0; i < 7; i++)
    {
        MemSsl->obj[i] = DWCi_CEINlSetExObj(0, 41);
    }
    switch (info->ap.setType)
    {
    case DWC_SETTYPE_AOSS:
        MemSsl->icon = DWCi_CEINlSetExObj(0, 80);
        G2_SetOBJPriority(MemSsl->icon, 3);
        break;
    case DWC_SETTYPE_EASY:
        MemSsl->icon = DWCi_CEINlSetExObj(0, 81);
        G2_SetOBJPriority(MemSsl->icon, 3);
        break;
    }
    MemSsl->taskV = DWCi_TSKlForm(1, (void (*)(void *, void *))taskVBlank, NULL, 110);
    MemSsl->push.task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskPushCount, NULL, 120);
    drawWindow();
    dispFocus();
    DWCi_ChangeScene(procInit);
}

/* The BG priority setter this file's code needs: the register read in a statement of its own, then the write. It is
 * inferred from the bytes (initGraphics compiles to retail's bytes only with this form); every other scene of the
 * utility compiles identically with the SDK's one-statement G2_ / G2S_SetBGnPriority, so only this file
 * distinguishes it. */
static inline void setBgPriority(vu16 *control, int priority)
{
    u16 value = *control;

    *control = (u16)((value & ~REG_G2_BG0CNT_PRIORITY_MASK) | priority);
}

static void initGraphics(void)
{
    char SCR_BACK[] = "char/jb3ListBack.nsc.l";
    char PLLT[] = "char/ybBgStep2.ncl.l";
    char PLLT_PUSH[] = "char/ybBgStep21.ncl.l";
    char *n;

    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x18000);
    DWCi_CMNlLoadResource("char/ybObjKb.ncl.l", GX_LoadOBJPltt);
    DWCi_CMNlLoadResource("char/jbBgStep2.ncg.l", GX_LoadBG3Char);
    DWCi_CMNlLoadResource("char/jbBgStep21.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource(PLLT, GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jb3List.nsc.l", GX_LoadBG3Scr);
    n = DWCi_Char(SCR_BACK);
    MemSsl->back = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_SCREENlInit(MemSsl->back);
    DWCi_SCREENlRenew();
    n = DWCi_Char(PLLT);
    MemSsl->pltt[0] = DWCi_ARClReadEx(n, NULL, 4);
    n = DWCi_Char(PLLT_PUSH);
    MemSsl->pltt[1] = DWCi_ARClReadEx(n, NULL, 4);
    setBgPriority(&reg_G2S_DB_BG0CNT, 3);
    setBgPriority(&reg_G2S_DB_BG1CNT, 3);
    setBgPriority(&reg_G2_BG0CNT, 3);
    setBgPriority(&reg_G2_BG1CNT, 2);
    setBgPriority(&reg_G2_BG2CNT, 3);
    setBgPriority(&reg_G2_BG3CNT, 2);
}

/* Coming back from an entry's editor keeps the list where it was. */
static void calcParam(void)
{
    int column;

    DWCi_SETTIGNlGet();
    DWCi_GetParam2_(NULL, (void **)&column);
    if (column == 0)
    {
        Pos = 0;
        Focus = 0;
        FocusClm = 0;
    }
}

static void procInit(void)
{
    DWCi_EFFlFade(2, 1, 1, 8);
    DWCi_EFFlFade(2, 0, 29, 8);
    DWCi_GXlVisible(1, 1);
    DWCi_GXlVisible(0, 29);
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
}

static void input(void)
{
    if (MemSsl->task != NULL || MemSsl->scroll)
    {
        return;
    }
    if (inputWinButton())
    {
        return;
    }
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_A))
    {
        pushWinButton(Focus);
    }
    else if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_SNDlPlay(7);
        MemSsl->choose = 13;
        DWCi_ChangeScene(endScene);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_BUTTON_L))
    {
        if (Pos == 145)
        {
            if (!MemSsl->sound[1])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[1] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
        }
    }
    else if (DWCi_IPTlCheckRelease(PAD_BUTTON_L))
    {
        MemSsl->sound[1] = false;
    }
    else if (DWCi_IPTlCheckRepeat(PAD_BUTTON_R))
    {
        if (Pos == 0)
        {
            if (!MemSsl->sound[1])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[1] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
        }
    }
    else if (DWCi_IPTlCheckRelease(PAD_BUTTON_R))
    {
        MemSsl->sound[1] = false;
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_UP))
    {
        moveFocus(1);
    }
    else if (DWCi_IPTlCheckRelease(PAD_KEY_UP))
    {
        MemSsl->sound[1] = false;
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_DOWN))
    {
        moveFocus(3);
    }
    else if (DWCi_IPTlCheckRelease(PAD_KEY_DOWN))
    {
        MemSsl->sound[1] = false;
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_LEFT))
    {
        moveFocus(0);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_RIGHT))
    {
        moveFocus(2);
    }
}

static bool inputWinButton(void)
{
    int area;

    DWCi_SETTIGNlGet();
    area = isPush();
    if (area == 14)
    {
        return false;
    }
    if (!isEnablePush(area))
    {
        DWCi_SNDlPlay(9);
        return true;
    }
    applyForcus1(area);
    switch (area)
    {
    case 2:
    case 3:
    case 7:
    case 8:
        pushButtonYesNo();
        break;
    }
    pushWinButton(area);
    return true;
}

static void pushWinButton(int focus)
{
    if (!isEnablePush(focus))
    {
        DWCi_SNDlPlay(9);
        return;
    }
    switch (focus)
    {
    case 2:
    case 3:
        DWCi_SNDlPlay(6);
        pushIpAuto((focus - 2) ^ 1);
        return;
    case 7:
    case 8:
        DWCi_SNDlPlay(6);
        pushDnsAuto((focus - 7) ^ 1);
        return;
    }
    MemSsl->choose = focus;
    if (focus == 11 || focus == 12)
    {
        dispPushButton();
        if (!isCorrect())
        {
            DWCi_SNDlPlay(9);
            DWCi_WINlInitEx(6, 1, true, -1, 0);
            DWCi_ChangeScene(procError);
            return;
        }
        if (focus == 11)
        {
            DWCi_SNDlPlay(6);
        }
        else
        {
            DWCi_SNDlPlay(14);
        }
    }
    else if (focus == 13)
    {
        dispPushButton();
        DWCi_SNDlPlay(7);
    }
    else
    {
        DWCi_SNDlPlay(6);
        dispObj(0, 1, calcColumnIdx(FCS2CLM_TBL[focus]));
        setOffset();
    }
    DWCi_SBlDisable();
    DWCi_ChangeScene(endScene);
}

static void pushIpAuto(bool yes)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();
    bool dns;

    if (info->ipAuto == yes)
    {
        return;
    }
    if (yes)
    {
        dns = MemSsl->lastDns;
    }
    else
    {
        MemSsl->lastDns = info->dnsAuto;
        dns = false;
    }
    DWCi_SETTINGlSetIpAuto(yes);
    DWCi_SETTINGlSetDnsAuto(dns);
    drawWindow();
}

static void pushDnsAuto(bool yes)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();

    if (info->dnsAuto == yes)
    {
        return;
    }
    MemSsl->lastDns = yes;
    DWCi_SETTINGlSetDnsAuto(yes);
    drawWindow();
}

static void draw(void)
{
    int def;

    if (MemSsl->task != NULL)
    {
        return;
    }
    if (MemSsl->disp != 0)
    {
        MemSsl->disp--;
    }
    switch (DWCi_SBlGetState())
    {
    case 1:
        MemSsl->scroll = true;
        break;
    case 2:
        if (MemSsl->disp != 0)
        {
            break;
        }
        DWCi_FOCUSlDelete();
        Pos = DWCi_SBlGet() * 145 / 55;
        drawWindow();
        MemSsl->disp = 4;
        break;
    case 3:
        MemSsl->scroll = false;
        Pos = DWCi_SBlGet() * 145 / 55;
        DWCi_SNDlPlay(19);
        drawWindow();
        def = FX_ModS32(Pos, 29);
        if (def == 0)
        {
            applyForcus();
        }
        else if (def < 16)
        {
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
        }
        else
        {
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
        }
        break;
    case 4:
        if (Pos == 0)
        {
            if (!MemSsl->sound[0])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[0] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
        }
        break;
    case 6:
        if (Pos == 145)
        {
            if (!MemSsl->sound[0])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[0] = true;
            }
        }
        else
        {
            DWCi_SNDlPlay(19);
            MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
        }
        break;
    case 5:
    case 7:
        MemSsl->sound[0] = false;
        break;
    }
}

static void endScene(void)
{
    DWCi_SBlDisable();
    DWCi_EFFlWait(8);
    DWCi_ChangeScene(endScene1);
}

static void endScene1(void)
{
    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 29, 8);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    SETTINGINFO *info;
    int ix;
    int i;

    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    DWCi_TSKlDeleteEx(0, MemSsl->push.task);
    DWCi_TSKlDeleteEx(1, MemSsl->taskV);
    for (i = 0; i < 7; i++)
    {
        DWCi_OBJlDelete(MemSsl->obj[i]);
    }
    if (MemSsl->icon != NULL)
    {
        DWCi_OBJlDelete(MemSsl->icon);
    }
    DWCi_SBlEnd();
    DWCi_FNTlDeleteBgLcd(0);
    DWCi_FOCUSlDelete();
    if (MemSsl->choose != 12)
    {
        DWCi_COMMENTlDelete();
    }
    DWCi_SCREENlEnd();
    DWCi_ARClRelease(MemSsl->back);
    for (i = 0; i < 2; i++)
    {
        DWCi_ARClRelease(MemSsl->pltt[i]);
    }
    DWCi_CMNlLoadResource("char/ybObjMain.ncl.l", GX_LoadOBJPltt);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 29);
    G2_SetBG0Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x10000);
    switch (MemSsl->choose)
    {
    case 0:
    case 1:
        DWCi_SetParam2_((void *)MemSsl->choose, NULL);
        DWCi_SetParam_((void *)2, NULL);
        DWCi_ChangeScene(DWCi_SceneSetEdit32);
        break;
    case 4:
    case 5:
    case 6:
    case 9:
    case 10:
        ix = MemSsl->choose - 4;
        if (MemSsl->choose >= 9)
        {
            ix -= 2;
        }
        DWCi_SetParam_((void *)2, NULL);
        DWCi_SetParam2_((void *)ix, NULL);
        DWCi_ChangeScene(DWCi_SceneSetEditAddress);
        break;
    case 11:
        info = DWCi_SETTIGNlGet();
        info->ap.netmask = DWCi_BACKUPlConvMaskCidr(info->netmask);
        if (info->ipAuto)
        {
            MI_CpuClear8(info->ap.ip, sizeof(info->ap.ip));
            MI_CpuClear8(info->ap.gateway, sizeof(info->ap.gateway));
            MI_CpuClear8(info->netmask, sizeof(info->netmask));
            info->ap.netmask = 0;
        }
        if (info->dnsAuto)
        {
            MI_CpuClear8(info->ap.dns, sizeof(info->ap.dns));
        }
        DWCi_SetParam_((void *)2, NULL);
        DWCi_SetParam2_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetTest);
        break;
    case 12:
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneSetListSave);
        break;
    case 13:
        if (RetScene == 0)
        {
            DWCi_SetParam_((void *)2, (void *)1);
            DWCi_ChangeScene(DWCi_SceneSetSelectAp);
        }
        else
        {
            DWCi_SETTINGlSetSetting(DWCi_SETTIGNlGet()->idx);
            DWCi_SetParam_(NULL, (void *)1);
            DWCi_ChangeScene(DWCi_SceneSetSelectWay);
        }
        break;
    }
    DWCi_HEAPlFree_((void **)&MemSsl);
}

static void drawWindow(void)
{
    int cell;
    int idx;
    int i;

    cell = FX_DivS32(Pos, 29);
    DWCi_FNTlClear(MemSsl->canv, 0);
    for (i = 0, idx = cell; i < 5; i++, idx++)
    {
        drawColumnChar(idx, i);
    }
    DWCi_SCREENlCopy((u16 *)MemSsl->back + BACK_POS[cell], 0, 30, 19);
    for (i = 0; i < 5; i++, cell++)
    {
        drawColumnObj(cell, i);
    }
    DWCi_SCREENlRenew();
    DWCi_FNTlRenewBg(MemSsl->canv);
    setOffset();
}

static void drawColumnChar(int column, int idx)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();
    int len;
    u8 buf[33];

    switch (column)
    {
    case 0:
        drawString(info->ap.ssid[0], idx);
        break;
    case 1:
        switch (info->ap.wepMode)
        {
        case 0:
            return;
        case 1:
            len = 10;
            break;
        case 2:
            len = 26;
            break;
        case 3:
            len = 32;
            break;
        }
        if (info->ap.wepNotation == 1)
        {
            len /= 2;
        }
        MI_CpuClear8(buf, sizeof(buf));
        memset(buf, '*', len);
        drawString(buf, idx);
        break;
    case 3:
        if (info->ipAuto)
        {
            return;
        }
        drawAddress(info->ap.ip, idx);
        break;
    case 4:
        if (info->ipAuto)
        {
            return;
        }
        drawAddress(info->netmask, idx);
        break;
    case 5:
        if (info->ipAuto)
        {
            return;
        }
        drawAddress(info->ap.gateway, idx);
        break;
    case 7:
        if (info->dnsAuto)
        {
            return;
        }
        drawAddress(info->ap.dns[0], idx);
        break;
    case 8:
        if (info->dnsAuto)
        {
            return;
        }
        drawAddress(info->ap.dns[1], idx);
        break;
    }
}

static void drawColumnObj(int column, int idx)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();
    int kind, kind1;
    int st, st1;

    switch (column)
    {
    case 0:
    case 1:
        kind = 0;
        st = 0;
        if (!isEnablePush(kind))
        {
            st = 2;
        }
        break;
    case 2:
        if (info->ipAuto)
        {
            kind = 1;
            kind1 = 4;
        }
        else
        {
            kind = 2;
            kind1 = 3;
        }
        st1 = 0;
        st = 0;
        if (MemSsl->push.count[0] != 0)
        {
            st = 1;
        }
        if (MemSsl->push.count[1] != 0)
        {
            st1 = 1;
        }
        dispObj(kind1, st1, idx);
        break;
    case 3:
    case 4:
    case 5:
        kind = 0;
        st = info->ipAuto ? 2 : 0;
        break;
    case 6:
        st1 = 0;
        st = 0;
        if (info->dnsAuto)
        {
            kind = 1;
            kind1 = 4;
        }
        else
        {
            if (!info->ipAuto)
            {
                st = 2;
            }
            kind = 2;
            kind1 = 3;
        }
        if (MemSsl->push.count[2] != 0)
        {
            st = 1;
        }
        if (MemSsl->push.count[3] != 0)
        {
            st1 = 1;
        }
        dispObj(kind1, st1, idx);
        break;
    case 7:
    case 8:
        kind = 0;
        st = info->dnsAuto ? 2 : 0;
        break;
    default:
        kind = 0;
        st = 2;
        break;
    }
    dispObj(kind, st, idx);
}

static bool isEnablePush(int area)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();
    bool rs = true;

    switch (area)
    {
    case 7:
        if (!info->ipAuto)
        {
            rs = false;
        }
        break;
    case 0:
    case 1:
        if (info->ap.setType == DWC_SETTYPE_AOSS || info->ap.setType == DWC_SETTYPE_EASY)
        {
            rs = false;
        }
        break;
    case 4:
    case 5:
    case 6:
        if (info->ipAuto)
        {
            rs = false;
        }
        break;
    case 9:
    case 10:
        if (info->dnsAuto)
        {
            rs = false;
        }
        break;
    }
    return rs;
}

static void dispObj(int kind, int st, int idx)
{
    u16 X[5] = { A_EDIT.l, A_YES.l, A_YES.l, A_NO.l, A_NO.l };
    GXOamAttr **ob = &MemSsl->obj[idx];

    if (kind == 1 || kind == 2)
    {
        if (calcIdxColumn(idx) == 2)
        {
            ob = &MemSsl->obj[5];
        }
        else
        {
            ob = &MemSsl->obj[6];
        }
    }
    if (CELL_IDX[kind][st] != 0)
    {
        DWCi_CEINlSet(0, CELL_IDX[kind][st], *ob);
        G2_SetOBJPosition(*ob, X[kind], 0);
        G2_SetOBJPriority(*ob, 3);
    }
    else
    {
        G2_SetOBJPosition(*ob, 256, 0);
    }
}

static void drawString(u8 *txt, int idx)
{
    int len;
    int y;
    int n;
    int i;
    u16 buf[17];

    MI_CpuClear8(buf, sizeof(buf));
    len = DWCi_STRlNLen((char *)txt, 32);
    n = len <= 16 ? len : 16;
    for (i = 0; i < n; i++)
    {
        if (txt[i] == ' ')
        {
            buf[i] = 0xE01D;
        }
        else
        {
            buf[i] = txt[i];
        }
    }
    y = idx * 29 + 2;
    if (len <= 16)
    {
        y += 5;
    }
    DWCi_FNTlDrawStringEx(MemSsl->canv, 72, y, 2, 8, buf, 1);
    if (len <= 16)
    {
        return;
    }
    MI_CpuClear8(buf, sizeof(buf));
    len -= 16;
    for (i = 0; i < len; i++)
    {
        if (txt[i + 16] == ' ')
        {
            buf[i] = 0xE01D;
        }
        else
        {
            buf[i] = txt[i + 16];
        }
    }
    DWCi_FNTlDrawStringEx(MemSsl->canv, 72, y + 12, 2, 8, buf, 1);
}

/* Formats the address as a char string and widens it with DWCi_STRlConvertStringAsciiToUnicode. */
static void drawAddress(u8 *addr, int idx)
{
    u16 buf[16];
    char str[16];

    OS_SNPrintf(str, sizeof(str), "%3d.%3d.%3d.%3d", addr[0], addr[1], addr[2], addr[3]);
    DWCi_STRlConvertStringAsciiToUnicode(buf, str, 16);
    DWCi_FNTlDrawStringEx(MemSsl->canv, 95, idx * 29 + 8, 2, 7, buf, 1);
}

static void setOffset(void)
{
    int cell;
    int dif;
    int cy;
    int x, y;
    int i;

    cell = FX_DivS32(Pos, 29);
    dif = 52 - FX_ModS32(Pos, 29);
    if (MemSsl->icon != NULL)
    {
        if (cell == 0)
        {
            x = 38;
        }
        else
        {
            x = 256;
        }
        G2_SetOBJPosition(MemSsl->icon, x, dif);
    }
    cy = dif;
    for (i = 0; i < 5; i++)
    {
        G2_GetOBJPosition(MemSsl->obj[i], &x, &y);
        G2_SetOBJPosition(MemSsl->obj[i], x, cy);
        cy += 29;
    }
    if (cell <= 2)
    {
        G2_GetOBJPosition(MemSsl->obj[5], &x, &y);
        G2_SetOBJPosition(MemSsl->obj[5], x, dif + (2 - cell) * 29);
    }
    else
    {
        G2_SetOBJPosition(MemSsl->obj[5], 256, 0);
    }
    if (cell >= 2 && cell <= 6)
    {
        G2_GetOBJPosition(MemSsl->obj[6], &x, &y);
        G2_SetOBJPosition(MemSsl->obj[6], x, dif + (6 - cell) * 29);
    }
    else
    {
        G2_SetOBJPosition(MemSsl->obj[6], 256, 0);
    }
    MemSsl->renew = true;
}

static int isPush(void)
{
    AREA a;
    int cell;
    int i;

    if (!DWCi_TPlCheckTrigger(&DWCi_R_SCR))
    {
        return 14;
    }
    cell = FX_DivS32(Pos, 29);
    a = A_EDIT;
    for (i = 0; i < 4; i++, cell++)
    {
        if (cell != 2 && cell != 6)
        {
            if (DWCi_TPlCheckATrigger(&a))
            {
                return CLM2FCS_TBL[cell];
            }
        }
        a.t += 29;
    }
    cell = FX_DivS32(Pos, 29);
    for (i = 0; i < 4; i++, cell++)
    {
        if (cell == 2)
        {
            a = A_YES;
            a.t += i * 29;
            if (DWCi_TPlCheckATrigger(&a))
            {
                return 2;
            }
            a = A_NO;
            a.t += i * 29;
            if (DWCi_TPlCheckATrigger(&a))
            {
                return 3;
            }
            break;
        }
    }
    cell = FX_DivS32(Pos, 29);
    for (i = 0; i < 4; i++, cell++)
    {
        if (cell == 6)
        {
            a = A_YES;
            a.t += i * 29;
            if (DWCi_TPlCheckATrigger(&a))
            {
                return 7;
            }
            a = A_NO;
            a.t += i * 29;
            if (DWCi_TPlCheckATrigger(&a))
            {
                return 8;
            }
            break;
        }
    }
    for (i = 0; i < 3; i++)
    {
        if (DWCi_TPlCheckTrigger(&R_BUTTON[i]))
        {
            return i + 11;
        }
    }
    return 14;
}

/* The row on the screen showing `column`, -1 when none does. */
static int calcColumnIdx(int column)
{
    int c;
    int i;

    c = FX_DivS32(Pos, 29);
    for (i = 0; i < 4; i++, c++)
    {
        if (c == column)
        {
            return i;
        }
    }
    return -1;
}

static int calcIdxColumn(int idx)
{
    int c;

    c = FX_DivS32(Pos, 29);
    return c + idx;
}

static void taskUp(void *task)
{
    int def;

    DWCi_SBlDisable();
    DWCi_FOCUSlDelete();
    if (Pos > 6)
    {
        Pos -= 6;
    }
    else
    {
        Pos = 0;
    }
    def = FX_ModS32(Pos, 29);
    if (def == 23)
    {
        drawWindow();
        return;
    }
    if (def > 23)
    {
        Pos += 29 - def;
        def = 0;
    }
    setOffset();
    if (def != 0)
    {
        return;
    }
    DWCi_SBlSet(Pos * 55 / 145);
    DWCi_SBlEnable();
    applyForcus();
    MemSsl->task = NULL;
    DWCi_TSKlDelete(0, task);
}

static void taskDown(void *task)
{
    int def;

    DWCi_SBlDisable();
    DWCi_FOCUSlDelete();
    Pos += 6;
    def = FX_ModS32(Pos, 29);
    if (def >= 6)
    {
        setOffset();
        return;
    }
    Pos -= def;
    drawWindow();
    DWCi_SBlSet(Pos * 55 / 145);
    DWCi_SBlEnable();
    applyForcus();
    MemSsl->task = NULL;
    DWCi_TSKlDelete(0, task);
}

static void taskVBlank(void)
{
    int cell;
    int oft;

    if (!MemSsl->renew)
    {
        return;
    }
    cell = FX_DivS32(Pos, 29);
    oft = FX_ModS32(Pos, 29) - 51;
    G2_SetBG0Offset(0, oft);
    G2_SetBG2Offset(0, oft + OFS_BACK[cell]);
    MemSsl->renew = false;
}

static void dispFocus(void)
{
    u8 TYEP[14] = { 0, 0, 1, 2, 0, 0, 0, 1, 2, 0, 0, 3, 4, 5 };
    RECT r;
    int type;

    type = TYEP[Focus];
    if (type >= 3)
    {
        DWCi_FOCUSlDisp(3, R_FOCUS[type].l, R_FOCUS[type].r, R_FOCUS[type].t);
        return;
    }
    r = R_FOCUS[type];
    r.t += FocusClm * 29;
    DWCi_FOCUSlDisp(1, r.l, r.r, r.t);
}

/* Focus the column now at the focused row (the yes / no columns keep the button that is on). */
static void applyForcus(void)
{
    SETTINGINFO *info;
    int c;

    if (Focus == 11 || Focus == 12 || Focus == 13)
    {
        dispFocus();
        return;
    }
    info = DWCi_SETTIGNlGet();
    c = FocusClm + FX_DivS32(Pos, 29);
    switch (c)
    {
    case 2:
        if (info->ipAuto)
        {
            Focus = 2;
        }
        else
        {
            Focus = 3;
        }
        break;
    case 6:
        if (info->dnsAuto)
        {
            Focus = 7;
        }
        else
        {
            Focus = 8;
        }
        break;
    default:
        Focus = CLM2FCS_TBL[c];
        break;
    }
    dispFocus();
}

static void applyForcus1(int focus)
{
    Focus = focus;
    FocusClm = calcColumnIdx(FCS2CLM_TBL[focus]);
    dispFocus();
}

static void moveFocus(int dir)
{
    SETTINGINFO *info;
    int move;
    int f;

    info = DWCi_SETTIGNlGet();
    move = 0;
    f = Focus;
    if (f == 8 && !info->ipAuto && (dir == 0 || dir == 2))
    {
        return;
    }
    switch (f)
    {
    case 0:
        if (dir == 1)
        {
            Focus = 11;
        }
        else if (dir == 3)
        {
            FocusClm++;
        }
        else
        {
            move = 2;
        }
        break;
    case 10:
        if (dir == 1)
        {
            FocusClm--;
        }
        else if (dir == 3)
        {
            Focus = MemSsl->focusLast;
        }
        else
        {
            move = 2;
        }
        break;
    case 11:
        if (dir == 1)
        {
            if (!MemSsl->sound[1])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[1] = true;
            }
            return;
        }
        else if (dir == 3)
        {
            Focus = 0;
            FocusClm = 0;
            Pos = 0;
            drawWindow();
            DWCi_SBlSet(0);
        }
        else
        {
            move = 2;
        }
        break;
    case 12:
    case 13:
        MemSsl->focusLast = f;
        if (dir == 1)
        {
            Focus = 10;
            FocusClm = 3;
            Pos = 145;
            drawWindow();
            DWCi_SBlSet(55);
        }
        else if (dir == 3)
        {
            if (!MemSsl->sound[1])
            {
                DWCi_SNDlPlay(9);
                MemSsl->sound[1] = true;
            }
            return;
        }
        else if (f == 12)
        {
            Focus = 13;
        }
        else
        {
            Focus = 12;
        }
        break;
    default:
        if (dir == 1)
        {
            if (FocusClm != 0)
            {
                FocusClm--;
            }
            else
            {
                DWCi_SNDlPlay(19);
                MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskUp, NULL, 120);
                return;
            }
        }
        else if (dir == 3)
        {
            if (FocusClm < 3)
            {
                FocusClm++;
            }
            else
            {
                DWCi_SNDlPlay(19);
                MemSsl->task = DWCi_TSKlForm(0, (void (*)(void *, void *))taskDown, NULL, 120);
                return;
            }
        }
        else
        {
            move = 2;
            if (f == 2)
            {
                Focus = 3;
            }
            else if (f == 3)
            {
                Focus = 2;
            }
            else if (f == 7)
            {
                Focus = 8;
            }
            else if (f == 8)
            {
                Focus = 7;
            }
            else
            {
                break;
            }
            DWCi_SNDlPlay(8);
            dispFocus();
        }
        break;
    }
    if (move == 2)
    {
        return;
    }
    DWCi_SNDlPlay(8);
    if (move != 0)
    {
        return;
    }
    applyForcus();
}

static void dispPushButton(void)
{
    int n = PALETTE_NUM[Focus - 11];

    DWCi_SCREENlCopyPalette(MemSsl->pltt[1], n, n);
}

static void taskPushCount(void)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        if (MemSsl->push.count[i] != 0)
        {
            MemSsl->push.count[i]--;
            if (MemSsl->push.count[i] == 0)
            {
                drawWindow();
            }
        }
    }
}

/* A yes / no button stays drawn pushed for 20 frames; its partner goes back up. */
static void pushButtonYesNo(void)
{
    u8 FCS[4] = { 2, 3, 7, 8 };
    int i;

    for (i = 0; i < 4; i++)
    {
        if (Focus == FCS[i])
        {
            MemSsl->push.count[i] = 20;
            if (i & 1)
            {
                MemSsl->push.count[i - 1] = 0;
                return;
            }
            MemSsl->push.count[i + 1] = 0;
            return;
        }
    }
}

static bool isCorrect(void)
{
    SETTINGINFO *info = DWCi_SETTIGNlGet();

    if (info->ap.ssid[0][0] == 0)
    {
        return false;
    }
    if (!info->dnsAuto && !DWC_BACKUPlCheckAddress(info->ap.dns[0]) && !DWC_BACKUPlCheckAddress(info->ap.dns[1]))
    {
        return false;
    }
    if (!info->ipAuto)
    {
        if (!DWC_BACKUPlCheckAddress(info->ap.ip))
        {
            return false;
        }
        if (!DWC_BACKUPlCheckAddress(info->ap.gateway))
        {
            return false;
        }
        if (!DWC_BACKUPlCheckIp(info->ap.ip, info->netmask))
        {
            return false;
        }
    }
    return true;
}

static void procError(void)
{
    if (DWCi_WINlGet() != 0)
    {
        return;
    }
    DWCi_SNDlPlay(6);
    DWCi_WINlEnd();
    DWCi_SCREENlSetPalette(MemSsl->pltt[0]);
    DWCi_ChangeScene(procError1);
}

static void procError1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }
    DWCi_ChangeScene(procScene);
}

void DWCi_SetListReturn(int scene)
{
    RetScene = scene;
}
