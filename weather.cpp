#include "weather.h"

#include "app.h"
#include "forecast.h"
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
static const int FAILURES_IN_A_ROW = 4; // then the router is probably off: no more often than usual
static const int HOURS_NEEDED = 10; // for the weather screen

static bool haveData = false;
static Forecast forecast;              // the latest answer
static float forLatitude = 0, forLongitude = 0; // where it (or the latest attempt) is for
static uint32_t version = 0;           // counts the answers
static unsigned long fetchedAt = 0, attemptedAt = 0, waitingSince = 0;
static bool waiting = false, forced = false;
static bool attempted = false, lastWorked = false; // the latest attempt
static int failures = 0;                            // since one worked
static WeatherCond shownCond = COND_NONE;
static int shownTemp = 0;

static const float WINDY_KMH = 30;

// Degrees to look at without data, by forced condition.
static const int8_t SAMPLE[COND_COUNT] = {0, 18, 14, 9, 4, 8, -3, 16, 6};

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

// Another city was chosen since.
static bool cityChanged()
{
    return forLatitude != sunLatitude || forLongitude != sunLongitude;
}

// A real answer to show: for the chosen city, and not too old.
static bool fresh()
{
    return haveData && !cityChanged() && millis() - fetchedAt <= STALE_AFTER_MS;
}

bool weatherHasData()
{
    return devWeather > COND_NONE || fresh();
}

WeatherCond weatherCondition()
{
    if (devWeather >= 0)
        return (WeatherCond)devWeather;
    if (!weatherHasData())
        return COND_NONE;
    return condFor(forecast.code, forecast.wind);
}

