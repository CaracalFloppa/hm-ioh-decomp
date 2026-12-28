/* main.c: the Wi-Fi setup utility's entry, DWC_StartUtility: it sets up the hardware, the heap and the
 * utility's systems, then runs the current scene once a frame until a scene ends the utility (overlay 6).
 * Library code.
 *
 * The game's link dropped DWC_StartUtilityEx and the work area it lends (OwnWorkMemory).
 *
 * The parameter word is DWC_UTILITY_*: the entry (0 the top menu, 1 the connection settings) in its low four bits,
 * the DWC_UTIL_FLAG1_* flags above them. */
#include <stdbool.h>
#include "main.h"
#include "effect.h"
#include "font.h"
#include "heap.h"
#include "input.h"
#include "interrupt.h"
#include "obj.h"
#include "objVram.h"
#include "sceneInit.h"
#include "sound.h"
#include "sub.h"
#include "task.h"
#include "archive.h"
#include "cell.h"
#include <util/dwc_utility.h>
#include <bm/dwc_bm_init.h>
#include <nitro.h>

typedef struct StartOptions
{
    u32 entry : 4;              /* DWC_UTIL_FLAG0_*: where the utility starts */
    u32 flag : 28;              /* DWC_UTIL_FLAG1_* */
} StartOptions;

/* ParamFmt's two views: its fields and the whole parameter word checkParam stores. */
typedef union
{
    StartOptions fmt;
    u32 word;
} PARAMWORD;

static bool checkParam(int lang, int param);
static void initGame(void);
static void initGraph(void);
static void procEnd(void);

static u8 Language;
static bool EndFlag;
static void *Heap;
static void (*CurrentScene)(void);
static PARAMWORD ParamFmt;
static void *Param[4];
static u8 OwnWorkMemory[DWC_UTILITY_WORK_SIZE];

int DWC_StartUtility(void *work, int language, int param)
{
    Heap = work;
    if (!checkParam(language, param))
    {
        return DWC_UTIL_RESULT_FAILED;
    }
    EndFlag = false;
    initGame();
    initGraph();
    DWCi_SNDlInit();
    DWCi_ChangeScene(DWCi_SceneInit);
    do
    {
        DWCi_IPTlRead();
        CurrentScene();
        DWCi_TSKlAct(0);
        DWCi_IPTlCheckFold();
        DWCi_SetLedWireless();
        OS_WaitVBlankIntr();
    } while (!EndFlag);
    procEnd();
    return DWC_UTIL_RESULT_SUCCESS;
}

int DWC_StartUtilityEx(int language, int param)
{
    return DWC_StartUtility(OwnWorkMemory, language, param);
}

static bool checkParam(int lang, int param)
{
    Language = (u8)lang;
    ParamFmt.word = param;
    if (lang < DWC_LANGUAGE_JAPANESE || lang > DWC_LANGUAGE_HANGUL)
    {
        return false;
    }
    if (lang == DWC_LANGUAGE_ENGLISH && (ParamFmt.fmt.flag & ~DWC_UTIL_FLAG1_USA) != 0)
    {
        return false;
    }
    if (ParamFmt.fmt.entry > DWC_UTIL_FLAG0_SETTING)
    {
        return false;
    }
    if (lang != DWC_LANGUAGE_JAPANESE && (ParamFmt.fmt.flag & DWC_UTIL_FLAG1_RAKU) != 0)
    {
        return false;
    }
    if (lang == DWC_LANGUAGE_JAPANESE && (ParamFmt.fmt.flag & DWC_UTIL_FLAG1_RAKU) == 0)
    {
        return false;
    }
    return true;
}

static void initGame(void)
{
    void *work;

    (void)OS_DisableIrq();
    GX_DispOff();
    GXS_DispOff();
    if (!OS_IsTickAvailable())
    {
        OS_Terminate();
    }
    if (!OS_IsAlarmAvailable())
    {
        OS_Terminate();
    }
    (void)GX_VBlankIntr(FALSE);
    FX_Init();
    FS_Init(FS_DMA_NOT_USE);
    TP_Init();
    RTC_Init();
    GX_DispOff();
    GXS_DispOff();
    DWCi_ClearVram();
    DWCi_HEAPlInit(Heap);
    DWCi_ITRlIntr();
    DWCi_TSKlInit();
    DWCi_ARClInit();
    DWCi_IPTlInit();
    DWCi_EFFlInit();
    work = DWCi_HEAPlAllocEx(DWC_BM_INIT_WORK_SIZE, 32);
    (void)DWC_BM_Init(work);
    DWCi_HEAPlFree_(&work);
}

