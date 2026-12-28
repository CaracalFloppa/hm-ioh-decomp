/* Host-test stand-in for NitroSDK's nitro/gx/gx.h: what the tested sources call (tools/test_host_systems.py). */
#ifndef HOST_NITRO_GX_H
#define HOST_NITRO_GX_H

#ifdef __cplusplus
extern "C" {
#endif

/* The main engine's master brightness, -16..16 (0 = normal); the test sets it. */
int GX_GetMasterBrightness(void);

#define GX_PLANEMASK_BG3 0x08

/* The visible planes of the main engine (GX_) and the sub engine (GXS_). */
int GX_GetVisiblePlane(void);
void GXS_SetVisiblePlane(int plane);

#ifdef __cplusplus
}
#endif

#endif
