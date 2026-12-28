/* setting.h: the setup utility's connection settings. `idx` is the connection slot being set up. */
#ifndef DWCUTIL_SETTING_H_
#define DWCUTIL_SETTING_H_

#include <stdbool.h>
#include <nitro/types.h>
#include <bm/dwc_backup.h>

typedef struct tagSETTINGINFO
{
    DWCBMApInfo ap;
    u8 netmask[4];
    u8 idx;
    bool ipAuto;
    bool dnsAuto;
} SETTINGINFO;

void DWCi_SETTIGNlInit(void);
void DWCi_SETTIGNlEnd(void);
SETTINGINFO *DWCi_SETTIGNlGet(void);
void DWCi_SETTINGlSetIpAuto(bool automatic);
void DWCi_SETTINGlSetDnsAuto(bool automatic);
void DWCi_SETTINGlSetSsid(char *ssid);
void DWCi_SETTINGlSetWep(char *wep);
void DWCi_SETTINGlSetIp(char *ip);
void DWCi_SETTINGlSetNetMask(char *netmask);
void DWCi_SETTINGlSetGateway(char *gateway);
void DWCi_SETTINGlSetDnsP(char *dns);
void DWCi_SETTINGlSetDnsS(char *dns);
void DWCi_SETTINGlGetSsid(char *buf);
void DWCi_SETTINGlGetIp(char *buf);
void DWCi_SETTINGlGetNetMask(char *buf);
void DWCi_SETTINGlGetGateway(char *buf);
void DWCi_SETTINGlGetDnsP(char *buf);
void DWCi_SETTINGlGetDnsS(char *buf);
int DWCi_SETTINGlGetSetType(int idx);
void DWCi_SETTINGlSetSetting(int idx);
void DWCi_SETTINGlSet(void);
void DWCi_SETTINGlSetRaku(void *param);
void DWCi_SETTINGlSetAoss(void *param);
DWCMemMap *DWCi_SETTINGlGetMemMap(void);
void DWCi_SETTINGlErasePage(int page);
void DWCi_SETTINGlEraseAll(void);
void DWCi_SETTINGlConvAddress(char *adr, u8 *buf);

#endif
