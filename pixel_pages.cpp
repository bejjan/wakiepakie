#include "pixel_pages.h"

#include "alarms.h"
#include "text.h"
#include "app.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// ---- W1: the weather ---------------------------------------------------------------------

// "Ute" or "Inne": a button with its name and an arrow in a dark bar (light at night), and values
// under it. Under a finger it turns black and white, and the bar the other way round.
static void weatherBlock(int x, const char *name, uint8_t id, const PxBlock &b)
{
    const int Y = 130, W = 89, BAR = 14;
    PxFace f = pxButton(x, Y, W, 60, PX_LIGHT, id);
    uint8_t bar = f.pressed ? (pxNight ? 0 : 7) : pxNight ? 6 : 2, ink = bar > 3 ? 0 : 7;
    int y = f.pressed ? Y + 4 : Y + 1, in = f.pressed ? 2 : 1;
    pxBoxTop(x + in, y, W - 2 * in, BAR, bar);
    pxTextMid(PX_LABEL, name, x + 7, y + BAR / 2, ink, PX_LEFT);
    pxIcon(IC_FORWARD, x + W - 9, y + BAR / 2, ink);

    y = Y + f.d;
    if (!b.count)
    {
        pxIcon(b.emptyIcon, x + W / 2.0f, y + 32, f.ink);
        pxText(PX_LABEL, b.empty, x + W / 2.0f, y + 51, f.ink, PX_CENTER);
        return;
    }
    int n = b.count;
    if (id == T_WEATHER_OUTSIDE && n > 2) // -10° and colder: two hours, so the numbers don't run together
        for (const PxReading &r : b.cells)
            if (pxTextWidth(PX_LABEL, r.value) > 24)
                n = 2;
    for (int i = 0; i < n; i++)
    {
        const PxReading &r = b.cells[i];
        float cx = x + 1.5f + (W - 3) / (float)n * (i + 0.5f);
        pxText(PX_SMALL, r.label, cx, y + 23, f.ink, PX_CENTER);
        pxIcon(r.icon, cx, y + 34, f.ink);
        pxText(PX_LABEL, r.value, cx, y + 54, f.ink, PX_CENTER);
    }
}

// -10° and colder: with a short minus and a small ring.
static bool isCold(const char *t)
{
    return t[0] == '-' && isdigit((unsigned char)t[1]) && isdigit((unsigned char)t[2]);
}

static void bigDegrees(const char *t, int y, float cx)
{
    if (!isCold(t))
    {
        pxBigDigits(t, y, 2, cx);
        return;
    }
    char cold[16];
    snprintf(cold, sizeof(cold), "−%c%cº", t[1], t[2]);
    pxBigDigits(cold, y, 0, cx, 3);
}

void pageWeather(const WeatherPage &p)
{
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    pxTitle(PX_LABEL, p.city, 100, 20, PX_CENTER);
    if (!p.data)
    {
        PxFace f = pxPanel(10, 52, 180, 46);
        int w = pxTextWidth(PX_LABEL, p.message[0]), w2 = pxTextWidth(PX_LABEL, p.message[1]);
        int x = 10 + (180 - 16 - 8 - (w > w2 ? w : w2)) / 2;
        pxIcon(p.messageIcon, x + 8, 75, f.ink);
        for (int i = 0; i < 2; i++)
            pxText(PX_LABEL, p.message[i], x + 24, 73 + i * 14, f.ink);
    }
    else
    {
        bigDegrees(p.temperature, 21, 100);
        pxTitle(PX_LABEL, p.words, 100, 84, PX_CENTER);

        // What to wear, standing in a row, each with its name on a tag (at night the sky will do).
        for (int i = 0; i < p.clothes; i++)
        {
            float cx = 12 + 176.0f / p.clothes * (i + 0.5f);
            pxWear(p.wear[i].what, cx, 114);
            int w = pxTextWidth(PX_SMALL, p.wear[i].name) + 4, x = (int)floorf(cx - w / 2.0f + 0.5f);
            if (!pxNight)
                pxBox(x, 117, w, 9, 0, 1);
            pxText(PX_SMALL, p.wear[i].name, x + 2, 124, 7);
        }
    }
    weatherBlock(10, tr(S_WEATHER_OUTSIDE), T_WEATHER_OUTSIDE, p.outside);
    weatherBlock(101, tr(S_WEATHER_INSIDE), T_WEATHER_INSIDE, p.inside);
}

// ---- W3: the coming days -------------------------------------------------------------------

