/* kemuri_node.hpp: the class of src/game/minigames/kemuri_node.cpp. */
#ifndef IOH_KEMURI_NODE_HPP
#define IOH_KEMURI_NODE_HPP

#include "common/types.h"

#include "game/minigames/model_effect_node.hpp"

/* KemuriNode: the puff of smoke (KEMURI) at the running sheep's feet. Its animations play once;
 * when they end it rewinds them and hides itself until the sheep shows it again. */
struct KemuriNode : ModelEffectNode {
    KemuriNode();
    virtual ~KemuriNode();
    static void *operator new(size_t size);
    void set_position(const VecFx32 *pos); /* the model's */
    virtual void pre_update_hook();        /* empty */
    virtual void post_update_hook();       /* hides it once the smoke ends */
};
IOH_CHECK_SIZE(KemuriNode, 0x70);

#endif
