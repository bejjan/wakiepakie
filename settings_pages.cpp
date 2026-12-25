#include "settings_pages.h"

#include "app.h"

#include <stdio.h>
#include <string.h>

// ---- Pieces --------------------------------------------------------------------------------

static const int ICON_MIDDLE = 25, AFTER_ICON = 38; // on a row

// Up to three lines in small capitals, the first one's baseline at y; x: the middle, or the left edge.
static void smallLines(const char *text, float x, int y, int pitch, uint8_t ink, PxAlign align)
{
    char line[64], upper[64];
    while (*text)
    {
        int n = strcspn(text, "\n");
        snprintf(line, sizeof(line), "%.*s", n, text);
        pxText(PX_SMALL, pxUpper(line, upper, sizeof(upper)), x, y, ink, align);
        y += pitch;
        text += n + (text[n] == '\n');
    }
}

static void row(int y, int h, const PageRow &r)
{
    PxFace f = pxButton(10, y, 180, h, PX_LIGHT, r.id, !r.opens, false, 1);
    float m = r.help ? y + 11.5f + f.d : pxMid(y, h, f.d);
    pxIcon(r.icon, ICON_MIDDLE, m, f.ink);
    pxTextMid(PX_LABEL, r.label, AFTER_ICON, m, f.ink, PX_LEFT);
    if (r.help)
        smallLines(r.help, 17, y + 28 + f.d, 8, f.ink, PX_LEFT);
    if (r.opens)
        pxIcon(IC_FORWARD, 179.5f, m, f.ink);
    if (r.isSwitch)
        pxSwitch(183, m, r.on, f.ink);
    else if (r.value)
    {
        int right = r.opens ? 171 : 183;
        char value[64];
        snprintf(value, sizeof(value), "%s", r.value);
        pxFit(PX_LABEL, value, right - 8 - 5 - AFTER_ICON - pxTextWidth(PX_LABEL, r.label));
        pxPill(right, m, value, f.ink == 0);
    }
}

// A flat panel with a title and lines, centred together with extra cells below them; returns
// where those start.
static int card(int y, int h, int icon, const char *title, const char *const *lines, int count, int extra = 0)
{
    int total = 15 + 7 + count * 10 + (count - 1) * 4 + extra;
    int top = (2 * y + h - total) >> 1;
    PxFace f = pxPanel(10, y, 180, h);
    int x = 18;
    if (icon >= 0)
    {
        int w = pxIconWidth((PxIcon)icon);
        pxIcon((PxIcon)icon, x + w / 2.0f, top + 7.5f, f.ink);
        x += w + 6;
    }
    if (pxTextWidth(PX_TITLE, title) <= 183 - x)
        pxText(PX_TITLE, title, x, top + 15, f.ink);
    else
        pxTextMid(PX_LABEL, title, x, top + 7.5f, f.ink, PX_LEFT);
    for (int i = 0; i < count; i++)
        pxText(PX_LABEL, lines[i], 18, top + 32 + i * 14, f.ink);
    return top + 22 + count * 14 - 4;
}

// ---- Rows ----------------------------------------------------------------------------------

void pageRows(const char *title, const PageRow *rows, int count, int height)
{
    pxHeader(title, T_BACK);
    int y = 39;
    for (int i = 0; i < count; i++)
    {
        const int h = rows[i].help ? 43 : height;
        row(y, h, rows[i]);
        y += h;
    }
}

// ---- Cards ---------------------------------------------------------------------------------