void pageDays(const PxDay *days, int count)
{
    pxHeader(tr(S_WEATHER_DAYS_TITLE), T_BACK);
    PxFace f = pxPanel(10, 41, 180, 149);
    const int X = 11, W = 178, H = 21, KEY = 52, ICON_X = 75, CHANCE_X = 103, LOW_X = 151, HIGH_X = 184;
    pxText(PX_SMALL, tr(S_WEATHER_RAIN_OR_SNOW), CHANCE_X, 52, f.ink, PX_CENTER);
    pxText(PX_SMALL, tr(S_WEATHER_LOW), LOW_X, 52, f.ink, PX_RIGHT);
    pxText(PX_SMALL, tr(S_WEATHER_HIGH), HIGH_X, 52, f.ink, PX_RIGHT);
    for (int i = 0; i < 6; i++)
        pxRect(X, 57 + i * 22, W, 1, pxLine());
    for (int i = 0; i < count && i < 6; i++)
    {
        const PxDay &d = days[i];
        uint8_t id = T_FORECAST_0 + i;
        int y = 58 + i * 22;
        float cy = y + H / 2.0f;
        bool pressed = pxPressed == id;
        pxArea(X, y, W, H, id, false);
        // The day in a dark key (light at night). Under a finger the row turns black, and the key
        // the other way round. The last row follows the panel's corners.
        uint8_t key = pressed ? (pxNight ? 0 : 7) : pxNight ? 6 : 2, onKey = key > 3 ? 0 : 7;
        uint8_t ink = pressed ? 7 - f.ink : f.ink;
        pxBoxPart(X, 42, W, 147, pressed ? f.ink : key, 2, X, y, pressed ? W : KEY, H);
        if (pressed)
            pxRect(X + 2, y + 2, KEY - 3, H - 4, key);
        pxTextMid(PX_LABEL, d.name, min(16, 50 - pxTextWidth(PX_LABEL, d.name)), cy, onKey, PX_LEFT); // "Today"
        pxIcon(IC_FORWARD, 57, cy, onKey);
        pxIcon(d.icon, ICON_X, cy, ink);
        pxTextMid(PX_LABEL, d.chance, CHANCE_X, cy, ink);
        pxTextMid(PX_LABEL, d.low, LOW_X, cy, pressed ? ink : pxNight ? 5 : 2, PX_RIGHT);
        pxTextMid(PX_LABEL, d.high, HIGH_X, cy, ink, PX_RIGHT);
    }
}

// ---- W4: one day ---------------------------------------------------------------------------

// A chance of rain or snow, with a small drop, centred together. y: the baseline.
static void dropAndChance(const char *text, float cx, int y, uint8_t ink)
{
    static const uint8_t WIDTH[] = {1, 1, 3, 5, 5, 5, 3};
    int x = (int)floorf(cx - (pxTextWidth(PX_LABEL, text) + 7) / 2.0f);
    for (int i = 0; i < 7; i++)
        pxRect(x + 2 - WIDTH[i] / 2, y - 8 + i, WIDTH[i], 1, ink);
    pxText(PX_LABEL, text, x + 7, y, ink);
}

void pageDay(const DayPage &p)
{
    pxHeader(p.title, T_BACK);
    if (43 + pxTextWidth(PX_TITLE, p.title) + 6 + pxTextWidth(PX_LABEL, p.date) <= 189)
        pxTitle(PX_LABEL, p.date, 189, 28, PX_RIGHT);

    bool cold = isCold(p.temperature);
    bigDegrees(p.temperature, 37, cold ? 58 : 57);
    int w = 0;
    for (const char *t : p.lines)
        w = max(w, pxTextWidth(PX_LABEL, t));
    for (int i = 0; i < 3; i++)
        pxTitle(PX_LABEL, p.lines[i], floorf((cold ? 150 : 147) - w / 2.0f), 54 + i * 14);

    static const Str PARTS[] = {S_WEATHER_AT_NIGHT, S_WEATHER_MORNING, S_WEATHER_DAYTIME, S_WEATHER_EVENING};
    PxFace f = pxPanel(10, 89, 180, 56);
    pxPanel(10, 147, 180, 43);
    for (int i = 0; i < 4; i++)
    {
        float cx = 33 + i * 44.75f;
        if (i)
        {
            int x = (int)floorf(10.5f + i * 44.75f);
            pxRect(x, 94, 1, 46, pxLine());
            pxRect(x, 152, 1, 33, pxLine());
        }
        uint8_t ink = i < p.over ? (pxNight ? 5 : 3) : f.ink;
        pxText(PX_SMALL, tr(PARTS[i]), cx, 98, ink, PX_CENTER);
        pxIcon(p.parts[i].icon, cx, 107.5f, ink);
        pxText(PX_LABEL, p.parts[i].temperature, cx, 127, ink, PX_CENTER);
        dropAndChance(p.parts[i].chance, cx, 140, ink);

        pxIcon(p.facts[i].icon, cx, 157, f.ink);
        pxText(PX_LABEL, p.facts[i].value, cx, 177, f.ink, PX_CENTER);
        pxText(PX_SMALL, p.facts[i].label, cx, 185, f.ink, PX_CENTER);
    }
}

