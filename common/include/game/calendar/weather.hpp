/* weather.hpp: the weathers, and the rolls that make the days' forecast. */
#ifndef IOH_WEATHER_HPP
#define IOH_WEATHER_HPP

/* The weathers, weather_get's result, by the US game's names (the forecast's lines: sunny, cloudy,
 * drizzle, rain, snow, typhoon, blizzard; the guides' Clear for the second sunny). The developers'
 * names, in MiniMap.cpp's debug name table, are their aliases: VERY_FINE, FINE, CLOUDY, RAIN,
 * LIGHT_RAIN, SNOW, TYPHOON, HEAVY_SNOW. */
enum Weather {
    WEATHER_SUNNY = 0,
    WEATHER_CLEAR = 1,
    WEATHER_CLOUDY = 2,
    WEATHER_RAIN = 3,
    WEATHER_DRIZZLE = 4,
    WEATHER_SNOW = 5,
    WEATHER_TYPHOON = 6,
    WEATHER_BLIZZARD = 7,
    WEATHER_COUNT = 8,
};

union GameDate;
void weather_forecast_shift_day(void);
int weather_get(int day);
int weather_roll(GameDate *date);
int weather_sun_points(void);
int weather_water_points(void);

#endif
