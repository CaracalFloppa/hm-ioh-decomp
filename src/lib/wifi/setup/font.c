/* font.c: the Wi-Fi setup utility's text canvases (overlay 6). Library code.
 *
 * The game's link drops DWCi_FNTlFillArea and DWCi_FNTlMeasureText.
 *
 * Text is drawn with NitroSystem's G2D font API in two UTF-16 fonts (the Korean set when the utility runs in
 * DWC_LANGUAGE_HANGUL): into one of 32 OBJ canvases (DWCi_FNTlFormEx: a character canvas over OBJ VRAM shown
 * through a cell) or into one background canvas per screen (DWCi_FNTlFormBgEx: BG0's characters, built in main
 * RAM and loaded into VRAM by taskLoad on the frame after DWCi_FNTlRenewBg). */
#include <stdbool.h>
#include "font.h"
#include "foundation.h"
#include "heap.h"
#include "archive.h"
#include "cell.h"
#include "deque.h"
#include "main.h"
#include "objVram.h"
#include "task.h"
#include <nitro.h>
#include <nnsys.h>
#include <dwc.h>

typedef struct TextCanvas
{
    NNSG2dCharCanvas chr;
    NNSG2dTextCanvas text;
    union
    {
        struct
        {
            void *objChars;     /* an OBJ canvas's characters */
            u16 name;           /* their first character name */
            u8 width;           /* in characters */
            u8 height;
        };
        struct
        {
            void *buf;          /* a background canvas's characters in main RAM */
            void *task;         /* taskLoad */
        };
    };
} TextCanvas;

typedef struct FontWork
{
    NNSG2dFont font[2];
    TextCanvas canvas[32];      /* the OBJ canvases */
    TextCanvas bg[2];           /* the background canvas of each LCD */
    void *unused;               /* the queue of free OBJ canvases */
    void *file[2];              /* the fonts' NFTR files */
    bool renew[2];              /* load bg[lcd] into VRAM on the next frame */
} FontWork;

static void taskLoad(void *, void *work);

static char *KONT_FILE[2] = { "msg/kc_m.NFTR.l", "msg/lc_s.NFTR.l" };
/* per LCD: the background canvas's first character and size (in characters) */
static const u16 START_CHR[2] = { 0, 0x180 };
static const Extent S_CANV[2] = { { 32, 24 }, { 32, 12 } };
static FontWork *MemFont = NULL;
static char *FONT_FILE[2] = { "msg/lc_m.NFTR.l", "msg/lc_s.NFTR.l" };


void DWCi_FNTlInit(void)
{
    int i;

    MemFont = DWCi_HEAPlAllocEx(sizeof(FontWork), 4);
    MemFont->unused = DWCi_QUElFormEx(32, MemFont->canvas, sizeof(TextCanvas));
    if (DWCi_Language() == DWC_LANGUAGE_HANGUL)
    {
        for (i = 0; i < 2; i++)
        {
            MemFont->file[i] = DWCi_ARClReadEx(KONT_FILE[i], NULL, 4);
            NNS_G2dFontInitUTF16(&MemFont->font[i], MemFont->file[i]);
        }
    }
    else
    {
        for (i = 0; i < 2; i++)
        {
            MemFont->file[i] = DWCi_ARClReadEx(FONT_FILE[i], NULL, 4);
            NNS_G2dFontInitUTF16(&MemFont->font[i], MemFont->file[i]);
        }
    }
}

void DWCi_FNTlEnd(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        DWCi_ARClRelease(MemFont->file[i]);
    }
    DWCi_QUElDelete(MemFont->unused);
    DWCi_HEAPlFree_((void **)&MemFont);
}

void *DWCi_FNTlFormEx(int lcd, int width, int height, bool head, int *obj, int font)
{
    TextCanvas *cnv;
    u8 *base;
    int name;

    cnv = DWCi_QUElPopBack(MemFont->unused);
    cnv->width = (u8)width;
    cnv->height = (u8)height;
    cnv->objChars = DWCi_OVRlAlloc(lcd, width * height, head, &name);
    cnv->name = (u16)name;
    *obj = NNS_G2dCalcRequiredOBJ1D(width, height);
    base = (lcd == 1) ? (u8 *)HW_DB_OBJ_VRAM : (u8 *)HW_OBJ_VRAM;
    base += name * 128;         /* a character name counts 128 bytes in 128K 1D mapping */
    NNS_G2dCharCanvasInitForOBJ1D(&cnv->chr, base, width, height, NNS_G2D_CHARA_COLORMODE_16);
    NNS_G2dCharCanvasClear(&cnv->chr, 0);
    NNS_G2dTextCanvasInit(&cnv->text, &cnv->chr, &MemFont->font[font], 1, 1);
    return cnv;
}

void DWCi_FNTlDelete(void *canvas)
{
    DWCi_OVRlFree(((TextCanvas *)canvas)->objChars);
    DWCi_QUElPushBack(MemFont->unused, canvas);
}

