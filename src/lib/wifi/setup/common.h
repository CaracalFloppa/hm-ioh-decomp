/* common.h: the setup utility's shared helpers. DWCi_CMNlFontFlag gives the text flags of the language in use.
 * DWCi_CMNlLoadResource's loader is one of the SDK's GX_Load* functions; their source pointer is const. */
#ifndef DWCUTIL_COMMON_H_
#define DWCUTIL_COMMON_H_

#include <nitro/types.h>

char *DWCi_Char(char *name);
void DWCi_CMNlLoadResource(char *file, void (*func)(const void *, u32, u32));
void DWCi_CMNlStep(int step);
void DWCi_CMNlButton(int kind);
void DWCi_CMNlMsgDraw(int msgId);
void DWCi_CMNlMsgNameDraw(u16 *name, int msgId);
u32 DWCi_CMNlFontFlag(void);

#endif
