/* widget_renderer.cpp: the cell renderer's setup and its surface callbacks. cell_renderer_init
 * gives a cell's renderer its one target surface, whose OAM and affine register callbacks are this
 * file's cell_renderer_entry_oam/_affine; they register into the OAM manager g2d_oam_manager, which
 * cell_renderer_set_manager sets (CellVramTrans's constructor passes its own). */
#include "system/render/widget_renderer.hpp"

#include <nnsys/g2d/g2d_OAM.h>

// --------------------
// DATA
// --------------------

/* The OAM manager the surfaces' register callbacks use. */
NNSG2dOamManagerInstance *g2d_oam_manager;

// --------------------
// FUNCTIONS
// --------------------

/* The surfaces' OAM register callback (NNSG2dOamRegisterFunction): the OAM goes to the OAM
 * manager with its affine index. */
BOOL cell_renderer_entry_oam(const GXOamAttr *oam, u16 affine_index, BOOL double_affine)
{
    return NNS_G2dEntryOamManagerOamWithAffineIdx(g2d_oam_manager, oam, affine_index);
}

/* The surfaces' affine register callback (NNSG2dAffineRegisterFunction): the matrix goes to the
 * OAM manager. */
u16 cell_renderer_entry_affine(const MtxFx22 *mtx)
{
    return NNS_G2dEntryOamManagerAffine(g2d_oam_manager, mtx);
}

/* Set up a cell's renderer with its one target surface: the whole 256x192 screen, the main-3D
 * surface type, this file's register callbacks, and the cell's character and palette proxies. */
void cell_renderer_init(NNSG2dRendererInstance *renderer, NNSG2dRenderSurface *surface,
                        const NNSG2dImageProxy *image, const NNSG2dImagePaletteProxy *palette)
{
    NNS_G2dInitRenderer(renderer);
    NNS_G2dInitRenderSurface(surface);
    surface->viewRect.posTopLeft.x = 0;
    surface->viewRect.posTopLeft.y = 0;
    surface->viewRect.sizeView.x = GX_LCD_SIZE_X << FX32_SHIFT;
    surface->viewRect.sizeView.y = GX_LCD_SIZE_Y << FX32_SHIFT;
    NNS_G2dAddRendererTargetSurface(renderer, surface);
    NNS_G2dSetRendererImageProxy(renderer, image, palette);
    surface->pFuncOamRegister = cell_renderer_entry_oam;
    surface->pFuncOamAffineRegister = cell_renderer_entry_affine;
    surface->type = NNS_G2D_SURFACETYPE_MAIN3D;
}

/* Set the OAM manager the register callbacks use. */
void cell_renderer_set_manager(NNSG2dOamManagerInstance *manager)
{
    g2d_oam_manager = manager;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_02107cbc;