static void initGraph(void)
{
    (void)GX_VBlankIntr(FALSE);

    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GX_SetVisiblePlane(0);
    GX_SetVisibleWnd(0);
    GX_SetMasterBrightness(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    G2_BG0Mosaic(FALSE);
    G2_BG1Mosaic(FALSE);
    G2_BG2Mosaic(FALSE);
    G2_BG3Mosaic(FALSE);
    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);
    G2_SetBlendBrightness(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                          GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 16);

    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GXS_SetVisiblePlane(0);
    GXS_SetVisibleWnd(0);
    GXS_SetMasterBrightness(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    G2S_BG0Mosaic(FALSE);
    G2S_BG1Mosaic(FALSE);
    G2S_BG2Mosaic(FALSE);
    G2S_BG3Mosaic(FALSE);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBlendBrightness(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 16);

    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000, GX_BG_CHARBASE_0x00000,
                     GX_BG_EXTPLTT_01);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x08000,
                     GX_BG_EXTPLTT_01);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x10000);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x10000);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000, GX_BG_CHARBASE_0x00000,
                      GX_BG_EXTPLTT_01);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x00000,
                      GX_BG_EXTPLTT_01);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x00000);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x00000);
    GX_SetBGScrOffset(GX_BGSCROFFSET_0x00000);
    GX_SetBGCharOffset(GX_BGCHAROFFSET_0x00000);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);

    DWCi_FNTlInit();
    DWCi_OBJlInit();
    DWCi_OVRlInit();
    DWCi_CELLlInit();

    GX_DispOn();
    GXS_DispOn();
    (void)GX_VBlankIntr(TRUE);
}

static void procEnd(void)
{
    GX_DispOff();
    GXS_DispOff();
    DWCi_SetLedNormal();
    DWCi_IPTlEnd();
    DWCi_ITRlEnd();
    DWCi_SNDlEnd();
    DWCi_CELLlEnd();
    DWCi_OBJlEnd();
    DWCi_FNTlEnd();
    DWCi_EFFlEnd();
    DWCi_ARClEnd();
    DWCi_TSKlEnd();
    DWCi_HEAPlEnd();
    DWCi_RepairVram();
}

void DWCi_ChangeScene(void (*scene)(void))
{
    CurrentScene = scene;
}

void DWCi_SetParam_(void *first, void *second)
{
    Param[0] = first;
    Param[1] = second;
}

void DWCi_GetParam_(void **first, void **second)
{
    if (first != NULL)
    {
        *first = Param[0];
    }
    if (second != NULL)
    {
        *second = Param[1];
    }
}

void DWCi_SetParam2_(void *first, void *second)
{
    Param[2] = first;
    Param[3] = second;
}

void DWCi_GetParam2_(void **first, void **second)
{
    if (first != NULL)
    {
        *first = Param[2];
    }
    if (second != NULL)
    {
        *second = Param[3];
    }
}

int DWCi_Language(void)
{
    return Language;
}

int DWCi_Entry(void)
{
    return ParamFmt.fmt.entry;
}

bool DWCi_Flag(u32 flag)
{
    return (ParamFmt.fmt.flag & flag) != 0;
}

void DWCi_EndUtility(void)
{
    EndFlag = true;
}

/* the character of the utility's message files for its language */
u8 kDWCi_Language(void)
{
    if (Language == DWC_LANGUAGE_HANGUL)
    {
        return '8';
    }
    if (Language == DWC_LANGUAGE_ENGLISH && (ParamFmt.fmt.flag & DWC_UTIL_FLAG1_USA) == 0)
    {
        return '7';
    }
    return (u8)(Language + '1');
}
