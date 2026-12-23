// The weather screens (design Updates 52 and 53): the weather now, the next hours and the air
// inside (W1), and the coming days (W3). A tap on the temperature on the Kompis clock opens
// them, day or night. The numbers come from weather.cpp and indoor.cpp, the layout is in
// pixel_pages.cpp.

#include "screens.h"
#include "indoor.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "weather.h"

static const unsigned long NEW_ENOUGH_MS = 15UL * 60 * 1000; // older than this: fetched again on opening
static const unsigned long INDOOR_AGE_MS = 5UL * 60 * 1000;
static const int WET_FROM = 30; // % chance: below it a coming day gets a cloud, not rain next to "4%"

// What's on the screen, to tell when it has to be redrawn.
static uint32_t shownVersion = 0;
static bool shownData = false;
static WeatherStatus shownStatus = WEATHER_IDLE;
static int shownHour = -1;

static Str condName(WeatherCond c, bool night)
{
    switch (c)
    {
    case COND_PARTLY: return S_WEATHER_PARTLY;
    case COND_CLOUDY: return S_WEATHER_CLOUDY;
    case COND_FOG: return S_WEATHER_FOG;
    case COND_RAIN: return S_WEATHER_RAIN;
    case COND_SNOW: return S_WEATHER_SNOW;
    case COND_THUNDER: return S_WEATHER_THUNDER;
    case COND_WIND: return S_WEATHER_WIND;
    default: return night ? S_WEATHER_CLEAR : S_WEATHER_SUNNY;
    }
}

PxIcon weatherIcon(WeatherCond c, bool night)
{
    switch (c)
    {
    case COND_PARTLY: return night ? IC_CLEARNIGHT : IC_PARTLY;
    case COND_CLOUDY: return IC_CLOUDY;
    case COND_FOG: return IC_FOG;
    case COND_RAIN: return IC_RAIN;
    case COND_SNOW: return IC_SNOW;
    case COND_THUNDER: return IC_THUNDER;
    case COND_WIND: return IC_WIND;
    default: return night ? IC_CLEARNIGHT : IC_SUNNY;
    }
}

static void putDegrees(char *out, size_t size, int t)
{
    snprintf(out, size, "%d°", t);
}

static void noteShown()
{
    shownData = weatherHasData();
    shownVersion = weatherVersion();
    shownStatus = weatherStatus();
    shownHour = nowMinuteOfDay() / 60;
}

static void insideReadings(PxReading *r)
{
    const PxIcon ICONS[] = {IC_THERMO, IC_DROP, IC_LEAF, IC_GAUGE};
    const Str LABELS[] = {S_AIR_TEMP_SHORT, S_AIR_HUMIDITY_SHORT, S_AIR_AIR_SHORT, S_AIR_PRESSURE_SHORT};
    for (int i = 0; i < 4; i++)
    {
        r[i].icon = ICONS[i], r[i].label = tr(LABELS[i]);
        // Dashes until they can be trusted (Update 70). The clock warms its own sensor: about 31 C
        // in a normal room, which makes the humidity too low as well. How good the air is needs a
        // learned baseline.
        strcpy(r[i].value, "-");
    }
    IndoorAir air;
    if (!indoorRead(&air, INDOOR_AGE_MS))
        return;
    snprintf(r[3].value, sizeof(r[3].value), "%d", (int)lroundf(air.pressure));
}

void drawWeatherPage(bool full)
{
    if (!pxBegin(true))
        return;
    WeatherPage p = {};
    WeatherNow now;
    WeatherHour hours[10];
    p.city = CITIES[cityIndex].name;
    p.data = weatherNow(&now) && weatherHours(hours, 10) == 10;
    noteShown();
    if (p.data)
    {
        putDegrees(p.temperature, sizeof(p.temperature), now.temperature);
        snprintf(p.lines[0], sizeof(p.lines[0]), "%s", tr(condName(now.cond, now.night)));
        snprintf(p.lines[1], sizeof(p.lines[1]), tr(S_WEATHER_FEELS), now.feels);
        snprintf(p.lines[2], sizeof(p.lines[2]), tr(S_WEATHER_WIND_MS), now.windMs);
        for (int i = 0; i < 4; i++) // now, and every third hour
        {
            const WeatherHour &h = hours[i * 3];
            if (i)
                snprintf(p.hours[i].label, sizeof(p.hours[i].label), "%02d", h.hour);
            else
                snprintf(p.hours[i].label, sizeof(p.hours[i].label), "%s", tr(S_WEATHER_NOW));
            p.hours[i].icon = weatherIcon(h.cond, h.night);
            putDegrees(p.hours[i].value, sizeof(p.hours[i].value), h.temperature);
        }
    }
    else if (shownStatus == WEATHER_NO_WIFI)
        p.messageIcon = IC_WIFIOFF, p.message[0] = tr(S_WEATHER_NO_WIFI_1), p.message[1] = tr(S_WEATHER_NO_WIFI_2);
    else if (shownStatus == WEATHER_FAILED)
        p.messageIcon = IC_CLOUDY, p.message[0] = tr(S_WEATHER_FAILED_1), p.message[1] = tr(S_WEATHER_FAILED_2);
    else
        p.messageIcon = IC_WIFI, p.message[0] = tr(S_WEATHER_FETCHING_1), p.message[1] = tr(S_WEATHER_FETCHING_2);
    insideReadings(p.inside);
    p.insideOpens = false; // W2 isn't built yet
    pageWeather(p);
    pxShow(full);
}

void drawWeatherDaysPage(bool full)
{
    if (!pxBegin(true))
        return;
    WeatherDay days[6];
    int n = weatherDays(days, 6);
    noteShown();
    PxDay rows[6];
    for (int i = 0; i < n; i++)
    {
        const WeatherDay &d = days[i];
        PxDay &r = rows[i];
        bool wet = d.cond == COND_RAIN || d.cond == COND_SNOW || d.cond == COND_THUNDER;
        snprintf(r.name, sizeof(r.name), "%s", i ? weekdayShortName(d.weekday) : tr(S_WEATHER_TODAY));
        r.icon = weatherIcon(wet && d.rainChance < WET_FROM ? COND_CLOUDY : d.cond, false);
        snprintf(r.chance, sizeof(r.chance), "%d%%", d.rainChance);
        putDegrees(r.low, sizeof(r.low), d.low);
        putDegrees(r.high, sizeof(r.high), d.high);
    }
    pageDays(rows, n);
    pxShow(full);
}

void openWeather()
{
    weatherFreshen(NEW_ENOUGH_MS); // first, so the screen says so if there's nothing to show yet
    goTo(SCR_WEATHER);
}

void weatherTarget(uint8_t id)
{
    if (id == T_BACK)
        goTo(screen == SCR_WEATHER_DAYS ? SCR_WEATHER : homeScreen());
    else if (id == T_WEATHER_OUTSIDE)
        goTo(SCR_WEATHER_DAYS);
}

void weatherScreenTick()
{
    if ((screen != SCR_WEATHER && screen != SCR_WEATHER_DAYS) || showActive())
        return;
    // With data on the screen, a fetch in the background (or its failure) doesn't show.
    bool data = weatherHasData();
    if (data != shownData || weatherVersion() != shownVersion || (!data && weatherStatus() != shownStatus) ||
        nowMinuteOfDay() / 60 != shownHour)
        drawScreen(true); // in its grays
}