void pageCards(const char *title, const PageCard *cards, int count, int chosen, const char *button, PxIcon icon,
               uint8_t buttonId, PxSteps steps)
{
    pxHeader(title, T_BACK);
    pxDots(steps.at, steps.count);
    const int TOP = 40, w = (180 - 3 * (count - 1)) / count, h = button ? 111 : 148;
    PxFont font = PX_TITLE;
    int headHeight = 0;
    bool small = false;
    for (int i = 0; i < count; i++)
    {
        if (pxTextWidth(PX_TITLE, cards[i].name) > w - 10)
            font = PX_LABEL;
        headHeight = max(headHeight, pxSpriteHeight(cards[i].head));
        small = small || cards[i].small;
    }
    // The head, the name and the small print, stacked and centred together.
    int capitals = font == PX_TITLE ? 15 : 10, total = headHeight + 8 + capitals + (small ? 10 : 0);
    for (int i = 0; i < count; i++)
    {
        const PageCard &c = cards[i];
        int x = 10 + i * (w + 3);
        PxFace f = pxButton(x, TOP, w, h, i == chosen ? PX_CHOSEN : PX_LIGHT, c.id, !steps.count);
        int y = (int)(pxMid(TOP, h, f.d) * 2 - total) >> 1;
        float cx = x + w / 2.0f;
        pxCardHead(f.ink == 7 ? c.headOnBlack : c.head, cx, y + headHeight, x + 3, x + w - 3);
        pxText(font, c.name, cx, y + headHeight + 8 + capitals, f.ink, PX_CENTER);
        if (c.small)
            smallLines(c.small, cx, y + total, 0, f.ink, PX_CENTER);
        if (i == chosen)
            pxIcon(IC_CHECK, x + w - 12, TOP + 10 + f.d, f.ink);
    }
    if (button)
        pxTextButton(10, TOP + h + 3, 180, 190 - TOP - h - 3, button, buttonId, icon, PX_DARK, true);
}

void pageTunes(const TuneRow *rows, int count, const char *page)
{
    pxHeader(tr(S_TUNE_TITLE), T_BACK);
    if (page)
        pxTextButton(147, 10, 43, 26, page, T_TUNE_PAGE, -1, PX_DARK, true);
    for (int i = 0; i < count; i++)
    {
        const TuneRow &r = rows[i];
        int y = 39 + i * 29;
        PxFace f = pxButton(10, y, 180, 28, r.chosen ? PX_CHOSEN : PX_LIGHT, T_TUNE_ROW_0 + i, true);
        float m = pxMid(y, 28, f.d);
        pxIcon(r.own ? IC_KEYS : IC_NOTE, ICON_MIDDLE, m, f.ink);
        char name[sizeof(r.name)];
        strcpy(name, r.name);
        pxFit(PX_LABEL, name, 100);
        pxTextMid(PX_LABEL, name, AFTER_ICON, m, f.ink, PX_LEFT);
        for (int k = 0; k < r.barCount; k++)
            pxRect(143 + k * 7, y + 20 + f.d - r.bars[k], 5, r.bars[k], f.ink);
    }
    pxTextButton(10, 156, 180, 34, tr(S_TUNE_PLAY), T_TUNE_PLAY, IC_PLAY, PX_DARK, true);
}

// ---- Night ---------------------------------------------------------------------------------

static void timeText(char *out, int size, int minuteOfDay)
{
    snprintf(out, size, "%02d:%02d", minuteOfDay / 60 % 24, minuteOfDay % 60);
}

