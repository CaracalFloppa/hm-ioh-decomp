/* foundation.h: the setup utility's screen geometry. A RECT holds edges, an AREA a corner and a size; COORD and
 * Extent are one x/y pair. */
#ifndef DWCUTIL_FOUNDATION_H_
#define DWCUTIL_FOUNDATION_H_

#include <nitro/types.h>

typedef struct tagCOORD
{
    u16 x;
    u16 y;
} COORD, Extent;

typedef struct tagRECT
{
    u16 l;
    u16 t;
    u16 r;
    u16 b;
} RECT;

typedef struct tagAREA
{
    u16 l;
    u16 t;
    u16 w;
    u16 h;
} AREA;

extern const RECT DWCi_R_SCR;
extern const AREA DWCi_SCREEN_AREA;

s32 DWCi_FindLowestSetBit(u32 bits);
void DWCi_InputCoord(s32 x, s32 y, COORD *coord);
void DWCi_InputRect(int l, int t, int r, int b, RECT *rect);
int DWCi_CalcRectSpanX(const RECT *r);
int DWCi_CalcRectSpanY(const RECT *r);
void DWCi_Coord2Rect(const COORD *coord, const Extent *size, RECT *rect);
void DWCi_SetArea(int l, int t, int w, int h, AREA *area);

#endif
