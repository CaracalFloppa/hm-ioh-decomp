/* Test3DSheepWool.hpp: the shorn-wool burst of the sheep test scene.
 *
 * The constructor loads rom/mdls/HITUJI_wool.nsbmd and makes 32 copies of the model instance, each
 * starting half a unit up, fully opaque, with a random upward speed and a random horizontal drift;
 * update moves them under gravity while their alpha fades out, render submits them.
 * */
#ifndef IOH_TEST3DSHEEPWOOL_HPP
#define IOH_TEST3DSHEEPWOOL_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/render/model.hpp"

struct Test3DSheepWool : ObjectNode {
    Test3DSheepWool();
    virtual ~Test3DSheepWool();
    virtual bool update(); /* 0 once every piece has faded out */
    virtual void render();

    ModelInstance *model;      /* model_load_file: the template, freed by the dtor */
    ModelInstance *pieces[32]; /* copies of `model` */
    VecFx32 velocity[32];      /* y = rand(2..6) * 0.2 in fx32; gravity pulls it down */
    VecFx32 drift[32];         /* half the sin/cos of a random angle, y = 0 */
    VecFx32 gravity;           /* 0.04 a frame */
    s32 alpha[32];             /* fx32: MODEL_ALPHA_OPAQUE, less 0.5 a frame */
    u8 drawn[32];              /* render: ModelList::push_if_visible's result per piece */
};

IOH_CHECK_OFFSET(Test3DSheepWool, model, 0x14);
IOH_CHECK_OFFSET(Test3DSheepWool, pieces, 0x18);
IOH_CHECK_OFFSET(Test3DSheepWool, velocity, 0x98);
IOH_CHECK_OFFSET(Test3DSheepWool, drift, 0x218);
IOH_CHECK_OFFSET(Test3DSheepWool, gravity, 0x398);
IOH_CHECK_OFFSET(Test3DSheepWool, alpha, 0x3A4);
IOH_CHECK_OFFSET(Test3DSheepWool, drawn, 0x424);
IOH_CHECK_SIZE(Test3DSheepWool, 0x444);

/* 1; no code reads it. */
extern const int test3d_sheep_wool_unk_0216c9f0;

#endif /* IOH_TEST3DSHEEPWOOL_HPP */
