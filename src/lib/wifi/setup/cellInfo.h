/* cellInfo.h: the setup utility's cell data: OBJ attributes and cells built from the loaded cell file's entries. */
#ifndef DWCUTIL_CELLINFO_H_
#define DWCUTIL_CELLINFO_H_

#include <stdbool.h>
#include <nitro.h>

void DWCi_CEINlRead(int lcd, char *file);
void DWCi_CEINlRelease(int lcd);
int DWCi_CEINlGetObjCount(int lcd, int idx);
void DWCi_CEINlSet(int lcd, int idx, GXOamAttr *obj);
GXOamAttr *DWCi_CEINlSetExObj(int lcd, int idx);
void *DWCi_CEINlSetExCell(int lcd, int idx, bool head);

#endif
