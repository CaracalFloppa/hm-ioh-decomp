/* main.h: the setup utility's entry and scene switching. DWCi_Language gives the DWC_LANGUAGE_* the utility runs
 * in. */
#ifndef DWCUTIL_MAIN_H_
#define DWCUTIL_MAIN_H_

#include <stdbool.h>
#include <nitro/types.h>

void DWCi_ChangeScene(void (*scene)(void));
void DWCi_SetParam_(void *first, void *second);
void DWCi_GetParam_(void **first, void **second);
void DWCi_SetParam2_(void *first, void *second);
void DWCi_GetParam2_(void **first, void **second);
int DWCi_Language(void);
int DWCi_Entry(void);
bool DWCi_Flag(u32 flag);
void DWCi_EndUtility(void);
u8 kDWCi_Language(void);

#endif