// ---- W3 without a forecast, and W2: the air inside -------------------------------------------

// A head to the left on a panel, and what they say. first: the first line's baseline.
static PxFace headPanel(PxHead head, const char *word, int wordY, const char *const lines[2], int first)
{
    PxFace f = pxPanel(10, 40, 180, 86);
    if (!pxNight)
        pxSpriteInPlace(head == HEAD_MOA_THINKING    ? SP_CARD_MOA_THINKING_BIG
                        : head == HEAD_MOA_SURPRISED ? SP_CARD_MOA_SURPRISED_BIG
                                                     : SP_CARD_DAD_THINKING_BIG);
    else if (head == HEAD_MOA_SURPRISED)
        pxSpriteInPlace(SP_CARD_MOA_SURPRISED_BIG_BLACK);
    else // the clock face's, with their white edge
        pxSprite(head == HEAD_MOA_THINKING ? SP_BIG_MOA_THINKING : SP_BIG_DAD_THINKING,
                 head == HEAD_MOA_THINKING ? 17 : 21, head == HEAD_MOA_THINKING ? 41 : 42);
    pxText(pxTextWidth(PX_TITLE, word) > 84 ? PX_LABEL : PX_TITLE, word, 103, wordY, f.ink); // "Learning…"
    for (int i = 0; i < 2; i++)
        pxText(PX_LABEL, lines[i], 103, first + i * 14, f.ink);
    return f;
}

void pageNoDays(PxHead head, const char *word, const char *const lines[2], bool again)
{
    pxHeader(tr(S_WEATHER_DAYS_TITLE), T_BACK);
    headPanel(head, word, 74, lines, 92);
    if (again)
        pxTextButton(40, 140, 120, 36, tr(S_WEATHER_AGAIN), T_WEATHER_AGAIN, -1, PX_DARK);
}

void pageAir(PxHead head, const char *word, const char *const lines[2], const PxReading values[3])
{
    pxHeader(tr(S_AIR_TITLE), T_BACK);
    PxFace f = headPanel(head, word, 67, lines, 99);
    for (int i = 0; i < 3; i++) // how good the air is: not known yet
    {
        pxBox(103 + i * 27, 73, 25, 9, f.ink, 1);
        pxBox(104 + i * 27, 74, 23, 7, 7 - f.ink, 0);
    }
    for (int i = 0; i < 3; i++)
    {
        int x = 10 + i * 61;
        f = pxButton(x, 130, 58, 60, PX_LIGHT, T_AIR_0 + i);
        pxIcon(values[i].icon, x + 29, 144 + f.d, f.ink);
        pxText(PX_TITLE, values[i].value, x + 29, 170 + f.d, f.ink, PX_CENTER);
        pxText(PX_SMALL, values[i].label, x + 29, 180 + f.d, f.ink, PX_CENTER);
    }
}

