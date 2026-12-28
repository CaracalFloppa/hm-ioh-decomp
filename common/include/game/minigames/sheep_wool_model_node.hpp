/* sheep_wool_model_node.hpp: the class of src/game/minigames/sheep_wool_model_node.cpp. */
#ifndef IOH_SHEEP_WOOL_MODEL_NODE_HPP
#define IOH_SHEEP_WOOL_MODEL_NODE_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/render/model.hpp"

/* SheepWoolModelNode: the sheep of the 3D test scene, rom/mdls/SHEEP_wool_model.nsbmd running
 * SHEEP_wool_run.nsbca, turned a quarter. update loops the animations and, on each tap
 * (TOUCH_PRESSED), sets the callback that hides the head (sheep_head_hide), 25 times at most. An
 * ObjectNode; its vblank is ObjectNode's. */
struct SheepWoolModelNode : ObjectNode {
    SheepWoolModelNode();
    virtual ~SheepWoolModelNode();
    virtual bool update(); /* returns 1 */
    virtual void render(); /* ModelList::push */

    ModelInstance *model; /* model_attach_anm_file */
};
IOH_CHECK_SIZE(SheepWoolModelNode, 0x18);

IOH_CHECK_OFFSET(SheepWoolModelNode, model, 0x14);

/* The wool model's node names WOOL_4..WOOL_25; no code reads them. */
extern const char sheep_wool_node_names[22][16];

#endif
