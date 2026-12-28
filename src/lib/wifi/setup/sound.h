/* sound.h: the setup utility's sound effects. */
#ifndef DWCUTIL_SOUND_H_
#define DWCUTIL_SOUND_H_

#include <nitro/types.h>

void DWCi_SNDlInit(void);
void DWCi_SNDlEnd(void);
void DWCi_SNDlPlay(int soundNo);
void DWCi_SNDlSetVolume(int volume);
void DWCi_SNDlSetPitch(u16 mask, int pitch);
void DWCi_SNDlStop(void);

#endif
