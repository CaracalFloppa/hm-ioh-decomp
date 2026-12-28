/* EffectWeather.cpp: the field's falling rain, drizzle or snow. */
#include "game/calendar/EffectWeather.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <stdio.h>

#include "common/heap.h"
#include "common/types.h"

#include "game/calendar/weather.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/math/random.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

// --------------------
// DATA
// --------------------

/* The sprite names, "<RAIN|SNOW>.<kind>", by weather and resource kind. */
static const char *weather_names[] = {"RAIN", "SNOW"};
static const char *weather_kinds[CELL_FILE_KIND_COUNT] = {
    /* CELL_FILE_TILES */ "NCBR",
    /* CELL_FILE_PALETTE */ "NCLR",
    /* CELL_FILE_CELLS */ "NCER",
    /* CELL_FILE_ANIMS */ "NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* The drops or snowflakes at random positions; rain plays the second animation. */
EffectWeather::EffectWeather(SceneCamera *view, int type) : type(type), view(view), count(10)
{
    int snow = this->type == WEATHER_SNOW;
    File file;
    u16 sequence;
    int i;
    int k;
    char names[4][32];

    file.open("rom/effect/weather.bin");
    gfx = new ("EffectWeather.cpp(32)") u8[file.length()];
    file.read(file.length(), gfx);
    file.close();
    XbbTable table(gfx);
    sequence = 0;
    switch (this->type) {
    case WEATHER_SNOW:
        count = 7;
        break;
    case WEATHER_DRIZZLE:
        count = 4;
        break;
    case WEATHER_RAIN:
        sequence = 1;
        break;
    }
    for (i = 0; i < count; i++) {
        for (k = 0; k < ARRAY_COUNT(names); k++)
            sprintf(names[k], "%s.%s", weather_names[snow], weather_kinds[k]);
        elements[i].cell = cell_create_data_animated(
            table.data_by_name(names[CELL_FILE_TILES]),
            table.data_by_name(names[CELL_FILE_PALETTE]),
            table.data_by_name(names[CELL_FILE_CELLS]), table.data_by_name(names[CELL_FILE_ANIMS]),
            names[CELL_FILE_TILES], names[CELL_FILE_PALETTE], names[CELL_FILE_CELLS],
            names[CELL_FILE_ANIMS], 0, 0);
        NNS_G2dSetCellAnimationSequence(
            elements[i].cell->cell_animation,
            NNS_G2dGetAnimSequenceByIdx(elements[i].cell->anim_bank, sequence));
        /* y is drawn before x, in a statement of its own, since a call's arguments have no fixed
         * order: the animals draw from the same random numbers, so another order moves them
         * elsewhere. y is FX_F32_TO_FX32 written out (it draws once for the sign and once for the
         * value), because it becomes an fx32 only in the call. */
        float y = rand_up_to(192) > 0 ? rand_up_to(192) * (1 << FX32_SHIFT) + 0.5f
                                      : rand_up_to(192) * (1 << FX32_SHIFT) - 0.5f;
        fx32 x = FX_F32_TO_FX32(rand_range(10, 296));
        element_reset(i, x, static_cast<fx32>(y));
        elements[i].cell->draw_flags_set(CELL_LIT);
    }
}

/* Deletes every element's animation and cell, then the pictures. */
EffectWeather::~EffectWeather()
{
    int i;

    /* BUG: Cell::release deletes cell_animation too, so each cell's animation is deleted twice:
     * harmless while the heap refuses a pointer it has no allocated chunk for, but a mod's
     * allocator that trusts its caller, or an allocation between the two deletes, gets a live block
     * freed. */
    for (i = 0; i < count; i++) {
        delete elements[i].cell->cell_animation;
        Cell::release(elements[i].cell, 1);
    }
    delete[] gfx;
}

/* The steps of rain and drizzle in a frame. */
static const VecFx32 weather_step_rain = {-FX32_CONST(3.5), FX32_CONST(11), 0};
static const VecFx32 weather_step_drizzle = {-FX32_CONST(2.5), FX32_CONST(11), 0};

/* Move every element (rain by its fixed step, snow down by its fall speed and sideways along the
 * sine of its angle) and start it again above the screen once it has left it at the bottom. */
bool EffectWeather::update()
{
    int i;

    for (i = 0; i < count; i++) {
        if (type == WEATHER_RAIN) {
            VEC_Add(&elements[i].pos, &weather_step_rain, &elements[i].pos);
        } else if (type == WEATHER_DRIZZLE) {
            VEC_Add(&elements[i].pos, &weather_step_drizzle, &elements[i].pos);
        } else {
            VecFx32 step = {0, 0, 0};

            step.x = FX_Mul(FX_SinIdx(elements[i].sway_angle), elements[i].sway_width);
            step.y = elements[i].fall_speed;
            elements[i].sway_angle += elements[i].sway_step;
            elements[i].sway_angle %= 0xffff;
            VEC_Add(&elements[i].pos, &step, &elements[i].pos);
        }
        if (elements[i].pos.y >= FX32_CONST(192))
            element_reset(i, FX_F32_TO_FX32(rand_range(10, 296)), -FX32_CONST(10));
        elements[i].cell->x = elements[i].pos.x;
        elements[i].cell->y = elements[i].pos.y;
        WidgetList::instance()->add(elements[i].cell);
    }
    return true;
}

/* Place element `index` at (x, y). Snow gets a new fall speed (2.5 to 3.5 pixels a frame) and
 * sway. */
void EffectWeather::element_reset(int index, int x, int y)
{
    elements[index].pos.x = x;
    elements[index].pos.y = y;
    if (type != WEATHER_SNOW)
        return;
    NNS_G2dRestartCellAnimation(elements[index].cell->cell_animation);
    elements[index].sway_angle = (unsigned short)rand_up_to(0xffff);
    elements[index].sway_step = (unsigned short)rand_range(500, 1000);
    elements[index].fall_speed = FX_F32_TO_FX32((float)rand_range(25, 35) / 10.0f);
    elements[index].sway_width = FX_F32_TO_FX32((float)rand_range(5, 10) / 10.0f);
}
