/* cell.h: the setup utility's OBJ cells, groups of OAM entries placed and shown together. */
#ifndef DWCUTIL_CELL_H_
#define DWCUTIL_CELL_H_

#include <stdbool.h>
#include <nitro.h>

void DWCi_CELLlInit(void);
void DWCi_CELLlEnd(void);
void *DWCi_CELLlForm(int lcd, int num, bool head);
void DWCi_CELLlDelete(void *cell);
GXOamAttr *DWCi_CELLlGetObj(void *cell, int idx);
int DWCi_CELLlGetObjNum(void *cell);
void DWCi_CELLlSetEffect(void *cell, int idx, GXOamEffect effect, int affine);
void DWCi_CELLlSetPalette(void *cell, int idx, GXOamMode mode, int paletteNo);
void DWCi_CELLlSetPosition(void *cell, int idx, int x, int y);
void DWCi_CELLlSetPriority(void *cell, int idx, int priority);
void DWCi_CELLlGetPosition(void *cell, int idx, int *x, int *y);

#endif
