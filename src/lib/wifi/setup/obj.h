/* obj.h: the setup utility's OAM entries. */
#ifndef DWCUTIL_OBJ_H_
#define DWCUTIL_OBJ_H_

#include <nitro.h>

void DWCi_OBJlInit(void);
void DWCi_OBJlEnd(void);
GXOamAttr *DWCi_OBJlFormGx(int lcd);
void DWCi_OBJlDelete(GXOamAttr *obj);
void *DWCi_OBJlGetOam(int lcd, int idx);

#endif
