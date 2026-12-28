/* effect.c: the Wi-Fi setup utility's screen fades (overlay 6). Library code.
 *
 * One EFFPRM per screen (param[0] the top screen, lcd 1; param[1] the bottom, lcd 0) runs a task for `frame`
 * frames. A fade's kind picks its course: 0 from black, 1 to black, 2 from white, 3 to white. DWCi_EFFlFade's
 * BRIGHT is the start; TABLE's bit 0 counts down from 16 and bit 4 darkens; taskFade's BRIGHT is the end.
 * DWCi_EFFlWait only waits; both refuse while one runs. */
#include <stdbool.h>
#include "effect.h"
#include "heap.h"
#include "task.h"
#include <nitro.h>

typedef struct EFFPRM
{
    void *task;
    s16 elapsed;                /* the frames run */
    u16 frame;                  /* the frames to run */
    u8 kind;
    bool flag;                  /* running */
} EFFPRM;

typedef struct MEMEFFECT
{
    EFFPRM param[2];
} MEMEFFECT;

static void taskFade(void *task, void *work);
static void taskWait(void *task, void *work);

static MEMEFFECT *MemEffect;

void DWCi_EFFlInit(void)
{
    MemEffect = DWCi_HEAPlAllocEx(sizeof(MEMEFFECT), 4);

    G2_SetBlendBrightness(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                          GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 16);
    G2S_SetBlendBrightness(GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                           GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 16);
}

void DWCi_EFFlEnd(void)
{
    DWCi_HEAPlFree_((void **)&MemEffect);
}

bool DWCi_EFFlCheck(int lcd)
{
    return (lcd == 1 ? &MemEffect->param[0] : &MemEffect->param[1])->flag;
}

bool DWCi_EFFlFade(int kind, int lcd, int plane, int frame)
{
    s8 BRIGHT[4] = { -16, 0, 16, 0 };

    EFFPRM *prm = lcd == 1 ? &MemEffect->param[0] : &MemEffect->param[1];

    if (prm->flag)
    {
        return false;
    }

    if (lcd == 1)
        G2S_SetBlendBrightness(plane, BRIGHT[kind]);
    else
        G2_SetBlendBrightness(plane, BRIGHT[kind]);

    prm->task = DWCi_TSKlForm(1, taskFade, prm, 200);
    prm->elapsed = 0;
    prm->kind = (u8)kind;
    prm->frame = (u16)frame;
    prm->flag = true;

    return true;
}

static void taskFade(void *task, void *work)
{
    u8 TABLE[4] = { 0x11, 0x10, 0x01, 0x00 };
    s8 BRIGHT[4] = { 0, -16, 0, 16 };

    EFFPRM *prm = (EFFPRM *)work;
    int value;

    prm->elapsed++;
    value = FX_DivS32(prm->elapsed << 4, prm->frame);

    if (TABLE[prm->kind] & 0x01)
        value = 16 - value;
    if (TABLE[prm->kind] & 0x10)
        value = -value;

    if (prm == &MemEffect->param[0])
        G2S_ChangeBlendBrightness(value);
    else
        G2_ChangeBlendBrightness(value);

    if (prm->elapsed < prm->frame)
    {
        return;
    }

    if (prm == &MemEffect->param[0])
        G2S_ChangeBlendBrightness(BRIGHT[prm->kind]);
    else
        G2_ChangeBlendBrightness(BRIGHT[prm->kind]);

    prm->flag = false;
    DWCi_TSKlDelete(1, task);
}

bool DWCi_EFFlWait(int frame)
{
    EFFPRM *prm = &MemEffect->param[0];

    if (prm->flag)
    {
        return false;
    }

    prm->task = DWCi_TSKlForm(1, taskWait, prm, 200);
    prm->elapsed = 0;
    prm->frame = (u16)frame;
    prm->flag = true;

    return true;
}

static void taskWait(void *task, void *work)
{
    EFFPRM *prm = (EFFPRM *)work;

    prm->elapsed++;
    if (prm->elapsed < prm->frame)
    {
        return;
    }

    prm->flag = false;
    DWCi_TSKlDelete(1, task);
}
