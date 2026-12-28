/* EffectWeather.hpp: the falling rain or snow over the field: 10 drops, 4 in a drizzle, 7
 * snowflakes.
 *
 * FieldScene::cmd_calendar and FieldScene::cmd_map create it in rain, drizzle and snow, on the
 * island's areas; a typhoon or a blizzard gets none. The pictures are rom/effect/weather.bin's. */
#ifndef IOH_EFFECTWEATHER_HPP
#define IOH_EFFECTWEATHER_HPP

#include "common/fx.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/sprite/cell.hpp"

struct SceneCamera;

/* One drop or snowflake; the last four fields are snow's. */
struct EffectWeatherElement {
    Cell *cell;
    VecFx32 pos;     /* on the screen */
    fx32 fall_speed; /* pixels a frame, 2.5 to 3.5 */
    u16 sway_angle;  /* sway_step further each frame */
    u16 sway_step;
    fx32 sway_width; /* the most it moves sideways in a frame, 0.5 to 1 pixel */
};

struct EffectWeather : ObjectNode {
    EffectWeather(SceneCamera *view, int type);
    virtual ~EffectWeather();
    virtual bool update();
    void element_reset(int index, int x, int y);

    u8 *gfx;           /* rom/effect/weather.bin */
    s32 type;          /* a Weather: WEATHER_RAIN .. WEATHER_SNOW */
    SceneCamera *view; /* FieldScene::camera; never read */
    s32 count;         /* the elements in use */
    EffectWeatherElement elements[10];
};

IOH_CHECK_OFFSET(EffectWeatherElement, sway_angle, 0x14);
IOH_CHECK_SIZE(EffectWeatherElement, 0x1C);
IOH_CHECK_OFFSET(EffectWeather, gfx, 0x14);
IOH_CHECK_OFFSET(EffectWeather, count, 0x20);
IOH_CHECK_OFFSET(EffectWeather, elements, 0x24);
IOH_CHECK_SIZE(EffectWeather, 0x13C);

#endif /* IOH_EFFECTWEATHER_HPP */
