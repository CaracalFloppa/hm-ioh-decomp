/* font.h: the setup utility's text canvases. */
#ifndef DWCUTIL_FONT_H_
#define DWCUTIL_FONT_H_

#include <stdbool.h>
#include <nitro/types.h>

void DWCi_FNTlInit(void);
void DWCi_FNTlEnd(void);
void *DWCi_FNTlFormEx(int lcd, int width, int height, bool head, int *obj, int font);
void DWCi_FNTlDelete(void *canvas);
void *DWCi_FNTlFormBgEx(int lcd, int font);
void DWCi_FNTlDeleteBg(void *canvas);
void DWCi_FNTlDeleteBgLcd(int lcd);
void DWCi_FNTlDraw(void *canvas, int x, int y, int color, u32 flag, u16 *txt);
void DWCi_FNTlDrawCharEx(void *canvas, int x, int y, int color, u16 chr, int font);
void DWCi_FNTlDrawStringEx(void *canvas, int x, int y, int color, int interval, u16 *txt, int font);
void DWCi_FNTlDrawRect(void *canvas, int x, int y, int w, int h, int color, u32 flag, u16 *txt);
void DWCi_FNTlClear(void *canvas, int color);
void DWCi_FNTlFillArea(void *canvas, int x, int y, int w, int h, int color);
void DWCi_FNTlDisp(void *canvas, int x, int y, void *cell, int prio);
void DWCi_FNTlRenewBg(void *canvas);
int DWCi_FNTlMeasureText(void *canvas, u16 *string);

#endif
