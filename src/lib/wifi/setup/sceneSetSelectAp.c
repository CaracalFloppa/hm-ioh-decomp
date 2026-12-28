/* sceneSetSelectAp.c: the Wi-Fi setup utility's choice of a connection setting (overlay 6). Library code.
 *
 * The screen shows the three connection settings (FocusPos 0-2), the USB connector button (3) and, under each
 * setting already made, its erase button (4-6). Choosing a setting goes on to the way of setting it up, or to the
 * setting list when it is made already; choosing an erase button asks first and erases the setting on yes. */
#include <stdbool.h>
#include "sceneSetSelectAp.h"
#include "foundation.h"
#include "heap.h"
#include "archive.h"
#include "button.h"
#include "cell.h"
#include "cellInfo.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "focus.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "screen.h"
#include "setting.h"
#include "sound.h"
#include "step.h"
#include "window.h"
#include "sceneEnd.h"
#include "sceneMenu.h"
#include "sceneSetList.h"
#include "sceneSetSelectWay.h"
#include "sceneSetUsbReady.h"
#include <nitro.h>

typedef struct tagMEMSSSA
{
    void *pushedPalettes;       /* the push palettes */
    void *cell[3];              /* per setting: its button */
    void *clear[3];             /* and its erase button (NULL while the setting is not made) */
    u8 settingFocus;            /* the setting the focus last stood on (down from the USB button returns there) */
    u8 outcome;                 /* 1: a button was chosen, 2: the utility was left (B) */
} MEMSSSA;

static void initGraphics(void);
static void initObj(void);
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
static void dispFocus(void);
static void moveFocus(int dir);
static void dispPushClear(void);
static void procErase(void);
static void procErase1(void);
static void dispPush(void);

static u8 FocusPos;
static const u8 CN_SET[4] = { 19, 20, 18, 86 };
static MEMSSSA *MemSssa;
static const s8 MSG_IDX[7] = { 3, 45, 39, 29, 50, 48, 6 };
/* the settings' buttons, then their erase buttons */
static const COORD C_CELL[6] = { { 8, 48 }, { 90, 48 }, { 172, 48 }, { 12, 88 }, { 94, 88 }, { 176, 88 } };
/* the settings, the USB button and the erase buttons: touch areas and focus frames */
static const RECT R_TOUCH[7] = {
    { 8, 32, 84, 86 }, { 90, 32, 166, 86 }, { 172, 32, 248, 86 }, { 8, 120, 248, 160 },
    { 8, 84, 84, 112 }, { 90, 84, 166, 112 }, { 172, 84, 248, 112 },
};
static const RECT R_FOCUS[7] = {
    { 6, 30, 70, 72 }, { 88, 30, 152, 72 }, { 170, 30, 234, 72 }, { 6, 118, 234, 146 },
    { 9, 84, 67, 112 }, { 91, 84, 149, 112 }, { 173, 84, 231, 112 },
};

void DWCi_SceneSetSelectAp(void)
{
    MemSssa = DWCi_HEAPlAllocEx(sizeof(MEMSSSA), 4);
    MemSssa->outcome = 0;
    initGraphics();
    DWCi_HLlLoad(1);
    DWCi_COMMENTlDispEx(47, -1, 0);
    DWCi_CMNlStep(0);
    initObj();
    dispFocus();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    char PALETTE_FILE[] = "char/ybBgStep11.ncl.l";
    char *n;

    DWCi_CMNlLoadResource("char/ybObjWay.ncl.l", GX_LoadOBJPltt);
    DWCi_CMNlLoadResource("char/jbBgStep1.ncg.l", GX_LoadBG2Char);
    DWCi_CMNlLoadResource("char/jbBgStep1.ncl.l", GX_LoadBGPltt);
    DWCi_CMNlLoadResource("char/jb2Ap.nsc.l", GX_LoadBG2Scr);
    n = DWCi_Char(PALETTE_FILE);
    MemSssa->pushedPalettes = DWCi_ARClReadEx(n, NULL, 4);
    DWCi_GXlVisible(1, 16);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void initObj(void)
{
    int type;
    int i;

    for (i = 0; i < 3; i++)
    {
        type = DWCi_SETTINGlGetSetType(i);
        if (type == 0xff)
        {
            type = 3;
        }
        else
        {
            int clear = i + 3;  /* the erase button's place in C_CELL */

            MemSssa->clear[i] = DWCi_CEINlSetExCell(0, 17, TRUE);
            DWCi_CELLlSetPosition(MemSssa->clear[i], -1, C_CELL[clear].x, C_CELL[clear].y);
            DWCi_CELLlSetPriority(MemSssa->clear[i], -1, 3);
        }
        MemSssa->cell[i] = DWCi_CEINlSetExCell(0, CN_SET[type], TRUE);
        DWCi_CELLlSetPosition(MemSssa->cell[i], -1, C_CELL[i].x, C_CELL[i].y);
        DWCi_CELLlSetPriority(MemSssa->cell[i], -1, 3);
    }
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
    if (DWCi_STEPlGet() == 1)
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
            dispFocus();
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
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_LEFT))
    {
        moveFocus(0);
    }
    else if (DWCi_IPTlCheckRepeat(PAD_KEY_RIGHT))
    {
        moveFocus(2);
    }
}

