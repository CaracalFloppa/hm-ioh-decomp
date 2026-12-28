/* model_effect_node.cpp: the model effect, an EffectNode drawing one animated model. The class
 * is in game/minigames/model_effect_node.hpp; its two empty update hooks are inline there. */
#include "game/minigames/model_effect_node.hpp"

#include <string.h>

// --------------------
// FUNCTIONS
// --------------------

ModelEffectNode::ModelEffectNode(char *model_path, char *joint_anm_path, char *material_anm_path)
{
    load_model(model_path);
    attach_joint_anm(joint_anm_path);
    attach_material_anm(material_anm_path);
}

ModelEffectNode::~ModelEffectNode()
{
    free_model();
}

void ModelEffectNode::update_hook()
{
    pre_update_hook();
    model.update();
    post_update_hook();
}

void ModelEffectNode::render_hook()
{
    model.render();
}

void ModelEffectNode::load_model(char *path)
{
    model.load(path);
}

void ModelEffectNode::attach_joint_anm(char *path)
{
    if (!has_anm_path(path))
        return;
    joint_anm.bind(model.model, path);
    joint_anm.play(0);
    model.set_slot(MODEL_SLOT_JOINT, &joint_anm);
}

void ModelEffectNode::attach_material_anm(char *path)
{
    if (!has_anm_path(path))
        return;
    material_anm.bind(model.model, path);
    material_anm.play(0);
    model.set_slot(MODEL_SLOT_MATERIAL, &material_anm);
}

void ModelEffectNode::free_model()
{
    material_anm.detach();
    joint_anm.detach();
    model.free_model();
}

bool ModelEffectNode::has_anm_path(char *path)
{
    return path != 0 && strlen(path) != 0;
}
