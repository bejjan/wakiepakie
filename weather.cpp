#include "weather.h"

#include "app.h"
#include "screens.h"
#include "wifi.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int8_t devWeather = -1;

static const unsigned long FETCH_EVERY_MS = 30UL * 60 * 1000;
static const unsigned long RETRY_AFTER_MS = 5UL * 60 * 1000;   // after a failed attempt
// At night the scene still shows the weather, but it's fetched less often, for the battery:
// often enough that a reading never goes stale, with room for a retry or two.
static const unsigned long NIGHT_FETCH_EVERY_MS = 2UL * 60 * 60 * 1000;
static const unsigned long NIGHT_RETRY_AFTER_MS = 25UL * 60 * 1000;
static const unsigned long STALE_AFTER_MS = 3UL * 60 * 60 * 1000; // older data isn't shown
static const unsigned long WIFI_WAIT_MS = 40000;

static bool haveData = false, isDay = true;
static int code = -1;      // WMO weather code
static float temperature = 0, wind = 0; // wind in km/h
static unsigned long fetchedAt = 0, attemptedAt = 0, waitingSince = 0;
static bool waiting = false, forced = false;
static bool attempted = false, lastWorked = false; // the latest attempt
static WeatherCond shownCond = COND_NONE;
static int shownTemp = 0;

static const float WINDY_KMH = 30;

// WMO codes (Open-Meteo's weather_code) and the wind to a condition.
static WeatherCond condFor(int c, float windKmh)
{
    if (c < 0)
        return COND_NONE;
    if (c >= 95)
        return COND_THUNDER;
    if ((c >= 71 && c <= 77) || c == 85 || c == 86)
        return COND_SNOW;
    if (c >= 51)
        return COND_RAIN; // drizzle, rain, showers
    if (c == 45 || c == 48)
        return COND_FOG;
    if (windKmh >= WINDY_KMH)
        return COND_WIND;
    return c <= 1 ? COND_SUNNY : c == 2 ? COND_PARTLY : COND_CLOUDY;
}

bool weatherHasData()
{
    return devWeather > COND_NONE || (haveData && millis() - fetchedAt <= STALE_AFTER_MS);
}

WeatherCond weatherCondition()
{
    if (devWeather >= 0)
        return (WeatherCond)devWeather;
    if (!weatherHasData())
        return COND_NONE;
    return condFor(code, wind);
}

// The four moods of the first Kompis face (Update 40), from the condition.
WeatherMood weatherMood()
{
    switch (weatherCondition())
    {
    case COND_SUNNY:
    case COND_PARTLY:
        return devWeather < 0 && !isDay ? WEATHER_NONE : WEATHER_SUN; // a clear night: the sparkles are the stars
    case COND_CLOUDY:
    case COND_FOG:
    case COND_WIND: return WEATHER_CLOUDS;
    case COND_RAIN:
    case COND_THUNDER: return WEATHER_RAIN;
    case COND_SNOW: return WEATHER_SNOW;
    default: return WEATHER_NONE;
    }
}

int weatherTemperature()
{
    if (devWeather >= 0 && !haveData)
    {
        // Something to look at without data, by condition.
        static const int8_t SAMPLE[COND_COUNT] = {0, 18, 14, 9, 4, 8, -3, 16, 6};
        return SAMPLE[devWeather % COND_COUNT];
    }
    return (int)lroundf(temperature);
}

bool weatherTakeChange()
{
    WeatherCond c = weatherCondition();
    int t = weatherTemperature();
    if (c == shownCond && (c == COND_NONE || t == shownTemp))
        return false;
    shownCond = c;
    shownTemp = t;
    return true;
}

void weatherRequest()
{
    forced = true;
}

#if __has_include(<HTTPClient.h>)
#include "http_body.h"
#include <WiFiClient.h>