void popupAir(int which, const char *value, float number)
{
    // The limits are rules of thumb. The pressure's are for sea level: about 1 hPa less every 8 m up.
    static const struct
    {
        Str title, zones[3];
        int limits[4]; // the zones' beginnings, and where the scale ends
        Str lines[3];
    } VALUES[] = {
        {S_AIR_ABOUT_TEMP, {S_AIR_TEMP_LOW, S_AIR_TEMP_OK, S_AIR_TEMP_HIGH}, {12, 18, 24, 30},
         {S_AIR_TEMP_1, S_AIR_TEMP_2, S_AIR_TEMP_3}},
        {S_AIR_ABOUT_HUMIDITY, {S_AIR_HUMIDITY_LOW, S_AIR_HUMIDITY_OK, S_AIR_HUMIDITY_HIGH}, {0, 30, 60, 90},
         {S_AIR_HUMIDITY_1, S_AIR_HUMIDITY_2, S_AIR_HUMIDITY_3}},
        {S_AIR_ABOUT_PRESSURE, {S_AIR_PRESSURE_LOW, S_AIR_PRESSURE_OK, S_AIR_PRESSURE_HIGH}, {975, 1000, 1025, 1050},
         {S_AIR_PRESSURE_1, S_AIR_PRESSURE_2, S_AIR_PRESSURE_3}},
    };
    const auto &v = VALUES[which];
    const int X = 14, Y = 39, W = 172, H = 142, LEFT = X + 10, INNER = W - 20, ZONE = 50;
    const uint8_t ink = pxInk(), paper = 7 - ink;
    pxBox(X, Y, W, H, 0, 4);
    pxBox(X + 1, Y + 1, W - 2, H - 2, 7, 3);
    pxBox(X + 3, Y + 3, W - 6, H - 6, 0, 2);
    pxBox(X + 4, Y + 4, W - 8, H - 8, paper, 2);
    pxTextMid(PX_TITLE, tr(v.title), LEFT, Y + 18, ink, PX_LEFT);
    pxTextMid(PX_TITLE, value, LEFT + INNER, Y + 18, ink, PX_RIGHT);

    int zone = isnan(number) ? -1 : (number >= v.limits[1]) + (number >= v.limits[2]);
    for (int i = 0; i < 3; i++)
    {
        int x = LEFT + i * (ZONE + 1);
        pxBox(x, Y + 38, ZONE, 9, ink, 1);
        if (i != zone)
            pxBox(x + 1, Y + 39, ZONE - 2, 7, paper, 0);
        pxText(PX_SMALL, tr(v.zones[i]), x + ZONE / 2, Y + 54, ink, PX_CENTER);
    }
    if (zone >= 0) // an arrow at its place
    {
        float into = (number - v.limits[zone]) / (v.limits[zone + 1] - v.limits[zone]);
        int x = LEFT + zone * (ZONE + 1) + (int)lroundf(constrain(into, 0.0f, 1.0f) * (ZONE - 7));
        for (int i = 0; i < 4; i++)
            pxRect(x + i, Y + 33 + i, 7 - 2 * i, 1, ink);
    }
    for (int i = 0; i < 3; i++)
        pxText(PX_LABEL, tr(v.lines[i]), LEFT, Y + 71 + i * 13, ink);
    pxTextButton(LEFT, Y + 106, INNER, 27, tr(S_AIR_OKAY), T_AIR_OKAY, IC_CHECK, PX_DARK);
    pxArea(0, 0, PX_N, Y, T_AIR_OUTSIDE, false);
    pxArea(0, Y + H, PX_N, PX_N - Y - H, T_AIR_OUTSIDE, false);
    pxArea(0, Y, X, H, T_AIR_OUTSIDE, false);
    pxArea(X + W, Y, PX_N - X - W, H, T_AIR_OUTSIDE, false);
}

// ---- A1: the alarms --------------------------------------------------------------------------

// "Alla dagar", "Mån–fre", "Mån, ons, fre", "Bara en gång". Where that gets too long: "Alla utom tis, fre",
// or "5 dagar".
void alarmDaysLine(uint8_t days, char *out, int size)
{
    const char *names[7];
    for (int i = 0; i < 7; i++)
        names[i] = weekdayShortName((i + 1) % 7);
    alarmDaysText(days, names, tr(S_ALARMS_EVERY_DAY), tr(S_ALARMS_ONCE), out, size);
    const int ROOM = 108;
    if (pxTextWidth(PX_LABEL, out) > ROOM)
    {
        char others[48];
        alarmDaysText(~days, names, "", "", others, sizeof(others));
        snprintf(out, size, tr(S_ALARMS_ALL_BUT), others);
        if (pxTextWidth(PX_LABEL, out) > ROOM)
            snprintf(out, size, tr(S_ALARMS_SOME), __builtin_popcount(days & EVERY_DAY));
    }
    for (char *c = out; language == LANG_SV && *c && *++c;) // small letters within a line
        *c = tolower((unsigned char)*c);
}

