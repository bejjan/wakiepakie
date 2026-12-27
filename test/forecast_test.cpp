// Host test for reading the weather service's answer:
//   c++ -std=c++17 -iquote src test/forecast_test.cpp src/forecast.cpp -o build/forecast_test && build/forecast_test
// The answer is a real one (Stockholm, 22 December 2026), with the hours and days cut down.
#include "forecast.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>

static const char *const ANSWER =
    R"({"latitude":59.3289,"longitude":18.072357,"generationtime_ms":0.54,"utc_offset_seconds":3600,)"
    R"("timezone":"Europe/Stockholm","timezone_abbreviation":"GMT+1","elevation":18.0,)"
    R"("current_units":{"time":"iso8601","interval":"seconds","temperature_2m":"°C","apparent_temperature":"°C",)"
    R"("weather_code":"wmo code","is_day":"","wind_speed_10m":"km/h","precipitation":"mm"},)"
    R"("current":{"time":"2026-12-22T21:45","interval":900,"temperature_2m":4.0,"apparent_temperature":1.7,)"
    R"("weather_code":3,"is_day":0,"wind_speed_10m":4.3,"precipitation":0.00},)"
    R"("hourly_units":{"time":"iso8601","temperature_2m":"°C","weather_code":"wmo code","is_day":"",)"
    R"("wind_speed_10m":"km/h","precipitation_probability":"%"},)"
    R"("hourly":{"time":["2026-12-22T21:00","2026-12-22T22:00","2026-12-22T23:00","2026-12-23T00:00"],)"
    R"("temperature_2m":[4.0,4.0,-0.6,3.9],"apparent_temperature":[1.8,1.7,-6.2,null],"weather_code":[3,2,71,3],"is_day":[0,0,1,0],)"
    R"("wind_speed_10m":[4.7,4.3,31.0,5.4],"precipitation_probability":[0,1,85,null]},)"
    R"("daily_units":{"time":"iso8601","weather_code":"wmo code","temperature_2m_max":"°C",)"
    R"("temperature_2m_min":"°C","precipitation_sum":"mm","precipitation_probability_max":"%",)"
    R"("wind_speed_10m_max":"km/h"},)"
    R"("daily":{"time":["2026-12-22","2026-12-23"],"weather_code":[51,53],"temperature_2m_max":[4.3,5.2],)"
    R"("temperature_2m_min":[2.6,-3.0],"precipitation_sum":[0.30,2.80],"apparent_temperature_max":[2.1,null],"snowfall_sum":[0.00,1.40],"precipitation_probability_max":[10,29],)"
    R"("wind_speed_10m_max":[12.2,23.8]}})";

static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

static std::string without(std::string s, const char *what, const char *with = "")
{
    size_t at = s.find(what);
    assert(at != std::string::npos);
    return s.replace(at, strlen(what), with);
}

