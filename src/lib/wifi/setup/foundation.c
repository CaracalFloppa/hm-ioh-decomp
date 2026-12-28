/* foundation.c: the Wi-Fi setup utility's screen geometry, rectangles, areas and points (overlay 6). Library
 * code.
 *
 * The game's link dead-strips DWCi_SCREEN_AREA, DWCi_FindLowestSetBit, DWCi_CalcRectSpanX, DWCi_CalcRectSpanY and
 * DWCi_SetArea. */
#include "foundation.h"

const RECT DWCi_R_SCR = { 0, 0, 256, 192 };            /* the whole screen */
const AREA DWCi_SCREEN_AREA = { 0, 0, 256, 192 };

s32 DWCi_FindLowestSetBit(u32 bits)                     /* the lowest set bit's number, -1 for none */
{
    s32 num;

    for (num = 0; num < 32; num++)
    {
        if ((bits >> num) & 1)
        {
            return num;
        }
    }

    return -1;
}

void DWCi_InputCoord(s32 x, s32 y, COORD *coord)
{
    coord->x = (u16)x;
    coord->y = (u16)y;
}

void DWCi_InputRect(int l, int t, int r, int b, RECT *rect)
{
    rect->l = (u16)l;
    rect->t = (u16)t;
    rect->r = (u16)r;
    rect->b = (u16)b;
}

int DWCi_CalcRectSpanX(const RECT *r)
{
    return r->r - r->l;
}

int DWCi_CalcRectSpanY(const RECT *r)
{
    return r->b - r->t;
}

void DWCi_Coord2Rect(const COORD *coord, const Extent *size, RECT *rect)
{
    rect->l = coord->x;
    rect->t = coord->y;
    rect->r = (u16)(coord->x + size->x);
    rect->b = (u16)(coord->y + size->y);
}

void DWCi_SetArea(int l, int t, int w, int h, AREA *area)
{
    area->l = (u16)l;
    area->t = (u16)t;
    area->w = (u16)w;
    area->h = (u16)h;
}
