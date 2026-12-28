/* sheep_head_hide.cpp: a render callback of the 3D test scene that hides the end of the sheep's
 * head. */
#include "game/minigames/sheep_head_hide.hpp"

#include <nnsys/g3d/util.h>
#include <nnsys/g3d/sbc.h>
#include <nnsys/g3d/binres/res_struct_accessor.h>

#include "common/types.h"

// --------------------
// DATA
// --------------------

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216cae8;

/* The model's node names (NNSG3dResName); the callback looks for the last two. */
static const char s_node_names[][16] = {"Head", "Head_End", "head_null"};

// --------------------
// FUNCTIONS
// --------------------

void sheep_head_hide(NNSG3dRS *render_state)
{
    int i;
    MtxFx43 matrix;

    for (i = 1; i < ARRAY_COUNT(s_node_names); i++) {
        /* model_node_index, written out */
        int result = NNS_G3dGetResDictIdxByName(&render_state->pRenderObj->resMdl->nodeInfo.dict,
                                                (const NNSG3dResName *)s_node_names[i]);
        if (result < 0)
            continue;
        if (result == NNS_G3dRSGetCurrentNodeDescID(render_state)) {
            NNS_G3dGetCurrentMtx(&matrix, NULL); /* the matrix is not used */
            render_state->pVisAnmResult->isVisible = FALSE;
        }
    }
}
