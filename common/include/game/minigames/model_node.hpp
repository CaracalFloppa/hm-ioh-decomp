/* model_node.hpp: the class of src/game/minigames/model_node.cpp. */
#ifndef IOH_MODEL_NODE_HPP
#define IOH_MODEL_NODE_HPP

#include <nnsys/g3d/kernel.h>

#include "common/fixed_list.hpp"
#include "common/fx.hpp"
#include "common/types.h"

#include "system/render/model.hpp"

class ModelAnmWrapper;

/* ModelNode's animation slots, by what binds to them (ModelNode::set_slot); none binds slot 1. */
enum ModelNodeSlot {
    MODEL_SLOT_JOINT = 0,       /* a joint animation (.nsbca) */
    MODEL_SLOT_MATERIAL = 2,    /* a material animation (.nsbma) */
    MODEL_SLOT_TEXTURE_SRT = 3, /* a texture SRT animation (.nsbta, the "fanim" files) */
    MODEL_SLOT_COUNT = 4
};

/* ModelNode: one G3 model (model_load_file) with up to four animation wrappers that its update
 * advances; render pushes the model on the model list. Embedded in the minigames' model effects,
 * the sheep, the dancing cow and the petted animal. */
class ModelNode
{
  public:
    ModelNode();
    virtual ~ModelNode();
    virtual void update(); /* each slot's ModelAnmWrapper::update */
    virtual void render(); /* ModelList::push */
    void load(char *path);
    void free_model(); /* also empties the slots */
    void set_slot(ModelNodeSlot index, ModelAnmWrapper *anm);
    void clear_slots();
    void set_init_func(NNSG3dSbcCallBackFunc func); /* NNS_G3dRenderObjSetInitFunc */
    void set_callback(NNSG3dSbcCallBackFunc func, u8 cmd,
                      NNSG3dSbcCallBackTiming timing); /* NNS_G3dRenderObjSetCallBack */
    void set_position(const VecFx32 *pos);
    void set_position(s32 x, s32 y, s32 z);
    void set_angle(int angle); /* local matrix = Y rotation */
    void rotate(int angle);    /* local matrix *= Y rotation */
    void set_scale(s32 x, s32 y, s32 z);
    void check(); /* empty, called before the model is used */

    ModelInstance *model;
    FixedList<ModelAnmWrapper *, MODEL_SLOT_COUNT> slots;
};
IOH_CHECK_OFFSET(ModelNode, model, 0x04);
IOH_CHECK_OFFSET(ModelNode, slots, 0x08);
IOH_CHECK_SIZE(ModelNode, 0x1C);

#endif
