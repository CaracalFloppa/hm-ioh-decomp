/* search.h: the setup utility's access-point search. DWCi_SEARCHlGetApInfo hands out the list of access points
 * found and returns their number; `wep` is the access point's security (0 none, 1 WEP, 2 one the utility cannot set
 * up) and `level` its signal strength, 0 .. 3. */
#ifndef DWCUTIL_SEARCH_H_
#define DWCUTIL_SEARCH_H_

#include <stdbool.h>
#include <nitro/types.h>

typedef struct tagAPINFO
{
    u8 ssid[32];
    u8 bssid[6];
    u16 level;
    u8 wep;
} APINFO;

void DWCi_SEARCHlInit(void);
void DWCi_SEARCHlEnd(void);
bool DWCi_SEARCHlBegin(void);
bool DWCi_SEARCHlStop(void);
int DWCi_SEARCHlGetApInfo(APINFO **info);

#endif