void pageAlarms(const AlarmRow *rows, int count, const char *page, bool canAdd)
{
    pxHeader(tr(S_ALARMS_TITLE), T_BACK);
    if (canAdd && count)
        pxIconButton(164, 10, 26, 26, IC_PLUS, T_ALARM_NEW, PX_DARK);
    if (page)
        pxTextButton(117, 10, 43, 26, page, T_ALARM_PAGE, -1, PX_DARK, true);
    if (!count)
    {
        PxFace f = pxPanel(10, 39, 180, 115); // as tall as three alarms
        pxIcon(IC_BELLOFF, 100, 64, f.ink);
        pxText(PX_LABEL, tr(S_ALARMS_EMPTY), 100, 88, f.ink, PX_CENTER);
        pxTextButton(40, 103, 120, 36, tr(S_ALARMS_NEW), T_ALARM_NEW, IC_PLUS, PX_DARK);
    }
    for (int i = 0; i < count; i++)
    {
        const AlarmRow &r = rows[i];
        int y = 39 + i * 39;
        pxArea(136, y, 54, 37, T_ALARM_ONOFF_0 + i, true); // first: it wins over the row
        PxFace f = pxButton(10, y, 180, 37, PX_LIGHT, T_ALARM_ROW_0 + i);
        uint8_t ink = r.on || f.pressed ? f.ink : pxFaint();
        char days[48];
        alarmDaysLine(r.days, days, sizeof(days));
        pxText(PX_TITLE, r.time, 18, y + 17 + f.d, ink);
        pxText(PX_LABEL, days, 18, y + 30 + f.d, ink);
        pxSwitch(182, pxMid(y, 37, f.d), r.on, f.ink);
    }
    pxTabs(0);
}

// ---- S1 - S3: the stopwatch --------------------------------------------------------------------

void pageStopwatch(int minutes, int seconds, bool running, bool zero, const LapRow *laps, int count)
{
    pxHeader(tr(S_STOPWATCH_TITLE), T_BACK);
    pxBigTime(minutes, seconds, 37);
    bool reset = !running && !zero;
    if (!zero) // before it has started there's only one thing to do
        pxTextButton(10, 91, 88, 28, tr(reset ? S_STOPWATCH_RESET : S_STOPWATCH_LAP), T_WATCH_LEFT,
                     reset ? IC_RESET : IC_FLAG, PX_LIGHT, true);
    pxTextButton(zero ? 10 : 102, 91, zero ? 180 : 88, 28, tr(running ? S_STOPWATCH_STOP : S_STOPWATCH_START), T_WATCH_GO,
                 running ? IC_PAUSE : IC_PLAY, PX_DARK, true);
    pxTabs(1);
    if (!count)
        return; // no empty box: the laps' panel comes with the first one
    PxFace f = pxPanel(10, 122, 180, 35);
    pxRect(99, 127, 2, 25, pxLine());
    for (int i = 0; i < count && i < 4; i++)
    {
        int y = 137 + i / 2 * 15;
        char number[8];
        snprintf(number, sizeof(number), "%d", laps[i].number);
        pxText(PX_LABEL, number, i % 2 ? 107 : 17, y, f.ink);
        pxText(PX_LABEL, laps[i].time, i % 2 ? 183 : 93, y, f.ink, PX_RIGHT);
    }
}

// ---- R1 - R3: the timer --------------------------------------------------------------------------

void pageTimerSet(int minutes, int seconds)
{
    pxHeader(tr(S_TIMER_TITLE), T_BACK);
    const char *min = tr(S_TIMER_MINUTES);
    int y = pxTimeSetter(39, 18, 56, minutes, seconds, min, tr(S_TIMER_SECONDS));
    for (int i = 0; i < TIMER_CHOICES; i++)
    {
        int x = 10 + i * 37;
        PxFace f = pxButton(x, y, 36, 20, PX_LIGHT, T_TIMER_CHOICE_0 + i, true);
        char number[4];
        snprintf(number, sizeof(number), "%d", TIMER_CHOICE[i]);
        int w = pxTextWidth(PX_LABEL, number);
        x += (36 - w - 2 - pxTextWidth(PX_SMALL, min) + 1) / 2;
        pxText(PX_LABEL, number, x, y + 13 + f.d, f.ink);
        pxText(PX_SMALL, min, x + w + 2, y + 13 + f.d, f.ink);
    }
    pxTextButton(122, y, 68, 20, tr(S_STOPWATCH_START), T_TIMER_GO, -1, PX_DARK, true);
    pxTabs(2);
}

void pageTimerRun(int minutes, int seconds, bool paused, float left)
{
    pxHeader(tr(S_TIMER_TITLE), T_BACK);
    pxBigTime(minutes, seconds, 38);
    pxPanel(10, 94, 180, 20);
    int full = (int)lroundf(33 * left);
    for (int i = 0; i < 33; i++)
        if (i < full)
            pxRect(18 + i * 5, 99, 4, 10, pxInk());
        else
            pxRect(18 + i * 5 + 1, 103, 2, 2, pxInk()); // what has passed
    pxTextButton(10, 120, 88, 36, tr(S_COMMON_CANCEL), T_TIMER_CANCEL, IC_CLOSE, PX_LIGHT, true);
    pxTextButton(102, 120, 88, 36, tr(paused ? S_TIMER_RESUME : S_TIMER_PAUSE), T_TIMER_GO, paused ? IC_PLAY : IC_PAUSE,
                 PX_DARK, true);
    pxTabs(2);
}

