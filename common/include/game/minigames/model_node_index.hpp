/* model_node_index.hpp: a model node's index by its name, for a render callback. */
#ifndef IOH_MODEL_NODE_INDEX_HPP
#define IOH_MODEL_NODE_INDEX_HPP

#include <nnsys/g3d/sbc.h>

/* The node index of `name` in the model the render state draws (NNS_G3dGetNodeIdxByName). */
int model_node_index(NNSG3dRS *render_state, const char *name);

#endif
