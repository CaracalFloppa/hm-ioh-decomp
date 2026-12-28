/* keyboard.h: the setup utility's software keyboard. DWCi_KBlGet returns this frame's key: its character, 0x80
 * erase, 0x82 / 0x83 the two buttons, 0 none, 0xFF until the keyboard is up. */
#ifndef DWCUTIL_KEYBOARD_H_
#define DWCUTIL_KEYBOARD_H_

#include <stdbool.h>

void DWCi_KBlInit(void);
void DWCi_KBlEnd(void);
int DWCi_KBlGet(void);
void DWCi_KBlSetErase(bool enable);
void DWCi_KBlSetInput(bool enable);
bool DWCi_KBlIsInit(void);

#endif
