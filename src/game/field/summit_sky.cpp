/* The sky behind the mountaintop. */
#include "game/field/summit_sky.hpp"

#include <nnsys/g3d/model.h>
#include <nnsys/g3d/util.h>

#include "game/calendar/game_clock.hpp"
#include "game/calendar/weather.hpp"

#include "system/render/model.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SKY_ALPHA_MAX 31.0f

// --------------------
// DATA
// --------------------

/* A SummitSkyLayer each: the sky of a sunny or clear day, and that of all other weathers. */
static char *s_fine_layers[] = {
    "rom/maps/summit_area_sky_finea.nsbmd",
    "rom/maps/summit_area_sky_fineb.nsbmd",
    "rom/maps/summit_area_sky_finec.nsbmd",
};
static char *s_cloud_layers[] = {
    "rom/maps/summit_area_sky_clouda.nsbmd",
    "rom/maps/summit_area_sky_cloudb.nsbmd",
    "rom/maps/summit_area_sky_cloudc.nsbmd",
};

// --------------------
// FUNCTIONS
// --------------------

SummitSky::SummitSky(FieldScene *scene)
{
    GameDate date;
    int i;

    this->scene = scene;
    layer_count = 0;
    for (i = 0; i < ARRAY_COUNT(layers); i++) {
        layers[i] = 0;
        alpha[i] = 0;
    }
    game_date_get(&date);
    if ((unsigned int)weather_get(0) <= WEATHER_CLEAR)
        load_layers("rom/maps/summit_area_sky_fine.nsbmd");
    else
        load_layers("rom/maps/summit_area_sky_cloud.nsbmd");
}

SummitSky::~SummitSky()
{
    unsigned int i;

    if (resource != 0) {
        NNS_G3dResDefaultRelease(resource);
        delete resource;
    }
    for (i = 0; i < ARRAY_COUNT(layers); i++) {
        if (layers[i] == 0)
            break;
        layers[i]->free();
        delete[] layers[i]->buffer;
        delete layers[i];
    }
}

/* Let each layer's materials keep their own alpha and polygon ID. */
bool SummitSky::update()
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(layers); i++) {
        if (layers[i] == 0)
            break;
        NNS_G3dMdlUseMdlAlpha(layers[i]->model_info);
        NNS_G3dMdlUseMdlPolygonID(layers[i]->model_info);
    }
    return true;
}

void SummitSky::render()
{
    unsigned int i;

    for (i = 0; i < ARRAY_COUNT(layers); i++) {
        if (layers[i] == 0)
            return;
        ModelList::instance()->push(layers[i]);
    }
}

/* Load the three layers of the fine or the cloudy sky, by today's weather. `path` is not used. */
bool SummitSky::load_layers(const char *path)
{
    GameDate date;
    unsigned int variant;
    unsigned char i;

    resource = 0;
    layer_count = SKY_LAYER_COUNT;
    game_date_get(&date);
    variant = (unsigned int)weather_get(0);
    for (i = 0; i < layer_count; i++)
        layers[i] = variant <= WEATHER_CLEAR ? model_load_file(s_fine_layers[i])
                                             : model_load_file(s_cloud_layers[i]);
    return true;
}

/* Fade the sky of this part of the day into the next one's; in the morning nothing changes.
 * `position` runs from 0 to 1 as the next part nears. The layers have a polygon ID each, or they
 * would not show through one another. */
void SummitSky::set_blend(int phase, float position)
{
    NNS_G3dMdlSetMdlPolygonIDAll(layers[SKY_LAYER_DAY]->model_info, 1);
    NNS_G3dMdlSetMdlPolygonIDAll(layers[SKY_LAYER_EVENING]->model_info, 2);
    NNS_G3dMdlSetMdlPolygonIDAll(layers[SKY_LAYER_NIGHT]->model_info, 3);
    switch (phase) {
    case DAY_PHASE_MORNING:
        break;
    case DAY_PHASE_DAYTIME:
        alpha[SKY_LAYER_DAY] = (int)(SKY_ALPHA_MAX - SKY_ALPHA_MAX * position);
        alpha[SKY_LAYER_EVENING] = (int)(SKY_ALPHA_MAX * position);
        alpha[SKY_LAYER_NIGHT] = 0;
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_DAY]->model_info, alpha[SKY_LAYER_DAY]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_EVENING]->model_info, alpha[SKY_LAYER_EVENING]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_NIGHT]->model_info, alpha[SKY_LAYER_NIGHT]);
        break;
    case DAY_PHASE_EVENING:
        alpha[SKY_LAYER_DAY] = 0;
        alpha[SKY_LAYER_EVENING] = (int)(SKY_ALPHA_MAX - SKY_ALPHA_MAX * position);
        alpha[SKY_LAYER_NIGHT] = (int)(SKY_ALPHA_MAX * position);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_DAY]->model_info, alpha[SKY_LAYER_DAY]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_EVENING]->model_info, alpha[SKY_LAYER_EVENING]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_NIGHT]->model_info, alpha[SKY_LAYER_NIGHT]);
        break;
    case DAY_PHASE_NIGHT:
        alpha[SKY_LAYER_NIGHT] = (int)(SKY_ALPHA_MAX - SKY_ALPHA_MAX * position);
        alpha[SKY_LAYER_EVENING] = 0;
        alpha[SKY_LAYER_DAY] = (int)(SKY_ALPHA_MAX * position);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_DAY]->model_info, alpha[SKY_LAYER_DAY]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_EVENING]->model_info, alpha[SKY_LAYER_EVENING]);
        NNS_G3dMdlSetMdlAlphaAll(layers[SKY_LAYER_NIGHT]->model_info, alpha[SKY_LAYER_NIGHT]);
        break;
    }
}
