/* model_node.cpp: the minigames' model node, one G3 model with four animation slots.
 *
 * The class is in game/minigames/model_node.hpp.
 */
#include "game/minigames/model_node.hpp"

#include <nitro/fx/fx_mtx33.h>
#include <nitro/fx/fx_trig.h>
#include <nnsys/g3d/model.h>

#include "common/heap.h"

#include "game/minigames/model_anm_wrapper.hpp"

#include "system/render/model.hpp"

// --------------------
// FUNCTIONS
// --------------------

ModelNode::ModelNode() : model(0)
{
    clear_slots();
}

ModelNode::~ModelNode()
{
    free_model();
}

void ModelNode::update()
{
    check();
    for (ModelAnmWrapper **it = slots.begin(); it != slots.end(); it++) {
        if (*it != 0)
            (*it)->update();
    }
}

void ModelNode::render()
{
    check();
    ModelList::instance()->push(model);
}

void ModelNode::load(char *path)
{
    free_model();
    model = model_load_file(path);
    NNS_G3dMdlSetMdlLightEnableFlagAll(model->model_info, 0xf);
}

void ModelNode::free_model()
{
    if (model == 0)
        return;
    model->free();
    operator delete(model->buffer);
    delete model;
    model = 0;
    clear_slots();
}

void ModelNode::set_slot(ModelNodeSlot index, ModelAnmWrapper *anm)
{
    slots[index] = anm;
}

void ModelNode::clear_slots()
{
    for (ModelAnmWrapper **it = slots.begin(); it != slots.end(); it++)
        *it = 0;
}

void ModelNode::set_init_func(NNSG3dSbcCallBackFunc func)
{
    check();
    NNS_G3dRenderObjSetInitFunc(&model->render, func);
}

void ModelNode::set_callback(NNSG3dSbcCallBackFunc func, u8 cmd, NNSG3dSbcCallBackTiming timing)
{
    check();
    NNS_G3dRenderObjSetCallBack(&model->render, func, NULL, cmd, timing);
}

void ModelNode::set_position(const VecFx32 *pos)
{
    set_position(pos->x, pos->y, pos->z);
}

void ModelNode::set_position(s32 x, s32 y, s32 z)
{
    ModelInstance *instance;

    check();
    instance = model;
    instance->position.x = x;
    instance->position.y = y;
    instance->position.z = z;
}

void ModelNode::set_angle(int angle)
{
    check();
    MTX_RotY33_(&model->local_matrix, FX_SinIdx(angle), FX_CosIdx(angle));
}

void ModelNode::rotate(int angle)
{
    MtxFx33 rotation;

    check();
    MTX_RotY33_(&rotation, FX_SinIdx(angle), FX_CosIdx(angle));
    MTX_Concat33(&model->local_matrix, &rotation, &model->local_matrix);
}

void ModelNode::set_scale(s32 x, s32 y, s32 z)
{
    ModelInstance *instance;

    check();
    instance = model;
    instance->scale.x = x;
    instance->scale.y = y;
    instance->scale.z = z;
}

void ModelNode::check()
{
}