static void draw(void)
{
}

static void button(void)
{
    int idx;

    switch (DWCi_BTNlGet())
    {
    case 0:
        switch (DWCi_Entry())
        {
        case 0:
            DWCi_SNDlPlay(7);
            MemSssa->outcome = 2;
            break;
        case 1:
            DWCi_BTNlDisable();
            DWCi_ChangeScene(DWCi_SceneEnd);
            return;
        }
        break;
    case 1:
        MemSssa->outcome = 1;
        if (FocusPos >= 4)
        {
            idx = FocusPos - 4;
            if (DWCi_SETTINGlGetSetType(idx) == 0xff)
            {
                DWCi_SNDlPlay(9);
                DWCi_BTNlSetForce(-1);
                return;
            }
            DWCi_SNDlPlay(6);
            DWCi_WINlInitEx(70, 0, TRUE, MSG_IDX[DWCi_Language()], idx + 1);
            dispPushClear();
            DWCi_BTNlDisable();
            DWCi_ChangeScene(procErase);
            return;
        }
        if (FocusPos <= 2)
        {
            DWCi_SETTINGlSetSetting(FocusPos);
        }
        DWCi_SNDlPlay(6);
        dispPush();
        break;
    default:
        return;
    }
    DWCi_ChangeScene(endScene);
}

static void endScene(void)
{
    if (MemSssa->outcome == 2)
    {
        DWCi_STEPlEnd();
    }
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
    if (MemSssa->outcome == 1)
    {
        if (FocusPos == 3 || DWCi_SETTIGNlGet()->ap.setType != 0xff)
        {
            DWCi_BTNlEnd();
        }
    }
    DWCi_EFFlFade(3, 1, 1, 8);
    DWCi_EFFlFade(3, 0, 20, 8);
    DWCi_ChangeScene(endScene2);
}

static void endScene2(void)
{
    int i;

    if (DWCi_EFFlCheck(1))
    {
        return;
    }
    if (DWCi_EFFlCheck(0))
    {
        return;
    }
    if (!DWCi_STEPlIsEnd())
    {
        return;
    }
    if (!DWCi_BTNlIsEnd())
    {
        return;
    }
    for (i = 0; i < sizeof(MemSssa->cell) / sizeof(MemSssa->cell[0]); i++)
    {
        if (MemSssa->cell[i] != NULL)
        {
            DWCi_CELLlDelete(MemSssa->cell[i]);
        }
    }
    for (i = 0; i < sizeof(MemSssa->clear) / sizeof(MemSssa->clear[0]); i++)
    {
        if (MemSssa->clear[i] != NULL)
        {
            DWCi_CELLlDelete(MemSssa->clear[i]);
        }
    }
    DWCi_FOCUSlDelete();
    DWCi_COMMENTlDelete();
    DWCi_ARClRelease(MemSssa->pushedPalettes);
    DWCi_CMNlLoadResource("char/ybObjMain.ncl.l", GX_LoadOBJPltt);
    DWCi_GXlInvisible(1, 1);
    DWCi_GXlInvisible(0, 20);
    if (MemSssa->outcome == 2)
    {
        DWCi_SetParam_(NULL, NULL);
        DWCi_ChangeScene(DWCi_SceneMenu);
    }
    else
    {
        switch (FocusPos)
        {
        case 0:
        case 1:
        case 2:
            DWCi_SetParam_((void *)2, NULL);
            if (DWCi_SETTIGNlGet()->ap.setType == 0xff)
            {
                DWCi_ChangeScene(DWCi_SceneSetSelectWay);
            }
            else
            {
                DWCi_SetParam2_(NULL, NULL);
                DWCi_SetListReturn(0);
                DWCi_ChangeScene(DWCi_SceneSetList);
            }
            break;
        case 3:
            DWCi_SetParam_((void *)2, (void *)1);
            DWCi_ChangeScene(DWCi_SceneSetUsbReady);
            break;
        }
    }
    DWCi_HEAPlFree_((void **)&MemSssa);
}

static void dispFocus(void)
{
    if (FocusPos < 4)
    {
        DWCi_FOCUSlDisp4(R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t, R_FOCUS[FocusPos].b);
    }
    else
    {
        DWCi_FOCUSlDisp(0, R_FOCUS[FocusPos].l, R_FOCUS[FocusPos].r, R_FOCUS[FocusPos].t);
    }
}

