// Open-Meteo's answer, read into plain numbers. No Arduino dependencies, so it can be
// tested on the host (see test/).
#pragma once

#include <stdint.h>

const int FORECAST_DAYS = 6, FORECAST_HOURS = FORECAST_DAYS * 24; // from midnight today

struct Forecast
{
    // Now.
    float temperature, feels, wind /* km/h */, rain /* mm */;
    int code; // WMO weather code
    bool isDay;

    // By hour, from midnight on the day of the fetch.
    int hours;
    struct Hour
    {
        float temperature, feels, wind;
        uint8_t day, hour; // local time
        uint8_t code;
        bool isDay;
        uint8_t rainChance; // %
    } hour[FORECAST_HOURS];

    // By day, from the day of the fetch.
    int days;
    struct Day
    {
        int16_t year;
        uint8_t month, day;
        float high, low, wind, rain;
        float feels; // the highest
        float snow;  // cm
        int code;
        uint8_t rainChance;
    } day[FORECAST_DAYS];
};

// The request's path and query, for http://api.open-meteo.com.
void forecastUrl(char *out, unsigned size, float latitude, float longitude);

// The weather now in several places, in one request: the page where the city is chosen.
struct PlaceNow
{
    float temperature, wind;
    int code;
    bool isDay;
};
void placesUrl(char *out, unsigned size, const float (*places)[2] /* latitude, longitude */, int count);
// The answer has them in the same order. False unless all of them are there.
bool parsePlaces(const char *json, PlaceNow *out, int count);

// False if there's no temperature and weather code for now. Hours and days that can't be
// read end their list early; other missing numbers are 0 (feels: the temperature).
bool parseForecast(const char *json, Forecast *out); // false: out is no good

// The hour on that day of the month, or -1.
int forecastHour(const Forecast &f, int day, int hour);

// A day in four parts of six hours: night, morning, day, evening.
struct DayPart
{
    float temperature; // in the middle
    float wind;        // the strongest
    int code;          // the worst: the highest, as the service does for a day
    bool isDay;        // morning and day: any light at all (in December it's dark at 15); else in the middle
    uint8_t rainChance; // the highest
};
bool forecastParts(const Forecast &f, int day, DayPart out[4]);