void pageNight(const NightPage &p)
{
    pxHeader(tr(S_TECH_NIGHT), T_BACK);
    PxFace f = pxPanel(10, 39, 180, 48);
    // From noon to noon, seven cells an hour: the night solid, dusk and dawn as ramps.
    const int X = 16, W = 168, Y = 59;
    pxBox(X - 1, Y, W + 2, 16, f.ink, 2);
    pxBox(X, Y + 1, W, 14, 7 - f.ink, 1);
    auto cells = [](int minutes) { return (minutes * 7 + 29) / 60; };
    int start = cells((p.start + 720) % 1440) % W, length = cells((p.end - p.start + 1440) % 1440);
    int dusk = cells(p.dusk), dawn = cells(p.dawn);
    if (length)
    {
        length = (cells((p.end + 720) % 1440) - start + W) % W;
        for (int i = -dusk; i < length + dawn; i++)
        {
            int h = i < 0 ? 14 * (i + dusk + 1) / dusk : i < length ? 14 : 14 * (length + dawn - i) / dawn;
            pxRect(X + (start + i + W) % W, Y + 15 - h, 1, h, f.ink);
        }
    }
    float from = X + start - (dusk ? dusk : 7) / 2.0f, to = X + (start + length) % W + (dawn ? dawn : 7) / 2.0f;
    float middle = X + (start + length / 2.0f);
    auto inside = [](float x, int margin) { return x < 10 + margin ? 10 + margin : x > 190 - margin ? 190 - margin : x; };
    pxIcon(IC_SUNSET, inside(from, 12), 50, f.ink);
    pxIcon(IC_SUNRISE, inside(to, 12), 50, f.ink);
    if (length >= 28 && middle < X + W - 12)
        pxIcon(IC_MOON, middle, 50, f.ink);
    char t[8];
    from = inside(from, 17), to = inside(to, 17);
    timeText(t, sizeof(t), p.start);
    pxText(PX_SMALL, t, from, 83, f.ink, PX_CENTER);
    if (from - to > 28 || to - from > 28) // both fit
    {
        timeText(t, sizeof(t), p.end);
        pxText(PX_SMALL, t, to, 83, f.ink, PX_CENTER);
    }
    if (from > 42 && to > 42)
        pxText(PX_SMALL, "12", 16, 83, f.ink);
    if (from < 158 && to < 158)
        pxText(PX_SMALL, "12", 184, 83, f.ink, PX_RIGHT);

    char start_[8], end_[8];
    timeText(start_, sizeof(start_), p.start);
    timeText(end_, sizeof(end_), p.end);
    const PageRow ROWS[] = {{IC_MOON, tr(S_NIGHT_START), start_, T_NIGHT_START_ROW, true},
                            {IC_SUN, tr(S_NIGHT_END), end_, T_NIGHT_END_ROW, true},
                            {IC_SUNSET, tr(S_NIGHT_DUSK), p.duskText, T_DUSK_ROW, false},
                            {IC_SUNRISE, tr(S_NIGHT_DAWN), p.dawnText, T_DAWN_ROW, false}};
    for (int i = 0; i < 4; i++)
        row(89 + i * 25, 25, ROWS[i]);
}

void pageNightTime(const char *title, int minuteOfDay, const char *note)
{
    pxHeader(title, T_BACK);
    int y = pxTimeSetter(39, 26, 56, minuteOfDay / 60, minuteOfDay % 60);
    PxFace f = pxPanel(10, y, 89, 37);
    smallLines(note, 54.5f, y + 12, 9, f.ink, PX_CENTER);
    pxTextButton(101, y, 89, 37, tr(S_COMMON_DONE), T_ALARM_DONE, IC_CHECK, PX_DARK);
}

// ---- Wi-Fi ---------------------------------------------------------------------------------

static void wifiHeader(PxSteps steps)
{
    pxHeader(tr(S_TECH_WIFI), T_BACK);
    if (steps.count)
        pxDots(steps.at, steps.count);
}

void pageWifiOff(const char *state)
{
    wifiHeader({0, 0});
    const char *const WHY[] = {tr(S_WIFI_WHY_1), tr(S_WIFI_WHY_2), tr(S_WIFI_WHY_3)};
    card(40, 72, IC_WIFIOFF, state, WHY, 3);
    pxTextButton(10, 115, 180, 38, tr(S_WIFI_CONNECT_PICK), T_WIFI_CONNECT, IC_WIFI, PX_DARK);
    PxFace f = pxPanel(10, 156, 180, 34);
    pxTextMid(PX_LABEL, tr(S_WIFI_OFFLINE_OK), 100, 173, f.ink);
}

void pageWifiList(const char *const *names, int count, bool looking, PxSteps steps)
{
    wifiHeader(steps);
    if (!count)
    {
        PxFace f = pxPanel(10, 40, 180, 115);
        pxIcon(looking ? IC_WIFI : IC_WIFIOFF, 100, 88, f.ink);
        pxText(PX_LABEL, tr(looking ? S_WIFI_LOOKING : S_WIFI_NO_NETWORKS), 100, 111, f.ink, PX_CENTER);
    }
    for (int i = 0; i < count && i < NET_ROWS; i++)
    {
        char name[40];
        snprintf(name, sizeof(name), "%s", names[i]);
        pxFit(PX_LABEL, name, 171 - AFTER_ICON);
        row(39 + i * 23, 23, {IC_WIFI, name, nullptr, (uint8_t)(T_NET_0 + i), true});
    }
    // While it looks the button says so, and does nothing.
    pxTextButton(10, 158, 180, 32, tr(looking ? S_WIFI_LOOKING_BUTTON : S_WIFI_RESCAN_BUTTON),
                 looking ? 0 : T_NET_RESCAN, looking ? -1 : IC_RESET, PX_LIGHT, true);
}

