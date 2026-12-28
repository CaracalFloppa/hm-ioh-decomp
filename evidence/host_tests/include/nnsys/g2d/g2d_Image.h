/* Host-test stand-in for NitroSystem's nnsys/g2d/g2d_Image.h (tools/test_host_systems.py): the image records at
 * their sizes; the tests never look inside them. */
#ifndef HOST_NNS_G2D_IMAGE_H
#define HOST_NNS_G2D_IMAGE_H

#include <nitro/types.h>

typedef struct {
    u32 words[6];
} NNSG2dImageAttr;

typedef struct {
    u32 words[9];
} NNSG2dImageProxy;

typedef struct {
    u32 words[5];
} NNSG2dImagePaletteProxy;

typedef struct NNSG2dCharacterData NNSG2dCharacterData;

#endif
