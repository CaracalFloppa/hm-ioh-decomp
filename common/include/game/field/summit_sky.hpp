/* The sky behind the mountaintop. */
#ifndef IOH_SUMMIT_SKY_HPP
#define IOH_SUMMIT_SKY_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/render/model.hpp"

struct FieldScene;

/* The sky's layers, by the time of day. The daytime fades the day's into the evening's, the
 * evening that into the night's, and the night that back into the day's; the morning changes
 * nothing. */
enum SummitSkyLayer { SKY_LAYER_DAY, SKY_LAYER_EVENING, SKY_LAYER_NIGHT, SKY_LAYER_COUNT };

/* The sky of MAP_MOUNTAINTOP_AREA: three models over one another, faded into each other through
 * their materials' alpha. */
struct SummitSky : ObjectNode {
    SummitSky(FieldScene *scene);
    virtual ~SummitSky();
    virtual bool update();
    virtual void render();
    bool load_layers(const char *path);
    void set_blend(int phase, float position); /* a DayPhase first */

    NNSG3dResFileHeader *resource; /* never loaded */
    s32 layer_count;               /* SKY_LAYER_COUNT */
    ModelInstance *layers[SKY_LAYER_COUNT];
    FieldScene *scene;
    s8 alpha[SKY_LAYER_COUNT];
};
IOH_CHECK_OFFSET(SummitSky, resource, 0x14);
IOH_CHECK_OFFSET(SummitSky, layer_count, 0x18);
IOH_CHECK_OFFSET(SummitSky, layers, 0x1C);
IOH_CHECK_OFFSET(SummitSky, scene, 0x28);
IOH_CHECK_OFFSET(SummitSky, alpha, 0x2C);
IOH_CHECK_SIZE(SummitSky, 0x30);

#endif