void pageTimerUp(uint8_t character)
{
    pxTitle(PX_TITLE, tr(S_TIMER_UP), 100, 28, PX_CENTER);
    if (pxNight) // with a white edge
        pxSpriteInPlace(character ? SP_CARD_MOA_EXCITED_BIG_BLACK : SP_CARD_DAD_EXCITED_BIG_BLACK);
    else
        pxSpriteInPlace(character ? SP_BIG_MOA_EXCITED : SP_BIG_DAD_EXCITED, -23); // higher than on the clock face
    pxTextButton(10, 146, 88, 44, tr(S_TIMER_AGAIN), T_TIMER_AGAIN, IC_RESET, PX_LIGHT);
    pxTextButton(102, 146, 88, 44, tr(S_COMMON_DONE), T_TIMER_DONE, IC_CHECK, PX_DARK);
}

// ---- A2: an alarm ----------------------------------------------------------------------------

void pageEditAlarm(int hour, int minute, uint8_t days, bool isNew)
{
    pxHeader(tr(isNew ? S_ALARMS_NEW : S_ALARMS_EDIT), T_BACK);
    int y = pxTimeSetter(39, 20, 52, hour, minute);
    char text[48];
    alarmDaysLine(days, text, sizeof(text));
    PxFace f = pxButton(10, y, 180, 23, PX_LIGHT, T_ALARM_DAYS);
    const float m = pxMid(y, 23, f.d);
    pxTextMid(PX_LABEL, tr(S_ALARMS_DAYS), 18, m, f.ink, PX_LEFT);
    pxTextMid(PX_LABEL, text, 172, m, f.ink, PX_RIGHT);
    pxIcon(IC_FORWARD, 180, m, f.ink);
    if (!isNew) // (a new one isn't kept if she goes back)
        pxTextButton(10, 162, 89, 28, tr(S_ALARMS_DELETE), T_ALARM_DELETE, IC_TRASH, PX_LIGHT);
    pxTextButton(isNew ? 10 : 101, 162, isNew ? 180 : 89, 28, tr(S_COMMON_DONE), T_ALARM_DONE, IC_CHECK, PX_DARK);
}

// Which days it rings: all of them, or those she picks on the next page.
void pageAlarmDays(uint8_t days)
{
    const bool all = days == EVERY_DAY;
    const int H = 46;
    pxHeader(tr(S_ALARMS_WHICH_DAYS), T_BACK);
    PxFace f = pxButton(10, 39, 180, H, PX_LIGHT, T_DAY_ALL);
    float m = pxMid(39, H, f.d);
    pxDot(18, m, all, f.ink);
    pxTextMid(PX_TITLE, tr(S_ALARMS_EVERY_DAY), 42, m, f.ink, PX_LEFT);

    const int y = 39 + H + 2;
    f = pxButton(10, y, 180, H, PX_LIGHT, T_DAY_PICK);
    m = pxMid(y, H, f.d);
    pxDot(18, m, !all, f.ink);
    pxIcon(IC_FORWARD, 180, m, f.ink);
    if (!all) // and which they are
    {
        char text[48];
        alarmDaysLine(days, text, sizeof(text));
        pxTextMid(PX_LABEL, text, 42, m + 10, f.ink, PX_LEFT);
        m -= 7;
    }
    pxTextMid(PX_TITLE, tr(S_ALARMS_PICK_DAYS), 42, m, f.ink, PX_LEFT);
}

void pagePickDays(uint8_t days)
{
    const int TOP = 11, PITCH = 21; // (no title: the days need the room)
    PxFace f = pxPanel(10, TOP - 1, 180, 7 * PITCH + 3);
    for (int i = 0; i < 7; i++)
    {
        char name[16];
        snprintf(name, sizeof(name), "%s", weekdayName((i + 1) % 7));
        capitalizeFirst(name);
        const int y = TOP + i * PITCH;
        const float m = y + PITCH / 2.0f;
        if (i)
            pxRect(18, y, 164, 1, pxLine());
        pxArea(10, y, 180, PITCH, T_DAY_0 + i, true);
        pxTextMid(PX_LABEL, name, 18, m, f.ink, PX_LEFT);
        pxSwitch(182, m + .5f, days >> i & 1, f.ink);
    }
    pxTextButton(10, 162, 180, 28, tr(S_COMMON_DONE), T_DAYS_DONE, IC_CHECK, PX_DARK);
}

