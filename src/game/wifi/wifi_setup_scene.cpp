/* wifi_setup_scene.cpp: WifiSetupScene, scene 3: the Nintendo Wi-Fi Connection setup utility. The
 * class is in game/wifi/wifi_setup_scene.hpp. */
#include "game/wifi/wifi_setup_scene.hpp"

#include <nitro.h>
#include <dwc.h>

#include "common/heap.h"

/* DWC wants its work buffers aligned to this many bytes. */
#define DWC_WORK_ALIGN 32

/* The work buffers handed to DWC: [0] DWC_Init's, [1] DWC_StartUtility's. */
static u8 *s_work[2];

WifiSetupScene::WifiSetupScene()
{
}

/* Initialize DWC, stop the touch panel and the V-Blank interrupt, run the setup
 * utility in English, then reset the system. */
bool WifiSetupScene::update()
{
    s_work[0] = work_alloc(DWC_INIT_WORK_SIZE);
    DWC_Init(s_work[0]);
    work_free();
    OS_DisableIrqMask(OS_IE_V_BLANK);
    (void)TP_RequestAutoSamplingStop();
    GX_VBlankIntr(FALSE);
    DWC_SetAuthServer(DWC_CONNECTINET_AUTH_RELEASE);
    s_work[1] = work_alloc(DWC_UTILITY_WORK_SIZE);
    DWC_StartUtility(s_work[1], DWC_LANGUAGE_ENGLISH, DWC_UTILITY_TOP_MENU_FOR_USA);
    work_free();
    (void)OS_EnableIrq();
    OS_ResetSystem(0);
    return true;
}

/* A block of `size` bytes aligned to DWC_WORK_ALIGN (the allocation is kept for work_free). */
u8 *WifiSetupScene::work_alloc(u32 size)
{
    allocation = (u8 *)heap_alloc(size + DWC_WORK_ALIGN);
    return work = allocation + (DWC_WORK_ALIGN - ((u32)allocation & (DWC_WORK_ALIGN - 1)));
}

void WifiSetupScene::work_free()
{
    heap_free(allocation);
}

WifiSetupScene::~WifiSetupScene()
{
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02192a48;
