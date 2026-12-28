/* graphics.h: the setup utility's display planes and windows. */
#ifndef DWCUTIL_GRAPHICS_H_
#define DWCUTIL_GRAPHICS_H_

#include <stdbool.h>
#include "foundation.h"

void DWCi_GXlVisible(int lcd, int plane);
void DWCi_GXlInvisible(int lcd, int plane);
void DWCi_GXlSetWndPosition(int lcd, int wnd, RECT *r);
void DWCi_GXlSetWndPlane(int lcd, int wnd, int plane, bool effect);

#endif