static void key(int x, int y, int w, const PageKey &k, PxTone tone, bool off = false)
{
    if (off) // only its place is left
    {
        pxRect(x + w / 2 - 1, y + 12, 3, 3, pxInk());
        return;
    }
    PxFace f = pxButton(x, y, w, 28, tone, k.id, true, k.repeats, 1);
    if (!k.text)
        pxIcon(k.icon, x + w / 2.0f, pxMid(y, 28, f.d), f.ink);
    else
    {
        // One letter: between the height of small ones and capitals.
        int letters = 0;
        for (const char *s = k.text; *s; s++)
            letters += (*s & 0xC0) != 0x80;
        pxText(PX_LABEL, k.text, x + w / 2.0f, y + (letters == 1 && *k.text != '.' ? 17 : 18) + f.d, f.ink, PX_CENTER);
    }
}

static void keys(int x, int y, int total, const PageKey *k, int count, bool off)
{
    int ink[11], width[11];
    for (int i = 0; i < count; i++)
        ink[i] = pxTextWidth(PX_LABEL, k[i].text);
    pxKeyWidths(ink, count, total, 1, width);
    for (int i = 0; i < count; x += width[i++] + 1)
        key(x, y, width[i], k[i], PX_LIGHT, off);
}

void pageKeyboard(const KeyboardPage &p)
{
    if (p.title)
        pxHeader(p.title, T_BACK);
    else
        wifiHeader(p.steps);
    PxFace f = pxPanel(10, 39, 180, 32, p.full ? PX_DARK : PX_LIGHT);
    char heading[80];
    pxUpper(p.heading, heading, sizeof(heading));
    pxFit(PX_SMALL, heading, 164);
    pxText(PX_SMALL, heading, 18, 50, f.ink);
    const char *typed = p.typed; // its end, if it's long
    while (pxTextWidth(PX_LABEL, typed) > 158)
        do
            typed++;
        while ((*typed & 0xC0) == 0x80);
    int w = pxTextWidth(PX_LABEL, typed);
    pxText(PX_LABEL, typed, 18, 65, f.ink);
    for (const char *s = typed + strlen(typed); s > typed && s[-1] == ' '; s--)
        w += 4; // spaces at the end move the cursor
    pxRect(18 + w + (w ? 2 : 0), 54, 1, 12, f.ink);

    keys(10, 73, 180, p.rows[0], 11, p.full);
    keys(10, 102, 180, p.rows[1], 11, p.full);
    key(10, 131, 26, p.shift, PX_DARK);
    keys(37, 131, 125, p.letters, p.letterCount, p.full);
    key(163, 131, 27, p.erase, PX_DARK);
    key(10, 161, 28, p.layer, PX_DARK);
    key(39, 161, 76, p.space, PX_LIGHT, p.full);
    key(116, 161, 17, p.dot, PX_LIGHT, p.full);
    key(134, 161, 56, p.connect, PX_DARK);
}

void pageWifiOn(const char *state, const char *network, int bars, const char *synced)
{
    wifiHeader({0, 0});
    char name[40];
    snprintf(name, sizeof(name), "%s", network);
    pxFit(PX_LABEL, name, 164);
    const char *const LINES[] = {name, tr(S_WIFI_TIME_AUTO), synced};
    card(40, 74, IC_WIFI, state, LINES, 3);
    for (int i = 0; i < 4 && bars >= 0; i++)
    {
        int h = 5 + i * 3, x = 156 + i * 7;
        pxRect(x, 61 - h, 5, h, pxInk());
        if (i >= bars)
            pxRect(x + 1, 62 - h, 3, h - 2, 7 - pxInk());
    }
    pxTextButton(10, 117, 180, 36, tr(S_WIFI_CHANGE), T_WIFI_CHANGE, IC_WIFI, PX_DARK);
    pxTextButton(10, 156, 180, 34, tr(S_WIFI_FORGET), T_WIFI_FORGET, IC_TRASH, PX_LIGHT);
}

