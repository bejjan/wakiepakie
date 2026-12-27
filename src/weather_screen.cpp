// The weather screens (design Updates 52 and 53): the weather now, the next hours and the air
// inside (W1), the coming days (W3) and the air (W2). A tap on the temperature on the Kompis clock opens
// them, day or night. The numbers come from weather.cpp and indoor.cpp, the layout is in
// pixel_pages.cpp.

#include "screens.h"
#include "clothes.h"
#include "indoor.h"
#include "sun.h"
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

// ---- W1: in words, and what to wear ----------------------------------------------------------

static const int COLDER_BY = 3, WINDY_MS = 8, WARM_FROM = 20;
static const int WEAR_HOURS = 6;    // the clothes are for now and this long
static const int RAIN_LIKELY = 50; // %

// "Snöar, känns kallare": the weather, and at most one thing about it.
static void weatherWords(const WeatherNow &now, char *out, size_t size)
{
    const char *more = now.feels <= now.temperature - COLDER_BY ? tr(S_WEATHER_COLDER)
                       : now.windMs >= WINDY_MS                 ? tr(S_WEATHER_WINDY)
                       : now.temperature >= WARM_FROM           ? tr(S_WEATHER_WARM)
                                                                : "";
    snprintf(out, size, "%s%s", tr(condName(now.sky, now.night)), more);
}

static bool isRain(WeatherCond c)
{
    return c == COND_RAIN || c == COND_THUNDER;
}

static void whatToWear(const WeatherNow &now, const WeatherHour *hours, int count, WeatherPage *p)
{
    static const Str NAMES[WEAR_COUNT] = {
        S_WEAR_HALSDUK, S_WEAR_JACKA,  S_WEAR_KANGOR, S_WEAR_KEPS,        S_WEAR_MOSSA,   S_WEAR_OVERALL, S_WEAR_REGNJACKA,
        S_WEAR_SHORTS,  S_WEAR_SKOR,   S_WEAR_SOLGLASOGON, S_WEAR_STOVLAR, S_WEAR_T_SHIRT, S_WEAR_TROJA,   S_WEAR_VANTAR};
    Outside o = {now.feels, now.cond == COND_SNOW, isRain(now.cond), now.cond == COND_SUNNY && !now.night};
    for (int i = 0; i < count && i <= WEAR_HOURS; i++)
    {
        const WeatherHour &h = hours[i];
        o.coldest = min(o.coldest, (int)h.feels);
        if (h.rainChance >= RAIN_LIKELY)
            (h.cond == COND_SNOW ? o.snow : o.rain) = true;
    }
    PxWear wear[CLOTHES_MAX];
    p->clothes = clothesFor(o, wear);
    for (int i = 0; i < p->clothes; i++)
        p->wear[i].what = wear[i], p->wear[i].name = tr(NAMES[wear[i]]);
}

