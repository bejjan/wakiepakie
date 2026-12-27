#include "forecast.h"
#include "scan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void forecastUrl(char *out, unsigned size, float latitude, float longitude)
{
    snprintf(out, size,
             "http://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
             "&current=temperature_2m,apparent_temperature,weather_code,is_day,wind_speed_10m,precipitation"
             "&hourly=temperature_2m,apparent_temperature,weather_code,is_day,wind_speed_10m,precipitation_probability"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min,wind_speed_10m_max,"
             "precipitation_sum,precipitation_probability_max,apparent_temperature_max,snowfall_sum"
             "&timezone=Europe%%2FStockholm&forecast_days=%d",
             latitude, longitude, FORECAST_DAYS);
}

void placesUrl(char *out, unsigned size, const float (*places)[2], int count)
{
    unsigned n = snprintf(out, size, "http://api.open-meteo.com/v1/forecast?forecast_days=1");
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < count && n < size; i++)
            n += snprintf(out + n, size - n, "%s%.2f", i ? "," : k ? "&longitude=" : "&latitude=", places[i][k]);
    if (n < size)
        snprintf(out + n, size - n, "&current=temperature_2m,weather_code,is_day,wind_speed_10m");
}

namespace
{
// One of the answer's objects ("current", "hourly", "daily"): flat, so it ends at the next brace.
struct Section
{
    const char *from = nullptr, *to = nullptr;

    Section(const char *json, const char *name)
    {
        char key[24];
        snprintf(key, sizeof(key), "\"%s\":{", name);
        from = strstr(json, key);
        if (from)
        {
            from += strlen(key);
            to = strchr(from, '}');
        }
        if (!to)
            from = nullptr;
    }

    // Where a key's value starts, or nullptr.
    const char *value(const char *name) const
    {
        if (!from)
            return nullptr;
        char key[48];
        snprintf(key, sizeof(key), "\"%s\":", name);
        const char *at = strstr(from, key);
        return at && at < to ? at + strlen(key) : nullptr;
    }

    // The i-th element of an array, or nullptr past its end.
    const char *element(const char *name, int i) const
    {
        const char *p = value(name);
        if (!p || *p++ != '[')
            return nullptr;
        for (; i > 0; i--)
        {
            while (p < to && *p != ',' && *p != ']')
                p++;
            if (p >= to || *p++ == ']')
                return nullptr;
        }
        return *p == ']' ? nullptr : p;
    }
};

bool number(const char *at, float *out)
{
    if (!at)
        return false;
    char *end;
    float v = strtof(at, &end); // ("null" isn't one)
    if (end == at)
        return false;
    *out = v;
    return true;
}

float numberOr(const char *at, float otherwise)
{
    number(at, &otherwise);
    return otherwise;
}

uint8_t percent(const char *at)
{
    float v = numberOr(at, 0);
    return v <= 0 ? 0 : v >= 100 ? 100 : (uint8_t)(v + 0.5f);
}
} // namespace

bool parseForecast(const char *json, Forecast *out)
{
    Forecast &f = *out; // (too large for the stack)
    memset(&f, 0, sizeof(f));
    float code;

    Section now(json, "current");
    if (!number(now.value("temperature_2m"), &f.temperature) || !number(now.value("weather_code"), &code))
        return false;
    f.code = (int)code;
    f.feels = numberOr(now.value("apparent_temperature"), f.temperature);
    f.wind = numberOr(now.value("wind_speed_10m"), 0);
    f.rain = numberOr(now.value("precipitation"), 0);
    f.isDay = numberOr(now.value("is_day"), 1) != 0;

    Section hourly(json, "hourly");
    for (int i = 0; i < FORECAST_HOURS; i++)
    {
        Forecast::Hour &h = f.hour[i];
        const char *time = hourly.element("time", i); // "2026-12-22T21:00"
        int day, hour;
        if (!time || sscanf(time, "\"%*d-%*d-%dT%d:", &day, &hour) != 2 || day < 1 || day > 31 || hour < 0 || hour > 23 ||
            !number(hourly.element("temperature_2m", i), &h.temperature) ||
            !number(hourly.element("weather_code", i), &code))
            break;
        h.day = day, h.hour = hour;
        h.feels = numberOr(hourly.element("apparent_temperature", i), h.temperature);
        h.code = (int)code;
        h.isDay = numberOr(hourly.element("is_day", i), 1) != 0;
        h.wind = numberOr(hourly.element("wind_speed_10m", i), 0);
        h.rainChance = percent(hourly.element("precipitation_probability", i));
        f.hours++;
    }

    Section daily(json, "daily");
    for (int i = 0; i < FORECAST_DAYS; i++)
    {
        Forecast::Day &d = f.day[i];
        const char *date = daily.element("time", i); // "2026-12-22"
        int year, month, day;
        if (!date || sscanf(date, "\"%d-%d-%d", &year, &month, &day) != 3 || month < 1 || month > 12 || day < 1 ||
            day > 31 || !number(daily.element("temperature_2m_max", i), &d.high) ||
            !number(daily.element("temperature_2m_min", i), &d.low) ||
            !number(daily.element("weather_code", i), &code))
            break;
        d.year = year, d.month = month, d.day = day;
        d.code = (int)code;
        d.wind = numberOr(daily.element("wind_speed_10m_max", i), 0);
        d.rain = numberOr(daily.element("precipitation_sum", i), 0);
        d.rainChance = percent(daily.element("precipitation_probability_max", i));
        d.feels = numberOr(daily.element("apparent_temperature_max", i), d.high);
        d.snow = numberOr(daily.element("snowfall_sum", i), 0);
        f.days++;
    }
    return true;
}

int forecastHour(const Forecast &f, int day, int hour)
{
    for (int i = 0; i < f.hours; i++)
        if (f.hour[i].day == day && f.hour[i].hour == hour)
            return i;
    return -1;
}

bool forecastParts(const Forecast &f, int day, DayPart out[4])
{
    for (int p = 0; p < 4; p++)
    {
        int middle = forecastHour(f, day, p * 6 + 3);
        if (middle < 0)
            return false;
        DayPart &d = out[p];
        d = {f.hour[middle].temperature, 0, 0, f.hour[middle].isDay, 0};
        for (int i = 0; i < f.hours; i++)
        {
            const Forecast::Hour &h = f.hour[i];
            if (h.day != day || h.hour / 6 != p)
                continue;
            d.wind = h.wind > d.wind ? h.wind : d.wind;
            d.code = h.code > d.code ? h.code : d.code;
            d.rainChance = h.rainChance > d.rainChance ? h.rainChance : d.rainChance;
            d.isDay = d.isDay || (h.isDay && (p == 1 || p == 2));
        }
    }
    return true;
}

bool parsePlaces(const char *json, PlaceNow *out, int count)
{
    for (int i = 0; i < count; i++)
    {
        Section now(json, "current");
        float code;
        if (!number(now.value("temperature_2m"), &out[i].temperature) || !number(now.value("weather_code"), &code))
            return false;
        out[i].code = (int)code;
        out[i].wind = numberOr(now.value("wind_speed_10m"), 0);
        out[i].isDay = numberOr(now.value("is_day"), 1) != 0;
        json = now.to;
    }
    return true;
}