// ---- T7: updates ----------------------------------------------------------------------------

void pageUpdate(const UpdatePage &p)
{
    pxHeader(tr(S_TECH_UPDATE), T_BACK);
    char line[2][96];
    snprintf(line[0], sizeof(line[0]), "%s", p.text);
    line[1][0] = 0;
    // Too long for one line: the words that don't fit go on the next.
    for (char *space; pxTextWidth(PX_LABEL, line[0]) > 164 && (space = strrchr(line[0], ' '));)
    {
        *space = 0;
        snprintf(line[1], sizeof(line[1]), "%s", p.text + (space - line[0]) + 1);
    }
    pxFit(PX_LABEL, line[1], 164);
    const char *const LINES[] = {line[0], line[1]};
    bool busy = p.percent >= 0;
    int y = card(40, 82, IC_UPDATE, p.heading, LINES, busy ? 1 : line[1][0] ? 2 : line[0][0] ? 1 : 0, busy ? 32 : 0);
    if (busy)
    {
        pxBar(18, y + 5, 164, 12, p.percent / 100.0f, pxInk());
        char percent[40];
        snprintf(percent, sizeof(percent), tr(S_UPDATE_INSTALLING), p.percent);
        pxText(PX_LABEL, percent, 18, y + 32, pxInk());
    }
    row(125, 30, {IC_MOON, tr(S_UPDATE_AUTO_NIGHT), nullptr, T_UPDATE_AUTO, false, true, p.atNight});
    if (p.button)
        pxTextButton(10, 158, 180, 32, p.button, p.buttonId, IC_UPDATE, PX_DARK, true);
    else if (p.note)
    {
        PxFace f = pxPanel(10, 158, 180, 32);
        pxTextMid(PX_LABEL, p.note, 100, 174, f.ink);
    }
}

// ---- T8: the city ----------------------------------------------------------------------------

void pageCities(const CityRow *rows, int count, int chosen)
{
    pxHeader(tr(S_TECH_LOCATION), T_BACK);
    int widest = pxTextWidth(PX_LABEL, "-10°"); // the icons stay put when the numbers come
    for (int i = 0; i < count; i++)
    {
        int y = 39 + i * 21;
        PxFace f = pxButton(10, y, 180, 21, i == chosen ? PX_CHOSEN : PX_LIGHT, T_CITY_0 + i, true, false, 1);
        float m = pxMid(y, 21, f.d);
        pxTextMid(PX_LABEL, rows[i].name, 17, m, f.ink, PX_LEFT);
        if (rows[i].icon >= 0)
            pxIcon((PxIcon)rows[i].icon, 183 - widest - 6 - 8, m, f.ink);
        pxTextMid(PX_LABEL, rows[i].temperature, 183, m, f.ink, PX_RIGHT);
    }
}

// ---- T9, T9a: the clock ------------------------------------------------------------------------

void clockColumns(int y, int h, int arrows, const char value[5][8])
{
    static const Str LABELS[] = {S_CLOCKSET_COL_DAY, S_CLOCKSET_COL_MONTH, S_CLOCKSET_COL_YEAR,
                                 S_CLOCKSET_COL_HOUR, S_CLOCKSET_COL_MINUTE};
    static const int WIDTHS[] = {27, 44, 49, 27, 27}; // what their values need, all in the same size
    PxColumn columns[5];
    for (int i = 0, x = 11; i < 5; x += WIDTHS[i++] + 1)
        columns[i] = {WIDTHS[i], x + WIDTHS[i] / 2.0f, (uint8_t)(T_SET_UP_0 + i), (uint8_t)(T_SET_DOWN_0 + i)};
    PxMiddle m = pxArrowBox(y, h, arrows, columns, 5, true);
    int gap = m.h > 45 ? 6 : 4, top = m.y + (m.h - 19 - gap) / 2;
    for (int i = 0; i < 5; i++)
    {
        smallLines(tr(LABELS[i]), columns[i].middle, top + 5, 0, pxInk(), PX_CENTER);
        pxText(PX_TITLE, value[i], columns[i].middle, top + 19 + gap, pxInk(), PX_CENTER);
    }
}

