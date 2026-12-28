/* widget_list.cpp: WidgetList, the cells queued for drawing this frame: queueing (add), the
 * animation tick (update) and the draw pass (render, draw_cell). */
#include "system/render/widget_list.hpp"

#include <nitro/gx/g3.h>
#include <nitro/gx/g3imm.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/g2d_Renderer.h>
#include <nnsys/g3d/gecom.h>

#include "system/render/gx_display_init.hpp"
#include "system/render/widget_renderer.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

/* The depth offset draw_cell adds to world-positioned cells; the constructor sets it. */
int world_cell_depth_offset;

// --------------------
// FUNCTIONS
// --------------------

WidgetList::WidgetList() : in_world_scene(0), screen_base_z(0)
{
    world_cell_depth_offset = FX32_CONST(5);
}

WidgetList::~WidgetList()
{
}

void WidgetList::reserve()
{
    widgets.reserve(WIDGET_LIST_CAPACITY);
}

void WidgetList::clear()
{
    widgets.clear();
}

void WidgetList::add(Cell *cell)
{
    if ((cell->draw_flags & CELL_ONSCREEN_ONLY) != 0) {
        if (cell->x < FX32_CONST(-32))
            return;
        if (cell->x > FX32_CONST(288))
            return;
        if (cell->y < FX32_CONST(-32))
            return;
        if (cell->y > FX32_CONST(240))
            return;
    }
    cell_renderer_init(&cell->renderer, &cell->surface, &cell->image_proxy, &cell->palette_proxy);
    widgets.push_back(cell);
}

void WidgetList::update()
{
    unsigned int i;

    for (i = 0; i < widgets.size(); i++) {
        Cell *cell = widgets[i];
        NNSG2dCellAnimation *anim = cell->cell_animation;

        if (anim == 0)
            continue;
        if (cell->draw_flags & CELL_ANIM_PAUSED)
            continue;
        NNS_G2dTickCellAnimation(anim, CELL_ANIM_TICK);
    }
}

#include <nitro/itcm_begin.h>

/* Skips a CELL_HIDDEN cell. Polygon id 1 for CELL_POLYGON_ID_1; the light color as the diffuse
 * color for CELL_LIT, else white.
 *
 * The depth, in a world scene (in_world_scene): a CELL_SCREEN_SPACE cell is drawn in front of the
 * scene (SCREEN_SPACE_DEPTH plus screen_base_z); any other sits world_cell_depth_offset forward of
 * its own depth. With a focus set its depth also follows its distance from the focus, as
 * BillboardDrawList::draw_sprite does; without one, cells near the top of the screen come
 * TOP_OF_SCREEN_DEPTH further forward. CELL_DEPTH_STEPPED steps the cell's sprites back by 0.05
 * each; with a focus set it also adds 0.5 to the cell's stored depth on every draw, which only the
 * next draw sees. */
void WidgetList::draw_cell(Cell *cell)
{
    bool lifted;
    fx32 z;

    if (cell->draw_flags & CELL_HIDDEN)
        return;
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE,
                   (cell->draw_flags & CELL_POLYGON_ID_1) ? 1 : 0, cell->alpha,
                   GX_POLYGON_ATTR_MISC_NONE);
    if (!(cell->draw_flags & CELL_LIT)) {
        G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), TRUE);
    } else {
        u8 *light = gx_light_color_get();

        G3_MaterialColorDiffAmb(
            GX_RGB(light[GX_LIGHT_RED], light[GX_LIGHT_GREEN], light[GX_LIGHT_BLUE]),
            GX_RGB(31, 31, 31), TRUE);
    }
    lifted = false;
    NNS_G2dBeginRendering(&cell->renderer);
    if ((cell->draw_flags & CELL_SCREEN_SPACE) && in_world_scene == 1) {
        NNS_G2dSetRendererSpriteZoffset(&cell->renderer, 0);
    } else if (in_world_scene == 0) {
        NNS_G2dSetRendererSpriteZoffset(&cell->renderer, 0);
    } else if (cell->draw_flags & CELL_DEPTH_STEPPED) {
        NNS_G2dSetRendererSpriteZoffset(&cell->renderer, FX32_CONST(-0.05));
        lifted = true;
    } else {
        NNS_G2dSetRendererSpriteZoffset(&cell->renderer, 0);
    }
    NNS_G2dPushMtx();
    if ((cell->draw_flags & CELL_SCREEN_SPACE) && in_world_scene == 1) {
        NNS_G2dTranslate(cell->x, cell->y, cell->z + SCREEN_SPACE_DEPTH + screen_base_z);
    } else if (in_world_scene) {
        if (has_focus) {
            fx32 depth = cell->world_z;
            fx32 focus = focus_z;

            z = cell->z;
            if (focus >= depth) {
                z += FX_Mul(MATH_ABS(focus - depth), FX32_CONST(0.35));
            } else if (focus <= depth) {
                fx32 distance = depth - focus;

                if (MATH_ABS(distance) > FX32_CONST(4))
                    z -= FX_Mul(MATH_ABS(distance) - FX32_CONST(4), FX32_CONST(0.45));
            }
            /* This changes the cell's stored z, not this draw's: it builds up each draw until
             * the owner sets z again. */
            if (lifted)
                cell->z += FX32_CONST(0.5);
            NNS_G2dTranslate(cell->x, cell->y, z + world_cell_depth_offset);
        } else if (cell->y < FX32_CONST(60)) {
            NNS_G2dTranslate(cell->x, cell->y,
                             cell->z + world_cell_depth_offset + TOP_OF_SCREEN_DEPTH);
        } else {
            NNS_G2dTranslate(cell->x, cell->y, cell->z + world_cell_depth_offset);
        }
    } else {
        NNS_G2dTranslate(cell->x, cell->y, cell->z);
    }
    NNS_G2dScale(cell->scale_x, cell->scale_y, FX32_ONE);
    if (cell->cell_animation)
        NNS_G2dDrawCellAnimation(cell->cell_animation);
    else
        NNS_G2dDrawCell(cell->cell_bank->pCellDataArrayHead);
    NNS_G2dPopMtx();
    NNS_G2dEndRendering();
    NNS_G2dSetRendererSpriteZoffset(&cell->renderer, 0);
}

#include <nitro/itcm_end.h>

void WidgetList::render()
{
    unsigned int i;

    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PushMtx();
    for (i = 0; i < widgets.size(); i++)
        draw_cell(widgets[i]);
    G3_PopMtx(1);
    NNS_G3dGeFlushBuffer();
    NNS_G2dUpdateCellTransferStateManager();
}

void WidgetList::focus_set(const VecFx32 *pos, bool set)
{
    focus_z = pos->z;
    has_focus = set;
}
