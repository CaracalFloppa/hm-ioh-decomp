/* keyboard10.h: the setup utility's numeric keypad. DWCi_KB10lGet returns this frame's key: its digit, 0x10 erase,
 * 0x11 the second special key, 0x12 / 0x13 the two buttons, 0 none, 31 until the keypad is up. */
#ifndef DWCUTIL_KEYBOARD10_H_
#define DWCUTIL_KEYBOARD10_H_

#include <stdbool.h>

void DWCi_KB10lInit(void);
void DWCi_KB10lEnd(void);
int DWCi_KB10lGet(void);
void DWCi_KB10lSetErase(bool enable);
void DWCi_KB10lSetInput(bool enable);
void DWCi_KB10lSetShift(bool enable);
bool DWCi_KB10lIsInit(void);

#endif