void pageClock(const ClockPage &p)
{
    pxHeader(tr(S_TECH_CLOCK), T_BACK);
    if (p.hasWifi)
        row(39, 28, {IC_WIFI, tr(S_CLOCKSET_AUTO), nullptr, T_CLOCK_AUTO, false, true, p.automatic});
    else // opens the Wi-Fi settings
        row(39, 28, {IC_WIFIOFF, tr(S_CLOCKSET_NO_WIFI), nullptr, T_CLOCK_AUTO, true});
    if (p.automatic)
    {
        PxFace f = pxPanel(10, 70, 180, 82);
        char time[8];
        timeText(time, sizeof(time), p.hour * 60 + p.minute);
        pxBigDigits(time, 72);
        pxText(PX_LABEL, p.date, 100, 137, f.ink, PX_CENTER);
        smallLines(p.synced, 100, 147, 0, f.ink, PX_CENTER);
    }
    else
        clockColumns(69, 83, 20, p.value);
    pxTextButton(10, 154, 180, 36, tr(S_COMMON_DONE), T_ALARM_DONE, IC_CHECK, PX_DARK);
}

// ---- T10: reset --------------------------------------------------------------------------------

void pageReset(float held, bool gift)
{
    pxHeader(tr(gift ? S_GIFT_TITLE : S_TECH_RESET), T_BACK);
    const char *const WHAT[] = {tr(S_RESET_WHAT_1), tr(S_RESET_WHAT_2), tr(S_RESET_LIKE_NEW)};
    const char *const GIFT[] = {tr(S_GIFT_WHAT_1), tr(S_GIFT_WHAT_2), tr(S_GIFT_WHAT_3)};
    card(40, 74, -1, tr(gift ? S_GIFT_LIKE_NEW : S_RESET_WARNING_TITLE), gift ? GIFT : WHAT, 3);
    PxFace f = pxButton(10, 117, 180, 40, PX_DARK, T_RESET_HOLD, true);
    pxText(PX_LABEL, tr(S_RESET_HOLD), 100, 133 + f.d, f.ink, PX_CENTER);
    pxBar(20, 138 + f.d, 160, 11, held, f.ink);
    pxTextButton(10, 160, 180, 30, tr(S_COMMON_CANCEL), T_RESET_CANCEL, -1, PX_LIGHT);
}

// ---- T11: the light ------------------------------------------------------------------------------

void pageLight(bool automatic, bool wave)
{
    pxHeader(tr(S_TECH_LIGHT), T_BACK);
    const struct
    {
        PxIcon icon;
        Str label, help;
        bool on;
        uint8_t id;
    } ROWS[] = {{IC_SUN, S_LIGHT_AUTO, S_LIGHT_AUTO_HELP, automatic, T_LIGHT_AUTO},
                {IC_HAND, S_LIGHT_WAVE, S_LIGHT_WAVE_HELP, wave, T_LIGHT_WAVE}};
    for (int i = 0; i < 2; i++)
    {
        const auto &r = ROWS[i];
        int y = 39 + i * 51;
        PxFace f = pxButton(10, y, 180, 49, PX_LIGHT, r.id, true);
        float m = y + 14 + f.d;
        pxIcon(r.icon, ICON_MIDDLE, m, f.ink);
        pxTextMid(PX_LABEL, tr(r.label), AFTER_ICON, m, f.ink, PX_LEFT);
        pxSwitch(183, m, r.on, f.ink);
        smallLines(tr(r.help), 17, y + 32 + f.d, 9, f.ink, PX_LEFT);
    }
}
