/* step.h: the setup utility's step bar at the top of the screen. */
#ifndef DWCUTIL_STEP_H_
#define DWCUTIL_STEP_H_

#include <stdbool.h>

void DWCi_STEPlBegin(int step);
void DWCi_STEPlEnd(void);
void DWCi_STEPlChange(int step);
int DWCi_STEPlGet(void);
bool DWCi_STEPlIsEnd(void);
void DWCi_STEPlChangeScr(int step);

#endif
