/* sub.c: the Wi-Fi setup utility's VRAM clearing and power LED (overlay 6). Library code.
 *
 * DWCi_ClearVram takes every VRAM bank from the application (keeping the ARM7's), remembering the mapping in
 * Bank, and clears VRAM (all banks but C and D), OAM and the palettes; DWCi_RepairVram clears them again, maps the
 * application's banks back, resets the blending and BG offsets of both screens and turns the LCDs on. */
#include "sub.h"
#include <nitro.h>

typedef struct VRAMBANK
{
    GXVRamBG mainBg;
    GXVRamOBJ mainObj;
    GXVRamBGExtPltt mainBgPalettes;
    GXVRamOBJExtPltt mainObjPalettes;
    GXVRamTex tex;
    GXVRamTexPltt texPltt;
    GXVRamClearImage clear;
    GXVRamSubBG subBg;
    GXVRamSubOBJ subObj;
    GXVRamSubBGExtPltt subBgPalettes;
    GXVRamSubOBJExtPltt subObjPalettes;
    GXVRamARM7 arm7;
    GXVRamLCDC lcdc;
} VRAMBANK;

static void clearVram(void);

static VRAMBANK Bank;

void DWCi_ClearVram(void)
{
    Bank.mainBg = GX_DisableBankForBG();
    Bank.mainObj = GX_DisableBankForOBJ();
    Bank.mainBgPalettes = GX_DisableBankForBGExtPltt();
    Bank.mainObjPalettes = GX_DisableBankForOBJExtPltt();
    Bank.tex = GX_DisableBankForTex();
    Bank.texPltt = GX_DisableBankForTexPltt();
    Bank.clear = GX_DisableBankForClearImage();
    Bank.subBg = GX_DisableBankForSubBG();
    Bank.subObj = GX_DisableBankForSubOBJ();
    Bank.subBgPalettes = GX_DisableBankForSubBGExtPltt();
    Bank.subObjPalettes = GX_DisableBankForSubOBJExtPltt();
    Bank.arm7 = GX_DisableBankForARM7();
    Bank.lcdc = GX_DisableBankForLCDC();
    GX_SetBankForARM7(Bank.arm7);

    clearVram();
}

void DWCi_RepairVram(void)
{
    OSIntrMode irqState;

    (void)GX_DisableBankForBG();
    (void)GX_DisableBankForOBJ();
    (void)GX_DisableBankForSubBG();
    (void)GX_DisableBankForSubOBJ();

    clearVram();

    GX_SetBankForBG(Bank.mainBg);
    GX_SetBankForOBJ(Bank.mainObj);
    GX_SetBankForBGExtPltt(Bank.mainBgPalettes);
    GX_SetBankForOBJExtPltt(Bank.mainObjPalettes);
    GX_SetBankForTex(Bank.tex);
    GX_SetBankForTexPltt(Bank.texPltt);
    GX_SetBankForClearImage(Bank.clear);
    GX_SetBankForSubBG(Bank.subBg);
    GX_SetBankForSubOBJ(Bank.subObj);
    GX_SetBankForSubBGExtPltt(Bank.subBgPalettes);
    GX_SetBankForSubOBJExtPltt(Bank.subObjPalettes);
    GX_SetBankForLCDC(Bank.lcdc);

    G2_BlendNone();
    G2S_BlendNone();
    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);

    irqState = OS_DisableInterrupts();
    (void)PM_SetLCDPower(PM_LCD_POWER_ON);
    (void)OS_RestoreInterrupts(irqState);
}

static void clearVram(void)
{
    GX_SetBankForLCDC(GX_VRAM_LCDC_A | GX_VRAM_LCDC_B | GX_VRAM_LCDC_E | GX_VRAM_LCDC_F | GX_VRAM_LCDC_G |
                      GX_VRAM_LCDC_H | GX_VRAM_LCDC_I);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_A, HW_VRAM_A_SIZE + HW_VRAM_B_SIZE);
    MI_CpuClearFast((void *)HW_LCDC_VRAM_E, HW_VRAM_E_SIZE + HW_VRAM_F_SIZE + HW_VRAM_G_SIZE + HW_VRAM_H_SIZE +
                                                HW_VRAM_I_SIZE);
    (void)GX_DisableBankForLCDC();

    MI_CpuFillFast((void *)HW_OAM, 0x200, HW_OAM_SIZE);
    MI_CpuClearFast((void *)HW_PLTT, HW_PLTT_SIZE);
    MI_CpuFillFast((void *)HW_DB_OAM, 0x200, HW_DB_OAM_SIZE);
    MI_CpuClearFast((void *)HW_DB_PLTT, HW_DB_PLTT_SIZE);
}

void DWCi_SetLedWireless(void)
{
    PMLEDPattern pat;

    if (PM_GetLEDPattern(&pat) != PM_RESULT_SUCCESS)
    {
        return;
    }
    if (pat != PM_LED_PATTERN_WIRELESS)
    {
        (void)PM_SetLEDPattern(PM_LED_PATTERN_WIRELESS);
    }
}

void DWCi_SetLedNormal(void)
{
    (void)PM_SetLEDPattern(PM_LED_PATTERN_ON);
}
