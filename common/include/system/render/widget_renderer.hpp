/* widget_renderer.hpp: NitroSystem renderers that draw cells through the OAM manager, and the OAM
 * manager its surface callbacks register into. */
#ifndef IOH_WIDGET_RENDERER_HPP
#define IOH_WIDGET_RENDERER_HPP

#include <nnsys/g2d/g2d_OAM.h>
#include <nnsys/g2d/g2d_Renderer.h>

/* The OAM manager the widget renderer callbacks register into. */
extern NNSG2dOamManagerInstance *g2d_oam_manager;

BOOL cell_renderer_entry_oam(const GXOamAttr *oam, u16 affine_index, BOOL double_affine);
u16 cell_renderer_entry_affine(const MtxFx22 *mtx);
void cell_renderer_init(NNSG2dRendererInstance *renderer, NNSG2dRenderSurface *surface,
                        const NNSG2dImageProxy *image, const NNSG2dImagePaletteProxy *palette);
void cell_renderer_set_manager(NNSG2dOamManagerInstance *manager);

#endif
