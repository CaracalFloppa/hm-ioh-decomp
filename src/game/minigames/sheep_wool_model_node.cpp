/* sheep_wool_model_node.cpp: the sheep model of the 3D test scene.
 *
 * The class is in game/minigames/sheep_wool_model_node.hpp.
 */
#include "game/minigames/sheep_wool_model_node.hpp"

#include <nitro/fx/fx_mtx33.h>
#include <nnsys/g3d/kernel.h>

#include "game/minigames/sheep_head_hide.hpp"
#include "game/minigames/sheep_node.hpp"

#include "system/input/input.hpp"
#include "system/render/model.hpp"

// --------------------
// DATA
// --------------------

static int s_hide_count;

/* The wool model's node names; no code reads them. */
const char sheep_wool_node_names[][16] = {
    "WOOL_4",  "WOOL_5",  "WOOL_6",  "WOOL_7",  "WOOL_8",  "WOOL_9",  "WOOL_10", "WOOL_11",
    "WOOL_12", "WOOL_13", "WOOL_14", "WOOL_15", "WOOL_16", "WOOL_17", "WOOL_18", "WOOL_19",
    "WOOL_20", "WOOL_21", "WOOL_22", "WOOL_23", "WOOL_24", "WOOL_25"};

// --------------------
// FUNCTIONS
// --------------------

SheepWoolModelNode::SheepWoolModelNode()
{
    model =
        model_attach_anm_file("rom/mdls/SHEEP_wool_model.nsbmd", "rom/mdls/SHEEP_wool_run.nsbca");
    MTX_RotY33(&model->local_matrix, -FX32_ONE, 0);
    s_hide_count = 0;
}

SheepWoolModelNode::~SheepWoolModelNode()
{
}

/* Every animation steps four frames and loops; a tap sets the callback that hides the head's end
 * (SHEEP_WOOL_PIECES times at most). */
bool SheepWoolModelNode::update()
{
    unsigned int i;

    for (i = 0; i < model->anm_count; i++) {
        if (model->anm_slots[i] == 0)
            continue;
        model->anm_slots[i]->anm->frame += FX32_CONST(4);
        if (model->anm_slots[i]->anm->frame >= NNS_G3dAnmObjGetNumFrame(model->anm_slots[i]->anm))
            model->anm_slots[i]->anm->frame = 0;
    }
    if ((g_touch_flags & TOUCH_PRESSED) != 0 && s_hide_count < SHEEP_WOOL_PIECES) {
        NNS_G3dRenderObjSetCallBack(&model->render, sheep_head_hide, NULL, NNS_G3D_SBC_NODEDESC,
                                    NNS_G3D_SBC_CALLBACK_TIMING_B);
        s_hide_count++;
    }
    return true;
}

void SheepWoolModelNode::render()
{
    ModelList::instance()->push(model);
}