// ---- H11 - H15: special days -------------------------------------------------------------------

static const int MAX_LINES = 4, LINE_SIZE = 64;

// Breaks text into lines of at most width; how many, or 0 if a word is wider or it takes more
// than maxLines. force: a word that's too wide is split, and what doesn't fit is left out.
static int wrapLines(PxFont f, const char *text, int width, char out[][LINE_SIZE], int maxLines, bool force = false)
{
    int lines = 0;
    char line[LINE_SIZE] = "";
    while (*text)
    {
        size_t n = strcspn(text, " ");
        char longer[2 * LINE_SIZE];
        snprintf(longer, sizeof(longer), "%s%s%.*s", line, *line ? " " : "", (int)n, text);
        if (strlen(longer) < LINE_SIZE && pxTextWidth(f, longer) <= width)
            strcpy(line, longer);
        else if (*line) // a new line, and the word again
        {
            if (lines == maxLines)
                return force ? lines : 0;
            strcpy(out[lines++], line);
            line[0] = 0;
            continue;
        }
        else if (!force)
            return 0;
        else // as much of the word as fits
        {
            do
                longer[--n] = 0;
            while (n > 1 && ((text[n] & 0xC0) == 0x80 || n >= LINE_SIZE || pxTextWidth(f, longer) > width));
            strcpy(line, longer);
        }
        text += n;
        while (*text == ' ')
            text++;
    }
    if (*line)
    {
        if (lines == maxLines)
            return force ? lines : 0;
        strcpy(out[lines++], line);
    }
    return lines;
}

// Capitals with dots or rings need more room above than the large font's lines have.
static bool tallCapitals(const char *s)
{
    for (; *s; s++)
        if ((uint8_t)*s == 0xC3 && strchr("\x85\x84\x96\x89", s[1]) && s[1]) // Å Ä Ö É
            return true;
    return false;
}

// The speech bubble: as large as its text, its right edge fixed, its tail at the mouth.
static void speech(const char *text, int mouthY)
{
    const int X0 = 10, X1 = 111, Y0 = 79, Y1 = 148; // its room
    char lines[MAX_LINES][LINE_SIZE];
    PxFont font = PX_TITLE;
    int cap = 15, pitch = 21, width = X1 - X0 - 14;
    int n = wrapLines(font, text, width, lines, 3);
    for (int i = 1; i < n; i++)
        if (tallCapitals(lines[i]))
            n = 0;
    if (!n)
    {
        font = PX_LABEL, cap = 10, pitch = 15;
        n = wrapLines(font, text, width, lines, MAX_LINES);
    }
    if (n) // even lines: as narrow as the same number of them allows
    {
        while (wrapLines(font, text, width - 1, lines, n) == n)
            width--;
        wrapLines(font, text, width, lines, n);
    }
    else // a very long name
        n = wrapLines(font, text, width, lines, MAX_LINES, true);

    int w = 0;
    for (int i = 0; i < n; i++)
        w = max(w, pxTextWidth(font, lines[i]));
    w = min(max(w + 16, 44), X1 - X0);
    int textH = cap + pitch * (n - 1), pad = min(8, (Y1 - Y0 - textH) / 2), h = textH + 2 * pad;
    int x = X1 - w, y = (Y0 + Y1 - h) / 2;
    if (h < 40)
        y = min(max(y, mouthY - h + 8), mouthY - 8);
    int tailY = y + min(max(mouthY - y, 7), h - 7);

    // The shape three times: grown by two cells in white, by one in black, and itself in white.
    for (int pass = 0; pass < 3; pass++)
    {
        auto span = [pass](int sx, int sy, int sw, int sh) {
            if (pass == 0)
            {
                pxRect(sx - 2, sy - 1, sw + 4, sh + 2, 7);
                pxRect(sx - 1, sy - 2, sw + 2, sh + 4, 7);
            }
            else if (pass == 1)
                pxRect(sx - 1, sy - 1, sw + 2, sh + 2, 0);
            else
                pxRect(sx, sy, sw, sh, 7);
        };
        for (int j = 0; j < h; j++)
        {
            int cut = max(0, max(3 - j, 3 - (h - 1 - j)));
            span(x + cut, y + j, w - 2 * cut, 1);
        }
        for (int k = 0; k < 8; k++)
            span(x + w - 1 + k, tailY - 4 + k * 3 / 4, 1, 8 - k * 3 / 4);
    }
    for (int i = 0; i < n; i++)
        pxText(font, lines[i], x + w / 2.0f, y + pad + cap + i * pitch, 0, PX_CENTER);
}

