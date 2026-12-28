/* sceneOptInfo.c: the Wi-Fi setup utility's connection information screen: the DS's MAC address and its
 * Nintendo Wi-Fi Connection user ID (overlay 6). Library code.
 *
 * drawInfo prints into a char string and copies that into the u16 buffer with
 * DWCi_STRlConvertStringAsciiToUnicode.
 *
 * The user ID is shown as four groups of four digits: the ID's last digit, times 1000, is the fourth group (the
 * ID has 13 digits, the last being a check digit kept as the fourth group's first). A DS without an ID shows a row
 * of dashes. ADDRESS_AREA and USER_ID_AREA are only ever read as constants; IoH's link dead-strips them. */
#include <stdbool.h>
#include "sceneOptInfo.h"
#include "foundation.h"
#include "button.h"
#include "comment.h"
#include "common.h"
#include "effect.h"
#include "font.h"
#include "graphics.h"
#include "headline.h"
#include "input.h"
#include "main.h"
#include "sound.h"
#include "str.h"
#include "sceneOptMenu.h"
#include <nitro.h>
#include <dwc.h>
#include <bm/dwc_backup.h>

static void initGraphics(void);
static void drawInfo(void);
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

/* where the MAC address and the user ID are drawn */
static const AREA ADDRESS_AREA = { 8, 64, 240, 28 };
static const AREA USER_ID_AREA = { 8, 120, 240, 28 };

void DWCi_SceneOptInfo(void)
{
    initGraphics();
    DWCi_HLlLoad(17);
    DWCi_COMMENTlDispEx(58, -1, 0);
    drawInfo();
    DWCi_ChangeScene(procInit);
}

static void initGraphics(void)
{
    DWCi_CMNlLoadResource("char/jb5Info.nsc.l", GX_LoadBG2Scr);

    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2_SetBG0Priority(3);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(3);
}

static void drawInfo(void)
{
    DWCWiFiInfo info;
    u64 id;
    int tmp[4];
    int i;
    u16 buf[20];
    char str[20];
    u8 mac[6];
    void *canvas;

    canvas = DWCi_FNTlFormBgEx(0, 0);
    OS_GetMacAddress(mac);
    OS_SNPrintf(str, sizeof(str), "%02X-%02X-%02X-%02X-%02X-%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    DWCi_STRlConvertStringAsciiToUnicode(buf, str, sizeof(buf) / sizeof(buf[0]));
    DWCi_FNTlDrawRect(canvas, ADDRESS_AREA.l, ADDRESS_AREA.t, ADDRESS_AREA.w, ADDRESS_AREA.h, 2, 0x480, buf);
    DWCi_BM_GetWiFiInfo(&info);
    if (info.attestedUserId != 0)
    {
        id = info.attestedUserId;
        tmp[3] = (int)(id % 10 * 1000);
        id /= 10;
        for (i = 0; i < 3; i++)
        {
            tmp[2 - i] = (int)(id % 10000);
            id /= 10000;
        }
        OS_SNPrintf(str, sizeof(str), "%04d-%04d-%04d-%04d", tmp[0], tmp[1], tmp[2], tmp[3]);
        DWCi_STRlConvertStringAsciiToUnicode(buf, str, sizeof(buf) / sizeof(buf[0]));
    }
    else
    {
        OS_SNPrintf(str, sizeof(str), "-------------------");
        DWCi_STRlConvertStringAsciiToUnicode(buf, str, sizeof(buf) / sizeof(buf[0]));
    }
    DWCi_FNTlDrawRect(canvas, USER_ID_AREA.l, USER_ID_AREA.t, USER_ID_AREA.w, USER_ID_AREA.h, 2, 0x480, buf);
    DWCi_FNTlRenewBg(canvas);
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
    DWCi_CMNlButton(2);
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
    if (DWCi_IPTlCheckTrigger(PAD_BUTTON_B))
    {
        DWCi_BTNlSet(0);
    }
}

static void draw(void)
{
}

static void button(void)
{
    if (DWCi_BTNlGet() == 0)
    {
        DWCi_SNDlPlay(7);
        DWCi_ChangeScene(endScene);
    }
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
    DWCi_SetParam_(NULL, (void *)1);
    DWCi_ChangeScene(DWCi_SceneOptMenu);
}
