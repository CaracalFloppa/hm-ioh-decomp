/* NitroSystem g2d/g2d_Softsprite.c's NNS_G2dSetupSoftwareSpriteCamera as IoH links it: an older
 * revision than the public one of 2007-11-26 in vendor/ (its camera is the orthographic projection
 * alone, then the position matrix mode, where the public one adds G3_LookAt), and placed apart from
 * IoH's other g2d_Softsprite functions, between g2d_Load.c and g2d_Animation.c. */
#include <nitro.h>
#include <nnsys/g2d/g2d_Softsprite.h>

void NNS_G2dSetupSoftwareSpriteCamera (void)
{
    G3_ViewPort(0, 0, 255, 191);

    G3_OrthoW(FX32_ONE * 0,
              FX32_ONE * 192,
              FX32_ONE * 0,
              FX32_ONE * 256,
              FX32_ONE * -1024,
              FX32_ONE * 1024,
              FX32_ONE * 1024,
              NULL);

    G3_StoreMtx(0);
    G3_MtxMode(GX_MTXMODE_POSITION);
}