void *DWCi_FNTlFormBgEx(int lcd, int font)
{
    TextCanvas *cv;

    cv = &MemFont->bg[lcd];
    cv->buf = DWCi_HEAPlAllocEx(S_CANV[lcd].x * S_CANV[lcd].y * 32, 32);
    if (lcd == 1)
    {
        G2S_BG0Mosaic(FALSE);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    }
    else
    {
        G2_BG0Mosaic(FALSE);
        G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000,
                         GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    }
    NNS_G2dCharCanvasInitForBG(&cv->chr, cv->buf, S_CANV[lcd].x, S_CANV[lcd].y, NNS_G2D_CHARA_COLORMODE_16);
    NNS_G2dTextCanvasInit(&cv->text, &cv->chr, &MemFont->font[font], 1, 1);
    NNS_G2dMapScrToCharText((lcd == 1) ? G2S_GetBG0ScrPtr() : G2_GetBG0ScrPtr(), S_CANV[lcd].x, S_CANV[lcd].y, 0,
                            0, NNS_G2D_TEXT_BG_WIDTH_256, START_CHR[lcd], 15);
    DWCi_FNTlClear(cv, 0);
    cv->task = DWCi_TSKlForm(1, taskLoad, &MemFont->renew[lcd], 200);
    return cv;
}

/* load a renewed background canvas into its LCD's BG0 characters */
static void taskLoad(void *, void *work)
{
    bool *renew = work;

    if (!*renew)
    {
        return;
    }
    if (renew == &MemFont->renew[0])
    {
        DC_FlushRange(MemFont->bg[0].buf, 0x6000);
        GX_LoadBG0Char(MemFont->bg[0].buf, 0, 0x6000);
    }
    else
    {
        DC_FlushRange(MemFont->bg[1].buf, 0x3000);
        GXS_LoadBG0Char(MemFont->bg[1].buf, 0x3000, 0x3000);
    }
    *renew = false;
}

void DWCi_FNTlDeleteBg(void *canvas)
{
    TextCanvas *cnv = canvas;

    DWCi_TSKlDeleteEx(1, cnv->task);
    if (cnv == &MemFont->bg[0])
    {
        MI_CpuClear16(G2_GetBG0CharPtr(), 0x6000);
    }
    else
    {
        /* the lower screen's characters too, though this canvas is the upper screen's */
        MI_CpuClear16(G2_GetBG0CharPtr(), 0x3000);
    }
    DWCi_HEAPlFree_(&cnv->buf);
}

void DWCi_FNTlDeleteBgLcd(int lcd)
{
    DWCi_FNTlDeleteBg(&MemFont->bg[lcd]);
}

void DWCi_FNTlDraw(void *canvas, int x, int y, int color, u32 flag, u16 *txt)
{
    TextCanvas *cnv = canvas;

    NNS_G2dTextCanvasDrawText(&cnv->text, x, y, color, flag, txt);
}

void DWCi_FNTlDrawCharEx(void *canvas, int x, int y, int color, u16 chr, int font)
{
    NNS_G2dCharCanvasDrawChar(canvas, &MemFont->font[font], x, y, color, chr);
}

/* one character every `interval` dots, each centered in its cell */
void DWCi_FNTlDrawStringEx(void *canvas, int x, int y, int color, int interval, u16 *txt, int font)
{
    while (*txt != 0)
    {
        DWCi_FNTlDrawCharEx(canvas, x + ((interval - NNS_G2dFontGetCharWidth(&MemFont->font[font], *txt)) >> 1), y,
                            color, *txt, font);
        x += interval;
        txt++;
    }
}

void DWCi_FNTlDrawRect(void *canvas, int x, int y, int w, int h, int color, u32 flag, u16 *txt)
{
    TextCanvas *cnv = canvas;

    NNS_G2dTextCanvasDrawTextRect(&cnv->text, x, y, w, h, color, flag, txt);
}

void DWCi_FNTlClear(void *canvas, int color)
{
    TextCanvas *textCanvas = canvas;

    NNS_G2dCharCanvasClear(&textCanvas->chr, color);
}

void DWCi_FNTlFillArea(void *canvas, int x, int y, int w, int h, int color)
{
    TextCanvas *textCanvas = canvas;

    NNS_G2dCharCanvasClearArea(&textCanvas->chr, color, x, y, w, h);
}

void DWCi_FNTlDisp(void *canvas, int x, int y, void *cell, int prio)
{
    TextCanvas *cnv = canvas;
    GXOamAttr *oam;

    oam = DWCi_CELLlGetObj(cell, 0);
    DWCi_CELLlSetEffect(cell, -1, GX_OAM_EFFECT_NONE, 0);
    DWCi_CELLlSetPalette(cell, -1, GX_OAM_MODE_NORMAL, 15);
    DWCi_CELLlSetPriority(cell, -1, prio);
    NNS_G2dArrangeOBJ1D(oam, cnv->width, cnv->height, x, y, GX_OAM_COLORMODE_16, cnv->name,
                        NNS_G2D_OBJVRAMMODE_128K);
}

void DWCi_FNTlRenewBg(void *canvas)
{
    if (canvas == &MemFont->bg[0])
    {
        MemFont->renew[0] = true;
    }
    else
    {
        MemFont->renew[1] = true;
    }
}

int DWCi_FNTlMeasureText(void *canvas, u16 *string)
{
    TextCanvas *textCanvas = canvas;

    return NNS_G2dTextCanvasGetTextWidth(&textCanvas->text, string);
}