void drawWeatherPage(bool full)
{
    if (!pxBegin(true, -1, true))
        return;
    WeatherPage p = {};
    WeatherNow now;
    WeatherHour hours[10];
    char words[64];
    p.city = CITIES[cityIndex].name;
    p.data = weatherNow(&now) && weatherHours(hours, 10) == 10;
    noteShown();
    if (p.data)
    {
        putDegrees(p.temperature, sizeof(p.temperature), now.temperature);
        weatherWords(now, words, sizeof(words));
        p.words = words;
        whatToWear(now, hours, 10, &p);
        p.outside.count = 3;
        for (int i = 0; i < 3; i++) // every third hour
        {
            const WeatherHour &h = hours[(i + 1) * 3];
            PxReading &r = p.outside.cells[i];
            static char label[3][4];
            snprintf(label[i], sizeof(label[i]), "%02d", h.hour % 100);
            r.label = label[i];
            r.icon = weatherIcon(h.cond, h.night);
            putDegrees(r.value, sizeof(r.value), h.temperature);
        }
    }
    else if (shownStatus == WEATHER_NO_WIFI)
    {
        p.messageIcon = p.outside.emptyIcon = IC_WIFIOFF, p.outside.empty = tr(S_WEATHER_NO_WIFI_SHORT);
        p.message[0] = tr(S_WEATHER_NO_WIFI_1), p.message[1] = tr(S_WEATHER_NO_WIFI_2);
    }
    else if (shownStatus == WEATHER_FAILED)
    {
        p.messageIcon = p.outside.emptyIcon = IC_CLOUDY, p.outside.empty = tr(S_WEATHER_FAILED_SHORT);
        p.message[0] = tr(S_WEATHER_FAILED_1), p.message[1] = tr(S_WEATHER_FAILED_2);
    }
    else
    {
        p.messageIcon = p.outside.emptyIcon = IC_TIMER, p.outside.empty = tr(S_WEATHER_FETCHING_SHORT);
        p.message[0] = tr(S_WEATHER_FETCHING_1), p.message[1] = tr(S_WEATHER_FETCHING_2);
    }
    // Nothing until it can be trusted (see drawAirPage()).
    IndoorAir air;
    p.inside.emptyIcon = IC_LEAF;
    p.inside.empty = tr(indoorRead(&air, INDOOR_AGE_MS) ? S_AIR_LEARNING : S_AIR_NO_ANSWER);
    pageWeather(p);
    pxShow(full);
}

// ---- W3: the coming days ---------------------------------------------------------------------

// A coming day or part of one: no rain next to a small chance of it.
static WeatherCond probable(WeatherCond c, int chance)
{
    bool wet = c == COND_RAIN || c == COND_SNOW || c == COND_THUNDER;
    return wet && chance < WET_FROM ? COND_CLOUDY : c;
}

void drawWeatherDaysPage(bool full)
{
    if (!pxBegin(true))
        return;
    WeatherDay days[6];
    int n = weatherDays(days, 6);
    noteShown();
    if (!n)
    {
        bool none = shownStatus == WEATHER_NO_WIFI, failed = shownStatus == WEATHER_FAILED;
        const char *lines[] = {tr(none ? S_WEATHER_OH_1 : failed ? S_WEATHER_HMM_1 : S_WEATHER_SOON_1),
                               tr(none ? S_WEATHER_OH_2 : failed ? S_WEATHER_HMM_2 : S_WEATHER_SOON_2)};
        // Without a saved network there's nothing to try.
        pageNoDays(none ? HEAD_MOA_SURPRISED : failed ? HEAD_DAD_THINKING : HEAD_MOA_THINKING,
                   tr(none ? S_WEATHER_OH : failed ? S_WEATHER_HMM : S_WEATHER_SOON), lines,
                   failed || (none && wifiHasCredentials()));
        pxShow(full);
        return;
    }
    PxDay rows[6];
    for (int i = 0; i < n; i++)
    {
        const WeatherDay &d = days[i];
        PxDay &r = rows[i];
        snprintf(r.name, sizeof(r.name), "%s", i ? weekdayShortName(d.weekday) : tr(S_WEATHER_TODAY));
        r.icon = weatherIcon(probable(d.cond, d.rainChance), false);
        snprintf(r.chance, sizeof(r.chance), "%d%%", d.rainChance);
        putDegrees(r.low, sizeof(r.low), d.low);
        putDegrees(r.high, sizeof(r.high), d.high);
    }
    pageDays(rows, n);
    pxShow(full);
}

// ---- W4: one of them -------------------------------------------------------------------------

static uint8_t pickedDay = 0; // of the month: the list moves on at midnight

