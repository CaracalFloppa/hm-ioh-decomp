/* graphics.c: the Wi-Fi setup utility's display planes and windows (overlay 6). Library code.
 *
 * Each function works on the sub screen's 2D engine when `lcd` is 1 and on the main one otherwise, through the
 * SDK's register inlines. `wnd` picks window 0 or 1 (DWCi_GXlSetWndPosition), or window 0, window 1, the OBJ window
 * or the outside (DWCi_GXlSetWndPlane). */
#include <stdbool.h>
#include "graphics.h"
#include <nitro.h>

void DWCi_GXlVisible(int lcd, int plane)
{
    if (lcd == 1)
    {
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() | plane);
    }
    else
    {
        GX_SetVisiblePlane(GX_GetVisiblePlane() | plane);
    }
}

void DWCi_GXlInvisible(int lcd, int plane)
{
    if (lcd == 1)
    {
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~plane);
    }
    else
    {
        GX_SetVisiblePlane(GX_GetVisiblePlane() & ~plane);
    }
}

void DWCi_GXlSetWndPosition(int lcd, int wnd, RECT *r)
{
    if (lcd == 1)
    {
        if (wnd == 0)
        {
            G2S_SetWnd0Position(r->l, r->t, r->r, r->b);
        }
        else
        {
            G2S_SetWnd1Position(r->l, r->t, r->r, r->b);
        }
    }
    else
    {
        if (wnd == 0)
        {
            G2_SetWnd0Position(r->l, r->t, r->r, r->b);
        }
        else
        {
            G2_SetWnd1Position(r->l, r->t, r->r, r->b);
        }
    }
}

void DWCi_GXlSetWndPlane(int lcd, int wnd, int plane, bool effect)
{
    switch (wnd)
    {
    case 0:
        if (lcd == 1)
        {
            G2S_SetWnd0InsidePlane(plane, effect);
        }
        else
        {
            G2_SetWnd0InsidePlane(plane, effect);
        }
        break;
    case 1:
        if (lcd == 1)
        {
            G2S_SetWnd1InsidePlane(plane, effect);
        }
        else
        {
            G2_SetWnd1InsidePlane(plane, effect);
        }
        break;
    case 2:
        if (lcd == 1)
        {
            G2S_SetWndOBJInsidePlane(plane, effect);
        }
        else
        {
            G2_SetWndOBJInsidePlane(plane, effect);
        }
        break;
    case 3:
        if (lcd == 1)
        {
            G2S_SetWndOutsidePlane(plane, effect);
        }
        else
        {
            G2_SetWndOutsidePlane(plane, effect);
        }
        break;
    }
}