void pageSpecial(uint8_t character, DayMood mood, DayHat hat, const char *text)
{
    static const struct
    {
        PxSprite head;
        uint8_t x, y, partyX, partyY, santaX, santaY;
    } HEADS[2][3] = {
        // happy, excited, laugh (DayMood)
        {{SP_HEAD_DAD_HAPPY, 122, 88, 151, 77, 127, 78},
         {SP_HEAD_DAD_EXCITED, 122, 88, 151, 77, 127, 78},
         {SP_HEAD_DAD_LAUGH, 124, 89, 151, 78, 128, 79}},
        {{SP_HEAD_MOA_HAPPY, 121, 89, 152, 77, 127, 79},
         {SP_HEAD_MOA_EXCITED, 121, 90, 153, 78, 128, 80},
         {SP_HEAD_MOA_LAUGH, 121, 89, 152, 77, 127, 79}},
    };
    const auto &h = HEADS[character ? 1 : 0][mood];
    speech(text, h.y + pxSpriteHeight(h.head) * 7 / 10);
    pxSprite(h.head, h.x, h.y);
    if (hat == HAT_PARTY)
        pxSprite(SP_PARTY_HAT, h.partyX, h.partyY);
    else if (hat == HAT_SANTA)
        pxSprite(SP_SANTA_HAT, h.santaX, h.santaY);
}

// ---- H1 - H10: the clock face's buttons --------------------------------------------------------

void pageHomeButtons(PxIcon weather, const char *temperature, const char *alarm, bool alarmOn)
{
    const int Y = 151, H = 39;
    PxFace p = pxButton(10, Y, 53, H, PX_LIGHT, T_WEATHER_CARD);
    pxGroup(10, 63, pxMid(Y, H, p.d), weather, PX_LABEL, temperature, p.ink, 4);
    p = pxButton(66, Y, 85, H, PX_LIGHT, T_ALARM_CARD);
    pxGroup(66, 151, pxMid(Y, H, p.d), alarmOn ? IC_BELL : IC_BELLOFF, PX_TITLE, alarm, p.ink, 6);
    pxIconButton(154, Y, 36, H, IC_MENU, T_GEAR, PX_LIGHT);
}

void pageHomeClock(const char *date, const char *time)
{
    pxTitle(PX_LABEL, date, 100, 22, PX_CENTER);
    pxBigDigits(time, 26);
}

void pageHomeHead(uint8_t character, ExpressionId expr)
{
    bool moa = character != 0;
    switch (expr)
    {
    case EXPR_REFRESHED: pxSpriteInPlace(moa ? SP_BIG_MOA_REFRESHED : SP_BIG_DAD_REFRESHED); break;
    case EXPR_LAUGH: pxSpriteInPlace(moa ? SP_BIG_MOA_LAUGH : SP_BIG_DAD_LAUGH); break;
    case EXPR_SUSPICIOUS: pxSpriteInPlace(moa ? SP_BIG_MOA_SUSPICIOUS : SP_BIG_DAD_SUSPICIOUS); break;
    case EXPR_EXCITED: pxSpriteInPlace(moa ? SP_BIG_MOA_EXCITED : SP_BIG_DAD_EXCITED); break;
    case EXPR_TIRED: pxSpriteInPlace(moa ? SP_BIG_MOA_TIRED : SP_BIG_DAD_TIRED); break;
    case EXPR_SLEEPING: pxSpriteInPlace(moa ? SP_BIG_MOA_SLEEPING : SP_BIG_DAD_SLEEPING); break;
    case EXPR_SHOCKED: pxSpriteInPlace(moa ? SP_BIG_MOA_SHOCKED : SP_BIG_DAD_SHOCKED); break;
    case EXPR_THINKING: pxSpriteInPlace(moa ? SP_BIG_MOA_THINKING : SP_BIG_DAD_THINKING); break;
    case EXPR_NEUTRAL: pxSpriteInPlace(moa ? SP_BIG_MOA_NEUTRAL : SP_BIG_DAD_NEUTRAL); break;
    default: pxSpriteInPlace(moa ? SP_BIG_MOA_HAPPY : SP_BIG_DAD_HAPPY); break;
    }
}