static Str dayCondName(WeatherCond c)
{
    switch (c)
    {
    case COND_PARTLY: return S_WEATHER_DAY_PARTLY;
    case COND_CLOUDY: return S_WEATHER_CLOUDY;
    case COND_FOG: return S_WEATHER_DAY_FOG;
    case COND_RAIN: return S_WEATHER_DAY_RAIN;
    case COND_SNOW: return S_WEATHER_DAY_SNOW;
    case COND_THUNDER: return S_WEATHER_DAY_THUNDER;
    case COND_WIND: return S_WEATHER_DAY_WIND;
    default: return S_WEATHER_SUNNY;
    }
}

// "4 cm", and "<1 cm" for a little.
static void putAmount(char *out, size_t size, float amount, const char *unit)
{
    if (amount > 0 && amount < 0.5f)
        snprintf(out, size, "<1 %s", unit);
    else
        snprintf(out, size, "%d %s", (int)lroundf(amount), unit);
}

static void putTime(char *out, size_t size, bool known, int minute)
{
    if (known)
        snprintf(out, size, "%02d:%02d", minute / 60 % 24, minute % 60);
    else
        snprintf(out, size, "-"); // midnight sun, or a day without any
}

void drawWeatherDayPage(bool full)
{
    WeatherDay days[6];
    WeatherPart parts[4];
    int n = weatherDays(days, 6), i = 0;
    while (i < n && days[i].day != pickedDay)
        i++;
    if (i == n || !weatherParts(days[i], parts)) // it's over, or the forecast is too old
    {
        goTo(SCR_WEATHER_DAYS);
        return;
    }
    const WeatherDay &d = days[i];
    WeatherCond cond = probable(d.cond, d.rainChance);
    if (!pxBegin(true, cond))
        return;
    noteShown();
    DayPage p = {};
    char title[24], date[16];
    snprintf(title, sizeof(title), "%s", i ? weekdayName(d.weekday) : tr(S_WEATHER_TODAY));
    if (title[0] >= 'a' && title[0] <= 'z')
        title[0] -= 'a' - 'A';
    snprintf(date, sizeof(date), "%d %s", d.day, monthShortName(d.month));
    p.title = title, p.date = date;
    putDegrees(p.temperature, sizeof(p.temperature), d.high);
    snprintf(p.lines[0], sizeof(p.lines[0]), "%s", tr(dayCondName(cond)));
    snprintf(p.lines[1], sizeof(p.lines[1]), tr(S_WEATHER_LOWEST), d.low);
    snprintf(p.lines[2], sizeof(p.lines[2]), tr(S_WEATHER_WIND_MS), d.windMs);
    p.over = i ? 0 : nowMinuteOfDay() / 360;
    for (int k = 0; k < 4; k++)
    {
        p.parts[k].icon = weatherIcon(probable(parts[k].cond, parts[k].rainChance), parts[k].night);
        putDegrees(p.parts[k].temperature, sizeof(p.parts[k].temperature), parts[k].temperature);
        snprintf(p.parts[k].chance, sizeof(p.parts[k].chance), "%d%%", parts[k].rainChance);
    }
    bool snow = d.cond == COND_SNOW || d.snowCm >= 0.5f;
    SunTimes sun = sunTimes(d.year, d.month, d.day, sunLatitude, sunLongitude);
    const PxReading FACTS[4] = {{tr(S_WEATHER_FEELS), IC_THERMO, ""},
                                {tr(snow ? S_WEATHER_SNOW_FACT : S_WEATHER_RAIN_FACT), snow ? IC_SNOW : IC_DROP, ""},
                                {tr(S_WEATHER_SUNRISE), IC_SUNRISE, ""},
                                {tr(S_WEATHER_SUNSET), IC_SUNSET, ""}};
    memcpy(p.facts, FACTS, sizeof(FACTS));
    putDegrees(p.facts[0].value, sizeof(p.facts[0].value), d.feels);
    putAmount(p.facts[1].value, sizeof(p.facts[1].value), snow ? d.snowCm : d.rainMm, snow ? "cm" : "mm");
    putTime(p.facts[2].value, sizeof(p.facts[2].value), sun.hasRise, sun.riseMinute);
    putTime(p.facts[3].value, sizeof(p.facts[3].value), sun.hasSet, sun.setMinute);
    pageDay(p);
    pxShow(full);
}

