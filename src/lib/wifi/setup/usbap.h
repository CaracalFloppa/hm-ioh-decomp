/* usbap.h: the setup utility's search for Nintendo Wi-Fi USB Connectors. The callback hears 0 (no connector in
 * range), 1 (one that admits this DS: its owner pressed the register button on the PC) or 2 (both kinds in
 * range). With only connectors that do not admit it, it hears nothing. */
#ifndef DWCUTIL_USBAP_H_
#define DWCUTIL_USBAP_H_

#include <stdbool.h>

bool DWCi_USBAPlBegin(void (*callback)(int));
bool DWCi_USBAPlEnd(void);
void DWCi_USBAPlSetCallback(void (*callback)(int));

#endif
