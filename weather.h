// The weather, for the Kompis face's moods (design Update 40).
//
// Fetched from Open-Meteo (no key, no account) for the chosen city: the
// current temperature and weather code, every 30 minutes while Kompis is the
// clock face and it isn't night, over the saved Wi-Fi. Only the city's
// coordinates are sent. Without Wi-Fi, or with no answer for three hours,
// there's no weather and Kompis looks as before.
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

void weatherTick(); // from loop()

// The mood to show now, and the temperature in whole degrees (valid unless NONE).
WeatherMood weatherMood();
int weatherTemperature();

// Set when the mood or the temperature has changed since the last call.
bool weatherTakeChange();

// Developer tools: force a mood (-1 = the real weather). Not saved.
extern int8_t devWeather;
// Fetch now (serial and developer tools), if there's Wi-Fi.
void weatherRequest();

// The mood's sky over the whole screen (skies.cpp); nothing for WEATHER_NONE.
void drawWeatherSky(WeatherMood m);
