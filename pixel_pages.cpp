#include "pixel_pages.h"

#include "app.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// ---- W1: the weather ---------------------------------------------------------------------

// "Ute" and "Inne": four columns to the right of the row's name.
static const int COL_X = 47, COL_PITCH = 36;

static float columnMiddle(int i)
{
    int a = COL_X + i * COL_PITCH;
    return (a + (i < 3 ? a + 35 : 189)) / 2.0f;
}

// The left end of a row that opens something: a dark key with an arrow, light at night. Under a
// finger the row turns black and white, and the key the other way round.
static void rowKey(int y, int h, const char *name, const PxFace &row)
{
    uint8_t key = row.pressed ? (pxNight ? 0 : 7) : pxNight ? 6 : 2, ink = key > 3 ? 0 : 7;
    if (row.pressed)
        pxBoxLeft(12, y + 4, 34, h - 6, key);
    else
        pxBoxLeft(11, y + 1, 35, h - 4, key);
    pxText(PX_LABEL, name, 28.5f, y + 21 + row.d, ink, PX_CENTER);
    pxIcon(IC_FORWARD, 28.5f, y + 32 + row.d, ink);
}

void pageWeather(const WeatherPage &p)
{
    // "Väder Umeå" at a title's size; "Väder Stockholm" is too long for that.
    char title[48];
    snprintf(title, sizeof(title), "%s %s", tr(S_WEATHER_TITLE), p.city);
    bool fits = 43 + pxTextWidth(PX_TITLE, title) <= 189;
    pxHeader(fits ? title : "", T_BACK);
    if (!fits)
        pxTitle(PX_LABEL, title, 43, 28);
    char small[24];

    if (!p.data)
    {
        PxFace f = pxPanel(10, 40, 180, 46);
        int w = pxTextWidth(PX_LABEL, p.message[0]), w2 = pxTextWidth(PX_LABEL, p.message[1]);
        int x = 10 + (180 - 16 - 8 - (w > w2 ? w : w2)) / 2;
        pxIcon(p.messageIcon, x + 8, 63, f.ink);
        for (int i = 0; i < 2; i++)
            pxText(PX_LABEL, p.message[i], x + 24, 61 + i * 14, f.ink);
        f = pxPanel(10, 89, 180, 48);
        pxTextMid(PX_LABEL, "- - -", 100, 113, f.ink);
    }
    else
    {
        // -10° and colder: a short minus, a small ring and a narrower panel.
        const char *t = p.temperature;
        bool wide = t[0] == '-' && isdigit((unsigned char)t[1]) && isdigit((unsigned char)t[2]);
        if (wide)
        {
            snprintf(small, sizeof(small), "−%c%cº", t[1], t[2]);
            pxBigDigits(small, 37, 0, 58, 3);
        }
        else
            pxBigDigits(t, 37, 2, 57);
        int w = 0;
        for (const char *t : p.lines)
            w = max(w, pxTextWidth(PX_LABEL, t));
        for (int i = 0; i < 3; i++)
            pxTitle(PX_LABEL, p.lines[i], floorf((wide ? 150 : 147) - w / 2.0f), 54 + i * 14);

        // The next hours: opens the coming days.
        PxFace f = pxButton(10, 89, 180, 48, PX_LIGHT, T_WEATHER_OUTSIDE);
        rowKey(89, 48, tr(S_WEATHER_OUTSIDE), f);
        for (int i = 0; i < 4; i++)
        {
            const PxHour &h = p.hours[i];
            float cx = columnMiddle(i);
            pxText(PX_SMALL, h.label, cx, 99 + f.d, f.ink, PX_CENTER);
            pxIcon(h.icon, cx, 110 + f.d, f.ink);
            pxText(PX_LABEL, h.value, cx, 130 + f.d, f.ink, PX_CENTER);
            if (!f.pressed && i) // the key's edge is the first line
                pxRect(COL_X - 1 + i * COL_PITCH, 94, 1, 36, pxLine());
        }
    }

    PxFace f = p.insideOpens ? pxButton(10, 140, 180, 50, PX_LIGHT, T_WEATHER_INSIDE) : pxPanel(10, 140, 180, 50);
    if (p.insideOpens)
        rowKey(140, 50, tr(S_WEATHER_INSIDE), f);
    else
        pxTextMid(PX_LABEL, tr(S_WEATHER_INSIDE), 28.5f, 165, f.ink);
    for (int i = 0; i < 4; i++)
    {
        const PxReading &r = p.inside[i];
        float cx = columnMiddle(i);
        pxIcon(r.icon, cx, 153 + f.d, f.ink);
        pxText(PX_LABEL, r.value, cx, 173 + f.d, f.ink, PX_CENTER);
        pxText(PX_SMALL, pxUpper(r.label, small, sizeof(small)), cx, 182 + f.d, f.ink, PX_CENTER);
        if (!f.pressed && (i || !p.insideOpens))
            pxRect(COL_X - 1 + i * COL_PITCH, 145, 1, 38, pxLine());
    }
}

// ---- W3: the coming days -------------------------------------------------------------------

