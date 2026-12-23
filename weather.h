// The weather, for the Kompis face's moods (design Update 40).
//
// Fetched from Open-Meteo (no key, no account) for the chosen city: the weather
// now, by hour and by day (forecast.cpp reads the answer), while Kompis is the clock face, over the
// saved Wi-Fi: every 30 minutes, every two hours at night, and as soon as Wi-Fi
// joins if the last attempt got nothing or another city is chosen. Only the city's coordinates are sent.
// The page where the city is chosen shows the weather in all of them, fetched when it opens.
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

// ---- For the weather screen (weather_screen.cpp) -------------------------------------
// Temperatures in whole degrees. "rain" is any precipitation, snow included.

struct WeatherNow
{
    WeatherCond cond;
    WeatherCond sky; // the same, but never COND_WIND
    bool night; // the sun is down
    int temperature, feels;
    int windMs;
    float rainMm;
};
struct WeatherHour
{
    uint8_t hour;
    int8_t temperature, feels;
    WeatherCond cond;
    bool night;
    uint8_t rainChance; // %
};
struct WeatherDay
{
    uint8_t weekday; // 0 = Sunday
    int8_t high, low;
    WeatherCond cond;
    uint8_t rainChance; // %
    float rainMm;
    float snowCm;
    int8_t feels; // the highest
    uint8_t windMs;
    int16_t year;
    uint8_t month, day;
};
struct WeatherPart // six hours of a day: night, morning, day, evening
{
    int8_t temperature;
    WeatherCond cond;
    bool night;
    uint8_t rainChance; // %
};
bool weatherNow(WeatherNow *out);              // false without data
int weatherHours(WeatherHour *out, int max);   // from this hour, up to 24; returns how many
int weatherDays(WeatherDay *out, int max);     // from today, up to 6
bool weatherParts(const WeatherDay &day, WeatherPart out[4]);

enum WeatherStatus : uint8_t
{
    WEATHER_IDLE,     // the last attempt worked
    WEATHER_FETCHING, // on its way (a few seconds)
    WEATHER_NO_WIFI,  // no network saved, or it can't be reached
    WEATHER_FAILED,   // the service didn't answer
};
WeatherStatus weatherStatus();
uint32_t weatherVersion();                      // changes with every new answer
void weatherFreshen(unsigned long maxAgeMs);    // fetch, unless there's a newer answer than this

// The weather now in each city (CITIES[]). False without an answer from the last three hours.
struct CityWeather
{
    WeatherCond cond;
    bool night;
    int temperature;
};
bool weatherInCity(int city, CityWeather *out);
void weatherCitiesFreshen(unsigned long maxAgeMs); // fetch, unless there's a newer answer than this
uint32_t weatherCitiesVersion();                   // changes with every new answer

// Developer tools: force a condition (a WeatherCond, -1 = the real weather). Not saved.
extern int8_t devWeather;
// Fetch now (serial and developer tools), if there's Wi-Fi.
void weatherRequest();

// The mood's sky over the whole screen (skies.cpp); nothing for WEATHER_NONE.
void drawWeatherSky(WeatherMood m);
