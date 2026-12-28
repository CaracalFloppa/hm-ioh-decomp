/* Host-test stand-in for NitroSDK's nitro/spi/ARM9/tp.h: the touch panel types and calls the tested sources use
 * (tools/test_host_systems.py). */
#ifndef HOST_NITRO_TP_H
#define HOST_NITRO_TP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    unsigned short x;
    unsigned short y;
    unsigned short touch;
    unsigned short validity;
} TPData;

typedef struct {
    short x0, y0;
    short xDotSize, yDotSize;
} TPCalibrateParam;

void TP_Init(void);
int TP_GetUserInfo(TPCalibrateParam *param);
void TP_SetCalibrateParam(const TPCalibrateParam *param);

#ifdef __cplusplus
}
#endif

#endif
