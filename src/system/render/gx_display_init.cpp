/* gx_display_init.cpp: the display set-up. It opens with the display reset GameApp's constructor
 * runs once (every VRAM bank released, the LCDC VRAM, both OAMs and both palettes cleared). The
 * scenes' display-init blocks call the four set-up functions in one order: pre-main hook, main
 * engine, pre-sub hook, sub engine; the scenes' 2D screens reset one engine's planes and BG scroll
 * with gx_planes_enable_and_bg_scroll_reset. The file ends with the 3D light color. */
#include "system/render/gx_display_init.hpp"

#include <nitro/gx/g3x.h>
#include <nitro/gx/g3imm.h>
#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_vramcnt.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/g2_oam.h>
#include <nitro/mi/memory.h>
#include <nitro/hw/ARM9/mmap_global.h>

// --------------------
// FUNCTIONS
// --------------------

/* The display reset GameApp's constructor runs before any scene: release every VRAM bank, hand
 * all of it to the LCDC and clear the LCDC VRAM and both palettes, with every object below the
 * screen. */
void game_app_display_reset(void)
{
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
    GX_DisableBankForARM7();
    GX_DisableBankForLCDC();
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
    MIi_CpuClearFast(0, (void *)HW_LCDC_VRAM, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_OAM), HW_OAM_SIZE);
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_DB_OAM), HW_DB_OAM_SIZE);
    MIi_CpuClearFast(0, reinterpret_cast<GXRgb *>(HW_PLTT), HW_PLTT_SIZE);
    MIi_CpuClearFast(0, reinterpret_cast<GXRgb *>(HW_DB_PLTT), HW_DB_PLTT_SIZE);
}

/* An empty hook, run before the main engine's set-up. */
void gx_display_init_hook_pre_main(void)
{
}

/* An empty hook, run before the sub engine's set-up. */
void gx_display_init_hook_pre_sub(void)
{
}

/* The main engine's 3D display: texture and BG VRAM banks, graphics mode with BG0 as the 3D layer,
 * BG0/BG3 visible with BG0 at the lowest priority, a swap-buffers request, alpha test off with
 * alpha blending on, the full-screen viewport and the display on. */
void gx_display_init_main(void)
{
    G3X_InitMtxStack();
    GX_SetBankForTex(GX_VRAM_TEX_012_ABD);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    GX_SetBankForBG(GX_VRAM_BG_16_G);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GX_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG3);
    G2_SetBG0Priority(3);
    G2_SetBG3Priority(0);
    G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3_ViewPort(0, 0, 255, 191);
    GX_DispOn();
}

/* The sub engine: BG bank C and the 16K object bank I, 1D 32K object character mapping, every
 * layer visible, BG0 at priority 0 and BG1-BG3 at priority 1, then the sub display on. */
void gx_display_init_sub(void)
{
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    GXS_SetVisiblePlane(GX_PLANEMASK_ALL);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(1);
    GXS_DispOn();
}

/* Enable every BG/OBJ plane of one engine (main when engine != 0, else sub) and zero its four BG
 * scroll offsets; returns the plane bits it found (DISPCNT bits 8-12). */
int gx_planes_enable_and_bg_scroll_reset(int main_engine)
{
    int old;

    if (main_engine != 0) {
        old = GX_GetVisiblePlane();
        GX_SetVisiblePlane(GX_PLANEMASK_ALL);
        G2_SetBG0Offset(0, 0);
        G2_SetBG1Offset(0, 0);
        G2_SetBG2Offset(0, 0);
        G2_SetBG3Offset(0, 0);
        return old;
    }
    old = GXS_GetVisiblePlane();
    GXS_SetVisiblePlane(GX_PLANEMASK_ALL);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    return old;
}

/* The 3D light color: red, green and blue, 0..31. The field and Wi-Fi scenes reset it to white. */
static u8 g_gx_light_color[GX_LIGHT_CHANNEL_COUNT];

/* White. */
void gx_light_color_reset(void)
{
    g_gx_light_color[GX_LIGHT_RED] = GX_LIGHT_CHANNEL_FULL;
    g_gx_light_color[GX_LIGHT_GREEN] = GX_LIGHT_CHANNEL_FULL;
    g_gx_light_color[GX_LIGHT_BLUE] = GX_LIGHT_CHANNEL_FULL;
}

void gx_light_color_set(int red, int green, int blue)
{
    g_gx_light_color[GX_LIGHT_RED] = red;
    g_gx_light_color[GX_LIGHT_GREEN] = green;
    g_gx_light_color[GX_LIGHT_BLUE] = blue;
}

/* The three channels. */
u8 *gx_light_color_get(void)
{
    return g_gx_light_color;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107c14;