void pageDays(const PxDay *days, int count)
{
    pxHeader(tr(S_WEATHER_DAYS_TITLE), T_BACK);
    PxFace f = pxPanel(10, 40, 180, 150);
    const int ICON_X = 63, CHANCE_X = 97, LOW_X = 148, HIGH_X = 183;
    pxText(PX_SMALL, tr(S_WEATHER_RAIN_OR_SNOW), CHANCE_X, 51, f.ink, PX_CENTER);
    pxText(PX_SMALL, tr(S_WEATHER_LOW), LOW_X, 51, f.ink, PX_RIGHT);
    pxText(PX_SMALL, tr(S_WEATHER_HIGH), HIGH_X, 51, f.ink, PX_RIGHT);
    for (int i = 0; i < count && i < 6; i++)
    {
        const PxDay &d = days[i];
        int y = 54 + i * 22;
        float cy = y + 11.5f;
        pxRect(15, y, 170, 1, pxLine());
        pxTextMid(PX_LABEL, d.name, 17, cy, f.ink, PX_LEFT);
        pxIcon(d.icon, ICON_X, cy, f.ink);
        pxTextMid(PX_LABEL, d.chance, CHANCE_X, cy, f.ink);
        pxTextMid(PX_LABEL, d.low, LOW_X, cy, pxNight ? 5 : 2, PX_RIGHT);
        pxTextMid(PX_LABEL, d.high, HIGH_X, cy, f.ink, PX_RIGHT);
    }
}

// ---- G2: settings --------------------------------------------------------------------------

void pageSettings(const SettingsPage &p)
{
    pxHeader(tr(S_SETTINGS_MENU_TITLE), T_BACK, true);
    // A pill that's on is white on black; on a plate that turns black it's the other way round.
    auto pillOn = [](bool on, const PxFace &f) { return on != (f.pressed || pxNight); };

    char tune[sizeof(p.tune)];
    strcpy(tune, p.tune);
    pxFit(PX_LABEL, tune, 45);
    const struct
    {
        PxIcon icon;
        Str label;
        const char *value;
        bool on;
        uint8_t id;
    } TILES[] = {
        {IC_FACE, S_SETTINGS_WHO_TILE, p.character, true, T_TILE_CHARACTER},
        {IC_SPEAKER, S_SETTINGS_VOLUME, p.volume, p.volumeOn, T_TILE_VOLUME},
        {IC_NOTE, S_SETTINGS_TUNE, tune, true, T_TILE_TUNE},
        {IC_BOLT, S_SETTINGS_WILD, p.wild, true, T_TILE_WILD},
        {IC_SHAKE, S_SETTINGS_SHAKE, p.shake, p.shakeOn, T_TILE_SHAKE},
        {IC_GEAR, S_SETTINGS_TECH, nullptr, true, T_TILE_TECH},
    };
    for (int i = 0; i < 6; i++)
    {
        const auto &t = TILES[i];
        int x = 10 + (i % 2) * 91, y = 39 + (i / 2) * 51;
        PxFace f = pxButton(x, y, 89, 49, PX_LIGHT, t.id, t.id == T_TILE_SHAKE); // that one switches here
        pxIcon(t.icon, x + 7 + pxIconWidth(t.icon) / 2.0f, y + 15.5f + f.d, f.ink);
        pxText(PX_LABEL, tr(t.label), x + 7, y + 39 + f.d, f.ink);
        if (t.value)
            pxPill(x + 82, y + 15.5f + f.d, t.value, pillOn(t.on, f));
        else
            pxIcon(IC_FORWARD, x + 78.5f, y + 15.5f + f.d, f.ink);
    }
}

// ---- A1: the alarms --------------------------------------------------------------------------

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
        pxText(PX_TITLE, r.time, 18, y + 19 + f.d, ink);
        if (r.days)
            pxDays(18, y + 22 + f.d, r.days, !r.on, f);
        else
            pxText(PX_SMALL, tr(S_ALARMS_ONCE), 18, y + 29 + f.d, ink);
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
    pxTextButton(10, 91, 88, 28, tr(reset ? S_STOPWATCH_RESET : S_STOPWATCH_LAP), T_WATCH_LEFT,
                 reset ? IC_RESET : IC_FLAG, PX_LIGHT, true);
    pxTextButton(102, 91, 88, 28, tr(running ? S_STOPWATCH_STOP : S_STOPWATCH_START), T_WATCH_GO,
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
    const char *letters = tr(S_ALARMS_DAYS);
    char letter[7][2];
    int ink[7], width[7];
    for (int i = 0; i < 7; i++)
    {
        letter[i][0] = letters[i], letter[i][1] = 0;
        ink[i] = pxTextWidth(PX_LABEL, letter[i]);
    }
    pxKeyWidths(ink, 7, 180, 1, width);
    for (int i = 0, x = 10; i < 7; x += width[i++] + 1)
    {
        PxFace f = pxButton(x, y, width[i], 23, days >> i & 1 ? PX_CHOSEN : PX_LIGHT, T_DAY_0 + i, true);
        pxTextMid(PX_LABEL, letter[i], x + width[i] / 2.0f, pxMid(y, 23, f.d), f.ink);
    }
    pxTextButton(10, 162, 89, 28, tr(isNew ? S_COMMON_CANCEL : S_ALARMS_DELETE), T_ALARM_DELETE,
                 isNew ? IC_CLOSE : IC_TRASH, PX_LIGHT);
    pxTextButton(101, 162, 89, 28, tr(S_COMMON_DONE), T_ALARM_DONE, IC_CHECK, PX_DARK);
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
        {{SP_HEAD_DAD_HAPPY, 124, 87, 151, 77, 127, 77},
         {SP_HEAD_DAD_EXCITED, 125, 87, 151, 77, 128, 77},
         {SP_HEAD_DAD_LAUGH, 124, 89, 151, 78, 127, 79}},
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
