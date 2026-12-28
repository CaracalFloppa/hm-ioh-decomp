/* Test3DSheepWool.cpp: the shorn-wool burst of the sheep test scene. */
#include "game/minigames/Test3DSheepWool.hpp"

#include <nitro/fx/fx_trig.h>
#include <nitro/fx/fx_vec.h>
#include <nnsys/g3d/model.h>

#include "common/fx.hpp"
#include "common/heap.h"
#include "common/types.h"

#include "system/math/random.hpp"
#include "system/render/model.hpp"

// --------------------
// CONSTANTS
// --------------------

/* Unused: no code reads it. */
const int test3d_sheep_wool_unk_0216c9f0 = 1;

// --------------------
// FUNCTIONS
// --------------------

/* Load the wool model and make opaque copies half a unit up, then give each a
 * random upward speed (2..6 times 0.2) and a random horizontal drift. */
Test3DSheepWool::Test3DSheepWool()
{
    int i;
    int j;

    model = model_load_file("rom/mdls/HITUJI_wool.nsbmd");
    for (i = 0; i < ARRAY_COUNT(pieces); i++) {
        pieces[i] = new ("Test3DSheepWool.cpp(11)") ModelInstance;
        *pieces[i] = *model;
        {
            ModelInstance *piece = pieces[i];
            piece->position.x = 0;
            piece->position.y = FX32_CONST(0.5);
            piece->position.z = 0;
        }
        alpha[i] = FX32_CONST(MODEL_ALPHA_OPAQUE);
    }
    for (j = 0; j < ARRAY_COUNT(velocity); j++) {
        int angle = rand_range(0, 0xffff);
        unsigned int speed = rand_range(2, 6);

        velocity[j].x = 0;
        velocity[j].y = FX_F32_TO_FX32(0.2f * speed);
        velocity[j].z = 0;
        drift[j].x = FX_SinIdx(angle) >> 1;
        drift[j].y = 0;
        drift[j].z = FX_CosIdx(angle) >> 1;
        drawn[j] = 1;
    }
    gravity.x = 0;
    gravity.y = FX32_CONST(0.04);
    gravity.z = 0;
}

/* Free the template model and every copy made. */
Test3DSheepWool::~Test3DSheepWool()
{
    int i;

    model->free();
    delete[] model->buffer;
    delete model;
    for (i = 0; i < ARRAY_COUNT(pieces); i++) {
        if (pieces[i] == 0)
            break;
        pieces[i]->free();
        delete pieces[i];
    }
}

/* Move every piece by its drift and velocity, pull the velocity down by gravity and
 * fade the piece out; returns 0 once every piece is fully transparent. */
bool Test3DSheepWool::update()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(pieces); i++) {
        VEC_Add(&pieces[i]->position, &drift[i], &pieces[i]->position);
        VEC_Add(&pieces[i]->position, &velocity[i], &pieces[i]->position);
        VEC_Subtract(&velocity[i], &gravity, &velocity[i]);
        if (alpha[i] > 0)
            alpha[i] -= FX32_CONST(0.5);
        if (alpha[i] < 0)
            alpha[i] = 0;
        if (alpha[i] < FX32_CONST(15))
            NNS_G3dMdlSetMdlAlpha(pieces[i]->model_info, 0, alpha[i] >> FX32_SHIFT);
    }

    {
        u8 zeros = 0;

        for (i = 0; i < ARRAY_COUNT(alpha); i++) {
            if (alpha[i] != 0)
                break;
            zeros++;
        }
        if (zeros == ARRAY_COUNT(alpha))
            return false;
        return true;
    }
}

/* Submit every piece to the model list. */
void Test3DSheepWool::render()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(drawn); i++)
        drawn[i] = ModelList::instance()->push_if_visible(pieces[i]);
}
