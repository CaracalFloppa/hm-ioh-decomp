/* Host-test stand-in for NitroSDK's nitro/fx/fx.h (tools/test_host_systems.py): the fixed-point types. */
#ifndef HOST_NITRO_FX_FX_H
#define HOST_NITRO_FX_FX_H

#include <nitro/types.h>

typedef s32 fx32;
typedef s16 fx16;
#define FX32_SHIFT 12
#define FX32_ONE ((fx32)(1 << FX32_SHIFT))

typedef struct {
    fx32 x, y, z;
} VecFx32;

typedef struct {
    fx16 x, y, z;
} VecFx16;

#endif