// The number after "key": in the "current" object of Open-Meteo's answer.
static bool readNumber(const String &json, const char *key, float *out)
{
    int cur = json.indexOf("\"current\":{");
    if (cur < 0)
        return false;
    String k = String("\"") + key + "\":";
    int at = json.indexOf(k, cur);
    if (at < 0)
        return false;
    const char *s = json.c_str() + at + k.length();
    char *end;
    float v = strtof(s, &end);
    if (end == s)
        return false;
    *out = v;
    return true;
}

static bool fetch()
{
    char url[200];
    snprintf(url, sizeof(url),
             "http://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
             "&current=temperature_2m,weather_code,is_day,wind_speed_10m",
             sunLatitude, sunLongitude);
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(8000);
    http.useHTTP10(true); // see http_body.h
    http.setUserAgent("wakiepakie/" FW_VERSION);
    if (!http.begin(client, url))
        return false;
    int status = http.GET();
    if (status != 200)
    {
        Serial.printf("Weather: HTTP %d\n", status);
        http.end();
        return false;
    }
    String json;
    bool all = httpBody(http, json);
    http.end();
    float t, c, d;
    if (!all || !readNumber(json, "temperature_2m", &t) || !readNumber(json, "weather_code", &c))
    {
        Serial.println("Weather: couldn't read the answer");
        return false;
    }
    isDay = !readNumber(json, "is_day", &d) || d != 0;
    float w;
    wind = readNumber(json, "wind_speed_10m", &w) ? w : 0;
    temperature = t;
    code = (int)c;
    haveData = true;
    fetchedAt = millis();
    Serial.printf("Weather: %.1f C, code %d, wind %.0f km/h%s\n", t, code, wind, isDay ? "" : ", dark");
    return true;
}

// Time for the next attempt? Worked out from the last one each time, so the day's shorter
// wait applies as soon as the night is over.
static bool due()
{
    if (!attempted)
        return true;
    bool night = dayPhase(nowMinuteOfDay()) == PHASE_NIGHT;
    unsigned long wait = lastWorked ? (night ? NIGHT_FETCH_EVERY_MS : FETCH_EVERY_MS)
                                    : (night ? NIGHT_RETRY_AFTER_MS : RETRY_AFTER_MS);
    return millis() - attemptedAt >= wait;
}

void weatherTick()
{
    // Wi-Fi has just joined (set up after first-time setup, or back after a wrong password or
    // an outage): with no reading from the last attempt, don't sit out the retry wait.
    static bool wasConnected = false;
    bool connected = wifiState() == WIFI_CONNECTED, joined = connected && !wasConnected;
    wasConnected = connected;

    if (waiting)
    {
        if (showActive())
            waiting = false;
        else if (wifiState() == WIFI_CONNECTED)
        {
            waiting = false;
            lastWorked = fetch(); // before the Wi-Fi module turns the radio off again (it waits for the time server)
            attemptedAt = millis();
        }
        else if ((wifiState() == WIFI_IDLE && millis() - waitingSince > 2000) ||
                 millis() - waitingSince > WIFI_WAIT_MS)
        {
            waiting = false;
            Serial.println("Weather: no Wi-Fi");
            attemptedAt = millis();
        }
        return;
    }
    if (showActive() || !wifiHasCredentials() || !setupDone)
        return;
    // Only when it's shown: Kompis is the face (day and night).
    if (!forced && (clockFace != FACE_KOMPIS || !(due() || (joined && !lastWorked))))
        return;
    forced = false;
    waiting = true;
    waitingSince = attemptedAt = millis();
    attempted = true;
    lastWorked = false;
    wifiConnect(false);
}

#else
// The simulator has no network: only the developer tools' moods.
void weatherTick()
{
    (void)isDay;
    (void)code;
    (void)fetchedAt;
    (void)attemptedAt;
    (void)attempted;
    (void)lastWorked;
    (void)waitingSince;
    (void)waiting;
    (void)forced;
}
#endif
