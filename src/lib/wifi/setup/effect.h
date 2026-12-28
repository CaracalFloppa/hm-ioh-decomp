/* effect.h: the setup utility's screen fades. */
#ifndef DWCUTIL_EFFECT_H_
#define DWCUTIL_EFFECT_H_

#include <stdbool.h>

void DWCi_EFFlInit(void);
void DWCi_EFFlEnd(void);
bool DWCi_EFFlCheck(int lcd);
bool DWCi_EFFlFade(int kind, int lcd, int plane, int frame);
bool DWCi_EFFlWait(int frame);

#endif