int main()
{
    Forecast f;
    assert(parseForecast(ANSWER, &f));
    assert(near(f.temperature, 4.0f) && near(f.feels, 1.7f) && near(f.wind, 4.3f) && f.code == 3 && !f.isDay);
    assert(f.hours == 4);
    assert(f.hour[0].hour == 21 && f.hour[0].day == 22 && f.hour[3].hour == 0 && f.hour[3].day == 23);
    assert(forecastHour(f, 22, 23) == 2 && forecastHour(f, 23, 0) == 3 && forecastHour(f, 23, 1) == -1);
    assert(near(f.hour[2].temperature, -0.6f) && f.hour[2].code == 71 && f.hour[2].isDay && f.hour[2].rainChance == 85);
    assert(near(f.hour[2].wind, 31.0f));
    assert(near(f.hour[2].feels, -6.2f) && near(f.hour[3].feels, 3.9f)); // null: the temperature
    assert(f.hour[3].rainChance == 0); // null
    assert(f.days == 2);
    assert(f.day[1].year == 2026 && f.day[1].month == 12 && f.day[1].day == 23);
    assert(near(f.day[1].high, 5.2f) && near(f.day[1].low, -3.0f) && f.day[1].code == 53);
    assert(near(f.day[1].rain, 2.8f) && f.day[1].rainChance == 29 && near(f.day[1].wind, 23.8f));
    assert(near(f.day[0].feels, 2.1f) && near(f.day[1].feels, 5.2f) && near(f.day[1].snow, 1.4f));

    // A day's four parts.
    {
        static Forecast d;
        d.hours = 30; // the last six are the next day's
        for (int i = 0; i < d.hours; i++)
            d.hour[i] = {(float)i, 0, (float)(i % 6), (uint8_t)(i < 24 ? 5 : 6), (uint8_t)(i % 24), 3, i >= 10 && i < 15, 10};
        d.hour[11].code = 61, d.hour[11].rainChance = 70, d.hour[12].code = 71, d.hour[25].code = 95;
        DayPart p[4];
        assert(forecastParts(d, 5, p));
        assert(near(p[0].temperature, 3) && near(p[1].temperature, 9) && near(p[2].temperature, 15) && near(p[3].temperature, 21));
        assert(p[0].code == 3 && p[1].code == 61 && p[2].code == 71 && p[3].code == 3);
        assert(p[0].rainChance == 10 && p[1].rainChance == 70 && p[2].rainChance == 10 && near(p[3].wind, 5));
        assert(!p[0].isDay && p[1].isDay && p[2].isDay && !p[3].isDay); // dark at 9 and 15, but not all along
        assert(!forecastParts(d, 6, p)); // not all of it is there
    }

    // Only the weather now: fine, with no hours or days.
    std::string s = ANSWER;
    assert(parseForecast(s.substr(0, s.find(",\"hourly_units\"")).c_str(), &f) && f.hours == 0 && f.days == 0);
    // A hole in the hours ends them there; the days are untouched.
    assert(parseForecast(without(s, "[4.0,4.0,-0.6,3.9]", "[4.0,null,-0.6,3.9]").c_str(), &f) && f.hours == 1 && f.days == 2);
    // A key missing in one section isn't picked up from the next.
    assert(parseForecast(without(s, "\"weather_code\":[3,2,71,3],").c_str(), &f) && f.hours == 0 && f.days == 2);

    // No temperature or code now, cut short, or something else entirely: refused.
    assert(!parseForecast(without(s, "\"temperature_2m\":4.0,").c_str(), &f));
    assert(!parseForecast(s.substr(0, s.find("\"precipitation\":0.00")).c_str(), &f));
    assert(!parseForecast("", &f) && !parseForecast("{\"error\":true,\"reason\":\"no\"}", &f));
    for (size_t n = 0; n < s.size(); n++) // cut anywhere: never reads outside it
        parseForecast(s.substr(0, n).c_str(), &f);

    char url[600];
    forecastUrl(url, sizeof(url), 59.33f, 18.07f);
    assert(strstr(url, "latitude=59.33&longitude=18.07") && strstr(url, "timezone=Europe%2FStockholm") &&
           strstr(url, "forecast_days=6") && strlen(url) < sizeof(url) - 1);

    // Several places in one answer (a real one, cut to three).
    const char *const PLACES =
        R"([{"latitude":59.3289,"current_units":{"temperature_2m":"°C","weather_code":"wmo code","is_day":""},)"
        R"("current":{"time":"2026-12-23T10:45","interval":900,"temperature_2m":3.2,"weather_code":3,"is_day":1,)"
        R"("wind_speed_10m":6.1}},{"latitude":57.714157,"location_id":1,"current_units":{"temperature_2m":"°C"},)"
        R"("current":{"time":"2026-12-23T10:45","interval":900,"temperature_2m":5.1,"weather_code":61,"is_day":1,)"
        R"("wind_speed_10m":18.0}},{"latitude":67.86,"location_id":6,"current_units":{"temperature_2m":"°C"},)"
        R"("current":{"time":"2026-12-23T10:45","interval":900,"temperature_2m":-7.1,"weather_code":2,"is_day":0,)"
        R"("wind_speed_10m":25.9}}])";
    PlaceNow p[4];
    assert(parsePlaces(PLACES, p, 3));
    assert(near(p[0].temperature, 3.2f) && p[0].code == 3 && p[0].isDay && near(p[0].wind, 6.1f));
    assert(near(p[1].temperature, 5.1f) && p[1].code == 61);
    assert(near(p[2].temperature, -7.1f) && !p[2].isDay && near(p[2].wind, 25.9f));
    assert(!parsePlaces(PLACES, p, 4)); // one is missing
    assert(!parsePlaces("", p, 1) && !parsePlaces("{\"error\":true}", p, 1));
    std::string places = PLACES;
    for (size_t n = 0; n < places.size(); n++)
        parsePlaces(places.substr(0, n).c_str(), p, 3);
    const float WHERE[][2] = {{59.33f, 18.07f}, {67.86f, 20.23f}};
    placesUrl(url, sizeof(url), WHERE, 2);
    assert(strstr(url, "&latitude=59.33,67.86&longitude=18.07,20.23&current=temperature_2m,"));
    char tiny[80];
    placesUrl(tiny, sizeof(tiny), WHERE, 2); // cut short, not written past
    assert(strlen(tiny) < sizeof(tiny));
    puts("forecast tests passed");
}