// ---- W2: the air inside ----------------------------------------------------------------------

static int explained = -1; // which value's popup is up; -1: none
static bool openingPopup = false;

void drawAirPage(bool full)
{
    if (!pxBegin(true))
        return;
    // Dashes until they can be trusted (Update 70). The clock warms its own sensor: about 31 C in
    // a normal room, which makes the humidity too low as well. How good the air is needs limits
    // from a longer recording (airlog.cpp).
    PxReading v[3] = {{tr(S_AIR_TEMP), IC_THERMO, "-"}, {tr(S_AIR_HUMIDITY), IC_DROP, "-"}, {tr(S_AIR_PRESSURE), IC_GAUGE, "-"}};
    IndoorAir air;
    bool works = indoorRead(&air, INDOOR_AGE_MS);
    if (works)
        snprintf(v[2].value, sizeof(v[2].value), "%d", (int)lroundf(air.pressure));
    const char *lines[] = {tr(works ? S_AIR_LEARNING_1 : S_AIR_HMM_1), tr(works ? S_AIR_LEARNING_2 : S_AIR_HMM_2)};
    pageAir(works ? HEAD_MOA_THINKING : HEAD_DAD_THINKING, tr(works ? S_AIR_LEARNING : S_WEATHER_HMM), lines, v);
    if (explained >= 0)
    {
        clearTargets(); // the page's own are under it
        pxPlain = true; // black and white, so that it's sharp without a full refresh (its button is gray)
        popupAir(explained, v[explained].value, explained == 2 && works ? air.pressure : NAN);
        pxPlain = false;
        if (openingPopup)
            pxQuick(); // no flash; closing it brings the page's grays back
    }
    pxShow(full);
}

void openWeather()
{
    rememberWayBack();
    weatherFreshen(NEW_ENOUGH_MS); // first, so the screen says so if there's nothing to show yet
    goTo(SCR_WEATHER);
}

void weatherTarget(uint8_t id)
{
    if (id >= T_AIR_0 && id <= T_AIR_2)
    {
        explained = id - T_AIR_0;
        openingPopup = true;
        drawScreen(false);
        openingPopup = false;
    }
    else if (id == T_AIR_OKAY || id == T_AIR_OUTSIDE)
    {
        explained = -1;
        drawScreen(false);
    }
    else if (id == T_BACK)
        goTo(screen == SCR_WEATHER ? wayBack() : screen == SCR_WEATHER_DAY ? SCR_WEATHER_DAYS : SCR_WEATHER);
    else if (id == T_WEATHER_OUTSIDE)
        goTo(SCR_WEATHER_DAYS);
    else if (id >= T_FORECAST_0 && id <= T_FORECAST_5)
    {
        WeatherDay days[6];
        int i = id - T_FORECAST_0;
        if (i >= weatherDays(days, 6))
            return;
        pickedDay = days[i].day;
        goTo(SCR_WEATHER_DAY);
    }
    else if (id == T_WEATHER_INSIDE)
    {
        explained = -1;
        goTo(SCR_AIR);
    }
    else if (id == T_WEATHER_AGAIN)
    {
        weatherRequest();
        drawScreen(true); // says it's on its way; weatherScreenTick() shows how it went
    }
}

void weatherScreenTick()
{
    if ((screen != SCR_WEATHER && screen != SCR_WEATHER_DAYS && screen != SCR_WEATHER_DAY) || showActive())
        return;
    // With data on the screen, a fetch in the background (or its failure) doesn't show.
    bool data = weatherHasData();
    if (data != shownData || weatherVersion() != shownVersion || (!data && weatherStatus() != shownStatus) ||
        nowMinuteOfDay() / 60 != shownHour)
        drawScreen(true); // in its grays
}