// The four moods of the first Kompis face (Update 40), from the condition.
WeatherMood weatherMood()
{
    switch (weatherCondition())
    {
    case COND_SUNNY:
    case COND_PARTLY:
        return devWeather < 0 && !forecast.isDay ? WEATHER_NONE : WEATHER_SUN; // a clear night: the sparkles are the stars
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
    if (devWeather >= 0 && !fresh())
        return SAMPLE[devWeather % COND_COUNT];
    return (int)lroundf(forecast.temperature);
}

// ---- For the weather screen ---------------------------------------------------------------

static bool sampling()
{
    return devWeather > COND_NONE && !fresh();
}

bool weatherNow(WeatherNow *out)
{
    if (!weatherHasData())
        return false;
    out->cond = devWeather > COND_NONE ? (WeatherCond)devWeather : condFor(forecast.code, forecast.wind);
    out->temperature = weatherTemperature();
    if (sampling())
    {
        out->feels = out->temperature - 3;
        out->night = dayPhase(nowMinuteOfDay()) == PHASE_NIGHT;
        out->windMs = out->cond == COND_WIND ? 11 : 3;
        out->rainMm = out->cond == COND_RAIN || out->cond == COND_THUNDER ? 1.2f : 0;
        return true;
    }
    out->feels = (int)lroundf(forecast.feels);
    out->night = !forecast.isDay;
    out->windMs = (int)lroundf(forecast.wind / 3.6f);
    out->rainMm = forecast.rain;
    return true;
}

int weatherHours(WeatherHour *out, int max)
{
    int count = 0, now = nowMinuteOfDay() / 60;
    if (sampling())
    {
        // Every condition in turn, three hours of each.
        for (; count < max && count < FORECAST_HOURS; count++)
        {
            WeatherHour &h = out[count];
            h.cond = (WeatherCond)(COND_SUNNY + (devWeather - COND_SUNNY + count / 3) % (COND_COUNT - COND_SUNNY));
            h.hour = (now + count) % 24;
            h.temperature = SAMPLE[h.cond];
            h.night = h.hour < 7 || h.hour >= 20;
            h.rainChance = h.cond == COND_RAIN || h.cond == COND_SNOW || h.cond == COND_THUNDER ? 80 : 10;
        }
        return count;
    }
    if (!weatherHasData() || !forecast.hours)
        return 0;
    // The hours that have passed since the fetch (a few at most) are left out.
    int passed = (now - forecast.hour[0].hour + 24) % 24;
    for (int i = passed <= 4 ? passed : 0; i < forecast.hours && count < max; i++)
    {
        const Forecast::Hour &f = forecast.hour[i];
        out[count++] = {f.hour, (int8_t)lroundf(f.temperature), condFor(f.code, f.wind), !f.isDay, f.rainChance};
    }
    return count;
}

int weatherDays(WeatherDay *out, int max)
{
    int count = 0;
    display.rtc.getRtcData();
    int today = display.rtc.getDay();
    if (sampling())
    {
        for (; count < max && count < FORECAST_DAYS; count++)
        {
            WeatherDay &d = out[count];
            d.cond = (WeatherCond)(COND_SUNNY + (devWeather - COND_SUNNY + count) % (COND_COUNT - COND_SUNNY));
            d.weekday = (display.rtc.getWeekday() + count) % 7;
            d.high = SAMPLE[d.cond], d.low = d.high - 6;
            bool wet = d.cond == COND_RAIN || d.cond == COND_SNOW || d.cond == COND_THUNDER;
            d.rainChance = wet ? 80 : 10, d.rainMm = wet ? 4.5f : 0;
        }
        return count;
    }
    if (!weatherHasData())
        return 0;
    // Fetched before midnight: yesterday is left out.
    int first = forecast.days > 1 && forecast.day[0].day != today && forecast.day[1].day == today ? 1 : 0;
    for (int i = first; i < forecast.days && count < max; i++)
    {
        const Forecast::Day &f = forecast.day[i];
        out[count++] = {dayOfWeek(f.year, f.month, f.day), (int8_t)lroundf(f.high), (int8_t)lroundf(f.low),
                        condFor(f.code, f.wind), f.rainChance, f.rain};
    }
    return count;
}

WeatherStatus weatherStatus()
{
    if (!wifiHasCredentials())
        return WEATHER_NO_WIFI;
    if (waiting || forced || !attempted)
        return WEATHER_FETCHING;
    return lastWorked ? WEATHER_IDLE : WEATHER_FAILED;
}

uint32_t weatherVersion()
{
    return version;
}

void weatherFreshen(unsigned long maxAgeMs)
{
    if (!waiting && (!fresh() || millis() - fetchedAt > maxAgeMs))
        weatherRequest();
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

// The attempt is for the city chosen now. The old city's numbers go: they'd otherwise
// come back as this one's.
static void claimCity()
{
    if (cityChanged())
        haveData = false;
    forLatitude = sunLatitude, forLongitude = sunLongitude;
}

static bool fetch()
{
    claimCity(); // (it may have changed while Wi-Fi was joining)
    char url[600];
    forecastUrl(url, sizeof(url), sunLatitude, sunLongitude);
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
    json.trim();
    Forecast answer;
    if (!all || !json.endsWith("}") || !parseForecast(json.c_str(), &answer) || answer.hours < HOURS_NEEDED || !answer.days)
    {
        Serial.printf("Weather: couldn't read the answer (%u bytes)\n", (unsigned)json.length());
        return false;
    }
    forecast = answer;
    haveData = true;
    version++;
    fetchedAt = millis();
    Serial.printf("Weather: %.1f C, code %d, wind %.0f km/h%s; %d hours, %d days\n", forecast.temperature,
                  forecast.code, forecast.wind, forecast.isDay ? "" : ", dark", forecast.hours, forecast.days);
    return true;
}

// Time for the next attempt? Worked out from the last one each time, so the day's shorter
// wait applies as soon as the night is over.
static bool due()
{
    if (!attempted)
        return true;
    if (cityChanged())
        return screen != SCR_LOCATION; // once it's been picked
    bool night = dayPhase(nowMinuteOfDay()) == PHASE_NIGHT;
    unsigned long wait = lastWorked || failures >= FAILURES_IN_A_ROW ? (night ? NIGHT_FETCH_EVERY_MS : FETCH_EVERY_MS)
                                    : (night ? NIGHT_RETRY_AFTER_MS : RETRY_AFTER_MS);
    return millis() - attemptedAt >= wait;
}

void weatherTick()
{
    if (haveData && !fresh())
        haveData = false; // (millis() starts over after 49 days: it mustn't become new again)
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
            failures = lastWorked ? 0 : failures + 1;
            attemptedAt = millis();
        }
        else if ((wifiState() == WIFI_IDLE && millis() - waitingSince > 2000) ||
                 millis() - waitingSince > WIFI_WAIT_MS)
        {
            waiting = false;
            Serial.println("Weather: no Wi-Fi");
            failures++;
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
    claimCity();
    attempted = true;
    lastWorked = false;
    wifiConnect(false);
}

#else
// The simulator has no network: only the developer tools' conditions.
void weatherTick()
{
    (void)waitingSince;
    (void)attemptedAt;
}
#endif
