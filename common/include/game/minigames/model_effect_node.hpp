/* model_effect_node.hpp: the class of src/game/minigames/model_effect_node.cpp. */
#ifndef IOH_MODEL_EFFECT_NODE_HPP
#define IOH_MODEL_EFFECT_NODE_HPP

#include "common/types.h"

#include "game/minigames/effect_node.hpp"
#include "game/minigames/model_anm_wrapper.hpp"
#include "game/minigames/model_node.hpp"

/* ModelEffectNode: an EffectNode drawing one ModelNode with two optional animations (slots 0 and
 * 2), the base of the petting minigame's looping effects (the notes, hearts and sparkles), the
 * smoke and the wool. Its update hook runs pre_update_hook, the model's update, then
 * post_update_hook. */
struct ModelEffectNode : EffectNode {
    ModelEffectNode(char *model_path, char *joint_anm_path, char *material_anm_path);
    virtual ~ModelEffectNode();
    virtual void update_hook();
    virtual void render_hook(); /* the model's render */
    virtual void pre_update_hook()
    {
    }
    virtual void post_update_hook()
    {
    }
    void load_model(char *path);
    void attach_joint_anm(char *path);    /* plays it in MODEL_SLOT_JOINT */
    void attach_material_anm(char *path); /* plays it in MODEL_SLOT_MATERIAL */
    void free_model();
    bool has_anm_path(char *path); /* a non-empty path */

    ModelNode model;
    ModelAnmWrapper joint_anm;
    ModelAnmWrapper material_anm;
};
IOH_CHECK_OFFSET(ModelEffectNode, model, 0x14);
IOH_CHECK_OFFSET(ModelEffectNode, joint_anm, 0x30);
IOH_CHECK_OFFSET(ModelEffectNode, material_anm, 0x50);
IOH_CHECK_SIZE(ModelEffectNode, 0x70);

#endif
