/* looping_effect_node.hpp: the classes of src/game/minigames/looping_effect_node.cpp. */
#ifndef IOH_LOOPING_EFFECT_NODE_HPP
#define IOH_LOOPING_EFFECT_NODE_HPP

#include "common/types.h"

#include "game/minigames/model_effect_node.hpp"

/* An effect's model and the animations it plays (MODEL_SLOT_JOINT, MODEL_SLOT_MATERIAL): an effect
 * node's constructor arguments. */
struct EffectModelFiles {
    char *model;
    char *joint_anm;
    char *material_anm;
};

/* LoopingEffectNode: a ModelEffectNode whose animations loop, the base of the petting minigame's
 * effects. */
struct LoopingEffectNode : ModelEffectNode {
    LoopingEffectNode(char *model_path, char *joint_anm_path, char *material_anm_path);
    virtual ~LoopingEffectNode();
    void set_position(const VecFx32 *pos); /* the model's */
    void set_scale(s32 scale);             /* the model's, on every axis */
};
IOH_CHECK_SIZE(LoopingEffectNode, 0x70);

/* OnpuNode's colors (onpu_models); the petting uses pink alone. */
enum OnpuColor {
    ONPU_GREEN,
    ONPU_PINK,
    ONPU_BLUE,
    ONPU_ORANGE,
    ONPU_PURPLE,
    ONPU_YELLOW,
};

/* OnpuNode: a musical note (ONPU). */
struct OnpuNode : LoopingEffectNode {
    OnpuNode(int color); /* an OnpuColor */
    virtual ~OnpuNode();
    static void *operator new(size_t size);
};

/* HeartNode: the animated heart. */
struct HeartNode : LoopingEffectNode {
    HeartNode();
    virtual ~HeartNode();
    static void *operator new(size_t size);
};

/* KirakiraNode: the sparkle (KIRAKIRA). */
struct KirakiraNode : LoopingEffectNode {
    KirakiraNode();
    virtual ~KirakiraNode();
    static void *operator new(size_t size);
};

#endif
