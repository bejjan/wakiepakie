// The weather, for the Kompis face's moods (design Update 40).
//
// Fetched from Open-Meteo (no key, no account) for the chosen city: the
// current temperature and weather code, while Kompis is the clock face, over the
// saved Wi-Fi: every 30 minutes, every two hours at night, and as soon as Wi-Fi
// joins if the last attempt got nothing. Only the city's coordinates are sent.
// Without Wi-Fi, or with no answer for three hours, there's no weather and
// Kompis looks as before.
#pragma once

#include <stdint.h>

enum WeatherMood : uint8_t
{
    WEATHER_NONE, // no data (or a clear night sky): plain Kompis
    WEATHER_SUN,
    WEATHER_CLOUDS,
    WEATHER_RAIN,
    WEATHER_SNOW,
};

// The weather in more detail, for Kompis v2's scenery (design Update 49).
enum WeatherCond : uint8_t
{
    COND_NONE, // no data
    COND_SUNNY,
    COND_PARTLY,
    COND_CLOUDY,
    COND_FOG,
    COND_RAIN,
    COND_SNOW,
    COND_THUNDER,
    COND_WIND, // dry and windy (10 m wind of 30 km/h or more)
    COND_COUNT
};

void weatherTick(); // from loop()

// The condition now (forced by devWeather if set), and whether there's a temperature.
WeatherCond weatherCondition();
bool weatherHasData();

// The mood to show now, and the temperature in whole degrees (valid unless NONE).
WeatherMood weatherMood();
int weatherTemperature();

// Set when the mood or the temperature has changed since the last call.
bool weatherTakeChange();

// Developer tools: force a condition (a WeatherCond, -1 = the real weather). Not saved.
extern int8_t devWeather;
// Fetch now (serial and developer tools), if there's Wi-Fi.
void weatherRequest();

// The mood's sky over the whole screen (skies.cpp); nothing for WEATHER_NONE.
void drawWeatherSky(WeatherMood m);
