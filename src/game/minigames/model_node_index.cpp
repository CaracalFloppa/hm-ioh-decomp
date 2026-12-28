/* A render callback's node lookup, the index of the node `name` in the node dictionary of the
 * model being drawn (NNS_G3dGetNodeIdxByName on the render state's model). */
#include "game/minigames/model_node_index.hpp"

#include <nnsys/g3d/sbc.h>
#include <nnsys/g3d/binres/res_struct_accessor.h>

// --------------------
// FUNCTIONS
// --------------------

int model_node_index(NNSG3dRS *render_state, const char *name)
{
    return NNS_G3dGetResDictIdxByName(&render_state->pRenderObj->resMdl->nodeInfo.dict,
                                      (const NNSG3dResName *)name);
}
