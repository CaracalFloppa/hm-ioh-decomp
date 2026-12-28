/* sheep_head_hide.hpp: a render callback that hides the end of the sheep's head. */
#ifndef IOH_SHEEP_HEAD_HIDE_HPP
#define IOH_SHEEP_HEAD_HIDE_HPP

#include <nnsys/g3d/sbc.h>

/* A render callback, run at each node of the model: at the head's end it hides the node. */
void sheep_head_hide(NNSG3dRS *render_state);

#endif
