// Open-Meteo's answer, read into plain numbers. No Arduino dependencies, so it can be
// tested on the host (see test/).
#pragma once

#include <stdint.h>

const int FORECAST_HOURS = 24, FORECAST_DAYS = 6; // from this hour; today and five more

struct Forecast
{
    // Now.
    float temperature, feels, wind /* km/h */, rain /* mm */;
    int code; // WMO weather code
    bool isDay;

    // By hour, from the hour of the fetch.
    int hours;
    struct Hour
    {
        uint8_t hour; // local time
        float temperature, wind;
        int code;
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
        int code;
        uint8_t rainChance;
    } day[FORECAST_DAYS];
};

// The request's path and query, for http://api.open-meteo.com.
void forecastUrl(char *out, unsigned size, float latitude, float longitude);

// False if there's no temperature and weather code for now. Hours and days that can't be
// read end their list early; other missing numbers are 0 (feels: the temperature).
bool parseForecast(const char *json, Forecast *out);