static void moveFocus(int dir)
{
    int clear;
    bool move = TRUE;

    switch (FocusPos)
    {
    case 0:
        MemSssa->settingFocus = 0;
        if (dir == 0)
        {
            FocusPos = 2;
        }
        else if (dir == 2)
        {
            FocusPos = 1;
        }
        else if (dir == 1)
        {
            FocusPos = 3;
        }
        else
        {
            FocusPos = 4;
        }
        break;
    case 1:
        MemSssa->settingFocus = 1;
        if (dir == 0)
        {
            FocusPos = 0;
        }
        else if (dir == 2)
        {
            FocusPos = 2;
        }
        else if (dir == 1)
        {
            FocusPos = 3;
        }
        else
        {
            FocusPos = 5;
        }
        break;
    case 2:
        MemSssa->settingFocus = 2;
        if (dir == 0)
        {
            FocusPos = 1;
        }
        else if (dir == 2)
        {
            FocusPos = 0;
        }
        else if (dir == 1)
        {
            FocusPos = 3;
        }
        else
        {
            FocusPos = 6;
        }
        break;
    case 3:
        clear = MemSssa->settingFocus + 4;
        if (dir == 1)
        {
            FocusPos = clear;
        }
        else if (dir == 3)
        {
            FocusPos = MemSssa->settingFocus;
        }
        else
        {
            move = FALSE;
        }
        break;
    case 4:
        MemSssa->settingFocus = 0;
        if (dir == 0)
        {
            FocusPos = 6;
        }
        else if (dir == 2)
        {
            FocusPos = 5;
        }
        else if (dir == 1)
        {
            FocusPos = 0;
        }
        else
        {
            FocusPos = 3;
        }
        break;
    case 5:
        MemSssa->settingFocus = 1;
        if (dir == 0)
        {
            FocusPos = 4;
        }
        else if (dir == 2)
        {
            FocusPos = 6;
        }
        else if (dir == 1)
        {
            FocusPos = 1;
        }
        else
        {
            FocusPos = 3;
        }
        break;
    case 6:
        MemSssa->settingFocus = 2;
        if (dir == 0)
        {
            FocusPos = 5;
        }
        else if (dir == 2)
        {
            FocusPos = 4;
        }
        else if (dir == 1)
        {
            FocusPos = 2;
        }
        else
        {
            FocusPos = 3;
        }
        break;
    }
    if (move)
    {
        DWCi_SNDlPlay(8);
        dispFocus();
    }
}

static void dispPushClear(void)
{
    int fp = FocusPos - 4;

    DWCi_CEINlSet(0, 50, DWCi_CELLlGetObj(MemSssa->clear[fp], 0));
    DWCi_CELLlSetPosition(MemSssa->clear[fp], -1, C_CELL[fp + 3].x, C_CELL[fp + 3].y);
    DWCi_CELLlSetPriority(MemSssa->clear[fp], -1, 3);
}

static void procErase(void)
{
    int ix = FocusPos - 4;

    switch (DWCi_WINlGet())
    {
    case 1:
        DWCi_SNDlPlay(14);
        DWCi_SETTINGlErasePage(ix);
        DWCi_CEINlSet(0, 86, DWCi_CELLlGetObj(MemSssa->cell[ix], 0));
        DWCi_CELLlSetPosition(MemSssa->cell[ix], -1, C_CELL[ix].x, C_CELL[ix].y);
        DWCi_CELLlSetPriority(MemSssa->cell[ix], -1, 3);
        DWCi_CELLlDelete(MemSssa->clear[ix]);
        MemSssa->clear[ix] = NULL;
        break;
    case 0:
        DWCi_SNDlPlay(7);
        DWCi_CEINlSet(0, 17, DWCi_CELLlGetObj(MemSssa->clear[ix], 0));
        DWCi_CELLlSetPosition(MemSssa->clear[ix], -1, C_CELL[ix + 3].x, C_CELL[ix + 3].y);
        DWCi_CELLlSetPriority(MemSssa->clear[ix], -1, 3);
        break;
    default:
        return;
    }
    DWCi_WINlEnd();
    DWCi_ChangeScene(procErase1);
}

static void procErase1(void)
{
    if (DWCi_WINlIsInit())
    {
        return;
    }
    DWCi_BTNlEnable();
    DWCi_ChangeScene(procScene);
}

static void dispPush(void)
{
    u8 PALETTE[4] = { 3, 4, 5, 7 };
    u8 OBJ_PLTT[4] = { 10, 9, 11, 6 };
    int type;

    if (FocusPos > 3)
    {
        return;
    }
    DWCi_SCREENlCopyPalette(MemSssa->pushedPalettes, PALETTE[FocusPos], PALETTE[FocusPos]);
    if (FocusPos == 3)
    {
        return;
    }
    type = DWCi_SETTINGlGetSetType(FocusPos);
    if (type > 2)
    {
        type = 3;
    }
    DWCi_CELLlSetPalette(MemSssa->cell[FocusPos], -1, GX_OAM_MODE_NORMAL, OBJ_PLTT[type]);
}
