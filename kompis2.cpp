// Kompis v2 (design Update 49): the clock face as a pixel-art landscape in the
// panel's eight grays - sky, sun or moon, clouds, mountains, forest, meadow and
// the weather - with the character on top, the time and date in the sky, and
// three plates at the bottom (weather, alarm, menu). It's both the day clock
// and the night screen while Kompis is the clock face.
//
// The hybrid refresh (decided with the design, tested on the device):
// - The whole screen is composed in 8 grays, then rows 0-230 (date, time,
//   battery, the top of the sky) are turned into black and white, each gray a
//   3x3 dot pattern on the art's 3 px grid (BAND_T / BAND_INK).
// - A change of scene (light, weather, moon, temperature, alarm, battery, date),
//   every BAND_UPDATES_BEFORE_GRAY minutes, and any full redraw: a full 3-bit
//   refresh (about 1 s).
// - Otherwise (the minute, or the character's expression): only the pixels that
//   change, as a 1-bit partial update (about 0.4 s). The library refuses partial
//   updates in 3-bit mode, but in 1-bit mode it only drives pixels whose bit
//   differs between its two buffers, so everything else is left the same in both
//   and the grays there are never touched. The band and the character are pure
//   black and white; scenery that a moving head uncovers can't get its gray back
//   this way, so it gets the band's dot pattern until the next gray refresh.
// The library's automatic full refresh every N partials must stay off
// (setFullUpdateThreshold(0) in setup()), or it would wipe the grays.
//
// The scenery is composed at its native 1/3 scale (it's all on the 3 px grid),
// then scaled up; the plates, icons, text and the character go on at full size.

#include "screens.h"
#include "battery.h"
#include "greetings.h"
#include "sprites.h"
#include "runs.h"
#include "text.h"
#include "wave.h"
#include "weather.h"

#include "art/kompis2_gen.h"

#if __has_include(<esp32/rom/miniz.h>)
#include <esp32/rom/miniz.h>
#define K2_DEVICE 1
#else
#include <zlib.h>
#define K2_DEVICE 0
#endif

using namespace k2;

namespace
{
const int N = 200; // native size
const int BAND_UPDATES_BEFORE_GRAY = 10;

enum Light : uint8_t
{
    LIGHT_DAY,
    LIGHT_DAWN,
    LIGHT_DUSK,
    LIGHT_NIGHT
};

// UI colour roles (palettes.json -> ui_modes), as gray indices.
struct UiColors
{
    uint8_t ink, clockInk, clockOutline, clockShadow;
};
const UiColors UI_DAY = {0, 7, 0, 1}, UI_NIGHT = {7, 7, 0, 0};

uint8_t *native = nullptr;  // N x N gray indices: the scenery
uint8_t *scratch = nullptr; // one inflated layer
#if K2_DEVICE
tinfl_decompressor *inflator = nullptr;
#endif

bool grayOnPanel = false; // the panel shows a Kompis v2 frame (its grays below the band)
int bandUpdates = 0;
uint8_t *onPanel = nullptr; // what the panel shows, laid out as the gray buffer
#if K2_DEVICE
const size_t GRAY_BYTES = E_INK_WIDTH * E_INK_HEIGHT / 2;
#else
const size_t GRAY_BYTES = E_INK_WIDTH * E_INK_HEIGHT;
#endif

// Everything but the time: when any of it but the expression (and what's said) changes, the next draw is a
// full gray refresh.
struct SceneKey
{
    uint8_t light, cond, moon, expr, battery, character, night, dev;
    uint8_t special, hat, line; // a special day: Kompis talks (greetings.h)
    int16_t temp;
    uint16_t dayOfYear;
    char alarm[8];
    bool sameScene(SceneKey o) const
    {
        o.expr = expr, o.line = line;
        return memcmp(this, &o, sizeof(*this)) == 0;
    }
};
SceneKey shownKey;

bool ensureBuffers()
{
    if (native)
        return true;
#if K2_DEVICE
    native = (uint8_t *)ps_malloc(N * N);
    scratch = (uint8_t *)ps_malloc(N * N);
    onPanel = (uint8_t *)ps_malloc(GRAY_BYTES);
    inflator = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor));
    return native && scratch && onPanel && inflator;
#else
    native = (uint8_t *)malloc(N * N);
    scratch = (uint8_t *)malloc(N * N);
    onPanel = (uint8_t *)malloc(GRAY_BYTES);
    return native && scratch && onPanel;
#endif
}

// ---- The panel's gray buffer ----------------------------------------------------------
// On the device the library's 3-bit buffer, two pixels a byte (0 black .. 7 white),
// in the panel's own orientation: screen (x, y) is turned the way the library's
// writePixelInternal() turns it for the rotation in use (0: 90 degrees left).
// In the simulator its one-byte-a-pixel frame, in screen order.

#if K2_DEVICE
inline void toPanel(int &x, int &y)
{
    int x0 = x, y0 = y;
    switch (display.getRotation())
    {
    case 0: x = E_INK_HEIGHT - 1 - y0, y = x0; break;
    case 1: x = E_INK_WIDTH - 1 - x0, y = E_INK_HEIGHT - 1 - y0; break;
    case 2: x = y0, y = E_INK_WIDTH - 1 - x0; break;
    default: break;
    }
}

// And back: the screen pixel at the panel's (x, y).
inline void toScreen(int &x, int &y)
{
    int x0 = x, y0 = y;
    switch (display.getRotation())
    {
    case 0: x = y0, y = E_INK_HEIGHT - 1 - x0; break;
    case 1: x = E_INK_WIDTH - 1 - x0, y = E_INK_HEIGHT - 1 - y0; break;
    case 2: x = E_INK_WIDTH - 1 - y0, y = x0; break;
    default: break;
    }
}
#endif

inline uint8_t *grayBuffer()
{
#if K2_DEVICE
    return display.DMemory4Bit;
#else
    return display.frameBuffer();
#endif
}

inline void gsetIn(uint8_t *buf, int x, int y, uint8_t v)
{
#if K2_DEVICE
    toPanel(x, y);
    uint8_t *p = buf + E_INK_WIDTH / 2 * y + x / 2;
    *p = (x & 1) ? ((*p & 0xF0) | v) : ((*p & 0x0F) | (v << 4));
#else
    buf[y * E_INK_WIDTH + x] = v;
#endif
}

inline uint8_t ggetIn(const uint8_t *buf, int x, int y)
{
#if K2_DEVICE
    toPanel(x, y);
    uint8_t b = buf[E_INK_WIDTH / 2 * y + x / 2];
    return (x & 1) ? (b & 0x0F) : (b >> 4);
#else
    return buf[y * E_INK_WIDTH + x];
#endif
}

inline void gset(int x, int y, uint8_t v) { gsetIn(grayBuffer(), x, y, v); }
inline uint8_t gget(int x, int y) { return ggetIn(grayBuffer(), x, y); }

// ---- Layers ---------------------------------------------------------------------------

const uint8_t *inflate(const Layer &l)
{
    size_t outLen = (size_t)l.w * l.h;
#if K2_DEVICE
    tinfl_init(inflator);
    size_t inLen = l.zlen;
    tinfl_status st = tinfl_decompress(inflator, l.z, &inLen, scratch, scratch, &outLen,
                                       TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if (st != TINFL_STATUS_DONE)
        return nullptr;
#else
    uLongf len = outLen;
    if (uncompress(scratch, &len, l.z, l.zlen) != Z_OK)
        return nullptr;
#endif
    return scratch;
}

// A scenery layer onto the native canvas, at native (x, y); roles map light
// roles to grays (terrain and clouds), or nullptr for layers that store grays.
void nativeLayer(LayerId id, int x, int y, const uint8_t *roles = nullptr)
{
    const Layer &l = LAYERS[id];
    const uint8_t *px = inflate(l);
    if (!px)
        return;
    for (int j = 0; j < l.h; j++)
    {
        int ny = y + j;
        if (ny < 0 || ny >= N)
            continue;
        for (int i = 0; i < l.w; i++)
        {
            int nx = x + i;
            uint8_t v = px[j * l.w + i];
            if (v < 8 && nx >= 0 && nx < N)
                native[ny * N + nx] = roles ? roles[v] : v;
        }
    }
}

// A UI image at full size: (x, y) on the screen, each native pixel 3 x 3.
void uiLayer(const Layer &l, int x, int y)
{
    const uint8_t *px = inflate(l);
    if (!px)
        return;
    for (int j = 0; j < l.h; j++)
        for (int i = 0; i < l.w; i++)
        {
            uint8_t v = px[j * l.w + i];
            if (v >= 8)
                continue;
            for (int dy = 0; dy < 3; dy++)
                for (int dx = 0; dx < 3; dx++)
                {
                    int sx = x + 3 * i + dx, sy = y + 3 * j + dy;
                    if (sx >= 0 && sx < E_INK_WIDTH && sy >= 0 && sy < E_INK_HEIGHT)
                        gset(sx, sy, v);
                }
        }
}

// ---- Text -----------------------------------------------------------------------------

const Glyph *glyphFor(const Font &f, uint8_t code)
{
    for (int i = 0; i < f.count; i++)
        if (f.glyphs[i].code == code)
            return &f.glyphs[i];
    return nullptr;
}

// UTF-8 text centred in a box as Figma does: the line (ascent + descent) centred
// vertically. The outline (if the font has one) in outlineGray, a drop shadow of
// letter and outline in shadowGray at (0, shadowDy) underneath everything.
void textInBox(const Font &f, const char *utf8, int bx, int by, int bw, int bh, uint8_t ink, uint8_t outlineGray,
               int shadowGray = -1, int shadowDy = 0)
{
    char s[48];
    utf8ToLatin1(utf8, s, sizeof(s));
    int width = 0;
    for (const char *p = s; *p; p++)
        if (const Glyph *g = glyphFor(f, (uint8_t)*p))
            width += g->adv;
    int pen0 = bx + (bw - width) / 2, base = by + (bh - (f.ascent + f.descent)) / 2 + f.ascent;
    for (int pass = shadowGray >= 0 ? 0 : 1; pass < 2; pass++)
    {
        int pen = pen0;
        for (const char *p = s; *p; p++)
        {
            const Glyph *g = glyphFor(f, (uint8_t)*p);
            if (!g)
                continue;
            if (g->runs)
            {
                if (pass == 0)
                    drawRuns(g->runs, g->w, g->h, pen + g->x, base + g->y + shadowDy, 1, shadowGray, shadowGray);
                else
                    drawRuns(g->runs, g->w, g->h, pen + g->x, base + g->y, 1, ink, outlineGray);
            }
            pen += g->adv;
        }
    }
}

// ---- The scene --------------------------------------------------------------------------

Light lightNow(bool nightScreen)
{
    if (nightScreen)
        return LIGHT_NIGHT;
    switch (dayPhase(nowMinuteOfDay()))
    {
    case PHASE_DAWN: return LIGHT_DAWN;
    case PHASE_DUSK: return LIGHT_DUSK;
    case PHASE_NIGHT: return LIGHT_NIGHT;
    default: return LIGHT_DAY;
    }
}

// The moon's phase from the date, 0 new .. 7 waning crescent (eighths of 29.53 days
// after the new moon of 6 January 2000).
uint8_t moonPhase()
{
    int y = display.rtc.getYear(), m = display.rtc.getMonth(), d = display.rtc.getDay();
    // Days since 2000-01-01 (civil-from-days, the other way round).
    int yy = y - (m <= 2), era = yy / 400, yoe = yy - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long days = era * 146097L + doe - 730425; // 730425: 2000-01-01
    float age = fmodf((days - 5.76f) / 29.530588f, 1.0f);
    if (age < 0)
        age += 1;
    return (uint8_t)((int)(age * 8 + 0.5f) % 8);
}

const LayerId MOONS[8] = {L_MOON_NEW,  L_MOON_WAXING_CRESCENT, L_MOON_FIRST_QUARTER, L_MOON_WAXING_GIBBOUS,
                          L_MOON_FULL, L_MOON_WANING_GIBBOUS,  L_MOON_LAST_QUARTER,  L_MOON_WANING_CRESCENT};

bool overcast(WeatherCond c)
{
    return c == COND_CLOUDY || c == COND_RAIN || c == COND_SNOW || c == COND_THUNDER || c == COND_FOG;
}

void composeScenery(Light light, WeatherCond cond, uint8_t moon)
{
    const uint8_t *terrain = TERRAIN_ROLES[light], *cloud = CLOUD_ROLES[light];
    bool snowy = cond == COND_SNOW;

    // The sky.
    LayerId sky = light == LIGHT_DAWN    ? L_SKY_DAWN
                  : light == LIGHT_DUSK  ? L_SKY_DUSK
                  : light == LIGHT_NIGHT ? L_SKY_NIGHT
                  : overcast(cond)       ? L_SKY_OVERCAST
                                         : L_SKY_DAY;
    // The night sky a step darker than drawn (more contrast against the land; the user asked).
    static const uint8_t SKY_NIGHT[8] = {0, 0, 1, 2, 3, 4, 5, 6};
    nativeLayer(sky, 0, 0, light == LIGHT_NIGHT ? SKY_NIGHT : nullptr);

    // Sun, moon and stars (scenes.json positions, in native px).
    if (light == LIGHT_NIGHT)
    {
        if (!overcast(cond)) // behind clouds: no stars and no moon
        {
            nativeLayer(L_WEATHER_STARS, 0, 0);
            nativeLayer(MOONS[moon], 146, 77);
        }
    }
    else if (light == LIGHT_DAWN)
        nativeLayer(L_CELESTIAL_SUN_DISC, 74, 110);
    else if (light == LIGHT_DUSK)
        nativeLayer(L_CELESTIAL_SUN_DISC, 73, 115);
    else if (!overcast(cond))
        nativeLayer(L_CELESTIAL_SUN_WITH_RAYS, 139, 77);

    // Clouds.
    if (overcast(cond))
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_BANK, 8, 77, cloud);
        if (!snowy)
            nativeLayer(L_ATMOSPHERE_CLOUD_BANK, 109, 77, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, snowy ? 132 : 70, snowy ? 79 : 78, cloud);
    }
    else if (light == LIGHT_NIGHT)
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 10, 90, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 131, 105, cloud);
    }
    else if (light == LIGHT_DAY && cond != COND_PARTLY)
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 10, 90, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 140, 110, cloud);
    }
    else // dawn, dusk, partly cloudy
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 12, 79, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 132, 88, cloud);
    }

    // The land.
    nativeLayer(L_TERRAIN_DISTANT_RIDGES, 0, 0, terrain);
    nativeLayer(L_TERRAIN_NEAR_RIDGES, 0, 0, terrain);
    if (snowy)
        nativeLayer(L_TERRAIN_SNOW_CAPS, 0, 0, terrain);
    nativeLayer(L_TERRAIN_FOREST, 0, 0, terrain);
    nativeLayer(snowy ? L_TERRAIN_SNOW_FOREGROUND : L_TERRAIN_MEADOW_AND_FOREGROUND, 0, 0, terrain);

    // The weather over it.
    switch (cond)
    {
    case COND_RAIN: nativeLayer(L_WEATHER_RAIN, 0, 0); break;
    case COND_THUNDER:
        nativeLayer(L_WEATHER_RAIN, 0, 0);
        nativeLayer(L_WEATHER_LIGHTNING, 0, 0);
        break;
    case COND_SNOW: nativeLayer(L_WEATHER_SNOWFALL, 0, 0); break;
    case COND_FOG: nativeLayer(L_WEATHER_FOG, 0, 0); break;
    case COND_WIND: nativeLayer(L_WEATHER_WIND, 0, 0); break;
    default: break;
    }
    nativeLayer(L_FRAME_ORNAMENTAL_BORDER, 0, 0);
}

void scaleUp()
{
#if K2_DEVICE
    if (display.getRotation() == 0)
    {
        // Straight into the panel's rows (screen columns, bottom to top), three alike at a time.
        const size_t rowBytes = E_INK_WIDTH / 2;
        for (int nx = 0; nx < N; nx++)
        {
            uint8_t line[E_INK_WIDTH / 2];
            for (int i = 0; i < N; i += 2) // two native pixels: six on the panel, three bytes
            {
                uint8_t a = native[(N - 1 - i) * N + nx], b = native[(N - 2 - i) * N + nx];
                uint8_t *p = line + i / 2 * 3;
                p[0] = a << 4 | a, p[1] = a << 4 | b, p[2] = b << 4 | b;
            }
            for (int k = 0; k < 3; k++)
                memcpy(display.DMemory4Bit + rowBytes * (nx * 3 + k), line, rowBytes);
        }
        return;
    }
#endif
    for (int y = 0; y < E_INK_HEIGHT; y++)
    {
        const uint8_t *row = native + (y / 3) * N;
        for (int x = 0; x < E_INK_WIDTH; x++)
            gset(x, y, row[x / 3]);
    }
}

// The expression for the scene, and how far down its head sits (scenes.json).
ExpressionId expressionFor(Light light, WeatherCond cond, bool tickled, bool nightScreen)
{
    if (nightScreen)
        return waveAwake() ? EXPR_TIRED : EXPR_SLEEPING;
    if (tickled)
        return EXPR_LAUGH;
    switch (light)
    {
    case LIGHT_DAWN: return EXPR_REFRESHED;
    case LIGHT_DUSK: return EXPR_TIRED;
    case LIGHT_NIGHT: return EXPR_SLEEPING;
    default: break;
    }
    switch (cond)
    {
    case COND_RAIN: return EXPR_SUSPICIOUS;
    case COND_THUNDER: return EXPR_SHOCKED;
    case COND_SNOW: return EXPR_EXCITED;
    case COND_FOG: return EXPR_THINKING;
    case COND_WIND: return EXPR_SUSPICIOUS;
    case COND_CLOUDY: return EXPR_NEUTRAL;
    default: return EXPR_HAPPY;
    }
}

int headY(ExpressionId e)
{
    switch (e)
    {
    case EXPR_HAPPY: return 150;
    case EXPR_REFRESHED: return 170;
    case EXPR_LAUGH: return 160;
    default: return 180;
    }
}

// The head with a 3 px white sticker outline: its mask, white, at +-3 px both
// ways, then the head itself.
void drawAvatar(ExpressionId e, int x, int y)
{
    const SpriteImage *img = characterHead(character, e, 1);
    if (!img)
        return;
    static const int8_t SHIFTS[4][2] = {{-3, 0}, {3, 0}, {0, -3}, {0, 3}};
    for (auto &o : SHIFTS)
        drawRuns(img->runs, img->w, img->h, x + img->x + o[0], y + img->y + o[1], 1, 7, 7);
    drawRuns(img->runs, img->w, img->h, x + img->x, y + img->y, 1, 7, 0);
}

// ---- Special days: the character to the right, saying something to the left --------------

const int TALK_X = 270, TALK_Y = 180;                     // the head's canvas
const int BUBBLE_X0 = 27, BUBBLE_X1 = 306, BUBBLE_Y0 = 234, BUBBLE_Y1 = 441; // the bubble's room

ExpressionId expressionFor(DayMood m)
{
    return m == MOOD_LAUGH ? EXPR_LAUGH : m == MOOD_EXCITED ? EXPR_EXCITED : EXPR_HAPPY;
}

// A party hat, tilted, on the grid of 3 px. A stand-in until there's drawn art: worked out
// from its shape, a striped cone with a pompom. (x, y): the middle of its opening.
void drawPartyHat(int x, int y)
{
    const float TILT = 0.70f, LENGTH = 31, HALF = 13.5f, POMPOM = 4.6f; // radians, native px
    const float ax = sinf(TILT), ay = -cosf(TILT);                      // the axis, opening to tip
    enum Part { NONE, PLAIN, STRIPE, BALL };
    auto partAt = [&](int i, int j) -> Part {
        float along = i * ax + j * ay, across = i * -ay + j * ax;
        float bx = i - ax * LENGTH, by = j - ay * LENGTH;
        if (bx * bx + by * by <= POMPOM * POMPOM)
            return BALL;
        if (along < 0 || along > LENGTH || fabsf(across) > HALF * (1 - along / LENGTH))
            return NONE;
        return fmodf(along + across * 0.5f + 40, 9) < 4 ? STRIPE : PLAIN;
    };
    for (int j = -40; j <= 16; j++)
        for (int i = -16; i <= 40; i++)
        {
            Part p = partAt(i, j);
            bool edge = false; // next to something else: the outline (black inside, white around)
            for (int k = 0; k < 4; k++)
            {
                Part q = partAt(i + (k == 0) - (k == 1), j + (k == 2) - (k == 3));
                edge |= p == NONE ? q != NONE : (q == NONE || (q == BALL) != (p == BALL));
            }
            if (p == NONE && !edge)
                continue;
            fillRectF(x + 3 * i, y + 3 * j, 3, 3, p == NONE ? 7 : edge || p == STRIPE ? 0 : 7);
        }
}

// Breaks text into lines of at most maxWidth in the current font; how many, or 0 if it
// doesn't fit in maxLines.
int wrap(const char *text, int maxWidth, char out[][64], int maxLines)
{
    int lines = 0;
    char line[64] = "";
    while (*text)
    {
        int n = strcspn(text, " ");
        char longer[64];
        snprintf(longer, sizeof(longer), "%s%s%.*s", line, *line ? " " : "", n, text);
        if (textWidth(longer) <= maxWidth)
            strcpy(line, longer);
        else
        {
            if (!*line || lines == maxLines)
                return 0; // one word too wide, or too many lines
            strcpy(out[lines++], line);
            snprintf(line, sizeof(line), "%.*s", n, text);
            if (textWidth(line) > maxWidth)
                return 0;
        }
        text += n;
        while (*text == ' ')
            text++;
    }
    if (*line)
    {
        if (lines == maxLines)
            return 0;
        strcpy(out[lines++], line);
    }
    return lines;
}

// The speech bubble, sized to its text, in the middle of its room, its tail to the mouth.
void drawSpeech(const char *text)
{
    static const struct
    {
        const GFXfont *font;
        int lineHeight, capHeight, maxLines;
    } FONTS[] = {{&PixelLabel, 42, 27, 4}, {&FreeSansBold18pt8b, 38, 25, 4}, {&FreeSans12pt8b, 28, 17, 6}};
    const int PAD = 24, BORDER = 6, room = BUBBLE_X1 - BUBBLE_X0 - 2 * PAD + 6;
    char lines[6][64];
    int n = 0, f = 0, fits = room;
    for (;; f++)
    {
        display.setFont(FONTS[f].font);
        n = wrap(text, room, lines, FONTS[f].maxLines);
        if (n || f == 2)
            break;
    }
    if (!n) // a very long name: what fits
        fitText(text, lines[0], sizeof(lines[0]), room), n = 1, fits = 0;
    else // even lines: as narrow as the same number of them allows
        for (int narrower = room - 6; wrap(text, narrower, lines, FONTS[f].maxLines) == n; narrower -= 6)
            fits = narrower;
    if (fits)
        wrap(text, fits, lines, FONTS[f].maxLines);

    int w = 0;
    for (int k = 0; k < n; k++)
        w = max(w, (int)textWidth(lines[k]));
    w = max(w + 2 * PAD, 120) / 3 * 3;
    int h = ((n - 1) * FONTS[f].lineHeight + FONTS[f].capHeight + 2 * PAD) / 3 * 3;
    int x = BUBBLE_X1 - w, y = max(BUBBLE_Y0, (BUBBLE_Y0 + BUBBLE_Y1 - h) / 2 / 3 * 3);

    // Stepped corners, as the plates have; the tail a staircase to the right.
    auto box = [](int x, int y, int w, int h, uint16_t c) {
        fillRectF(x + 12, y, w - 24, h, c);
        fillRectF(x + 6, y + 3, w - 12, h - 6, c);
        fillRectF(x + 3, y + 6, w - 6, h - 12, c);
        fillRectF(x, y + 12, w, h - 24, c);
    };
    int tailY = y + h - 48;
    box(x - 3, y - 3, w + 6, h + 6, 7); // the white sticker edge the character has too
    box(x, y, w, h, 0);
    for (int k = 0; k < 10; k++)
        fillRectF(x + w - 6 + 3 * k, tailY + 3 * k - 3, 3, 36 - 3 * k + 3, 0);
    box(x + BORDER, y + BORDER, w - 2 * BORDER, h - 2 * BORDER, 7);
    for (int k = 0; k < 8; k++)
        fillRectF(x + w - 6 + 3 * k, tailY + 3 * k + 3, 3, 24 - 3 * k, 7);

    display.setTextColor(0);
    int base = y + (h - (n - 1) * FONTS[f].lineHeight - FONTS[f].capHeight) / 2 + FONTS[f].capHeight;
    for (int k = 0; k < n; k++)
        printCentered(lines[k], x + w / 2, base + k * FONTS[f].lineHeight, room + 6);
}

UiId weatherIcon(WeatherCond c, Light light)
{
    bool dark = light == LIGHT_NIGHT;
    switch (c)
    {
    case COND_PARTLY: return dark ? U_ICON_CLEARNIGHT : U_ICON_PARTLY;
    case COND_CLOUDY: return U_ICON_CLOUDY;
    case COND_FOG: return U_ICON_FOG;
    case COND_RAIN:
    case COND_THUNDER: return U_ICON_RAIN; // no lightning icon yet: rain, with the lightning in the sky
    case COND_SNOW: return U_ICON_SNOW;
    case COND_WIND: return U_ICON_WIND;
    default: return dark ? U_ICON_CLEARNIGHT : U_ICON_SUNNY;
    }
}

int batteryUi(BatteryIcon b)
{
    switch (b)
    {
    case BATTERY_CHARGING: return U_BATTERY_CHARGING;
    case BATTERY_LOW: return U_BATTERY_LOW;
    case BATTERY_1: return U_BATTERY_25PCT;
    case BATTERY_2: return U_BATTERY_50PCT;
    case BATTERY_3: return U_BATTERY_75PCT;
    case BATTERY_4: return U_BATTERY_100PCT;
    default: return -1;
    }
}

// A gray as black or white: a 3x3 dot pattern on the art's grid.
inline uint8_t dotted(int x, int y, uint8_t gray)
{
    return BAND_T[y % 3][x % 3] < BAND_INK[gray & 7] ? 0 : 7;
}

// Rows 0 - BAND_ROWS-1 to black and white.
void bandToBlackWhite()
{
    for (int y = 0; y < BAND_ROWS; y++)
        for (int x = 0; x < E_INK_WIDTH; x++)
            gset(x, y, dotted(x, y, gget(x, y)));
}

// Where a 1-bit update may change something: the band, and below it the character (and,
// on a special day, the speech bubble).
int AVATAR_X0 = 140, AVATAR_X1 = 460;
const int AVATAR_Y1 = 453; // (down to the plates)

// The composed gray at screen (x, y), where the panel shows something else: true if it
// has to be driven, with v the black (0) or white (7) to drive it to.
inline bool changeTo(int x, int y, uint8_t is, uint8_t &v)
{
    if (y >= BAND_ROWS && (y >= AVATAR_Y1 || x < AVATAR_X0 || x >= AVATAR_X1))
        return false;
    if (v != 0 && v != 7)
        v = dotted(x, y, v); // a gray, uncovered by the head
    return v != is;
}

// Works out which pixels turn black or white to get from what the panel shows to the
// composed frame, and notes them as shown. On the device they go into the library's 1-bit
// buffers: black before for those turning white, black after for those turning black, all
// others the same in both. (Read in the buffers' own order, eight pixels at a time:
// they're in slow external memory, and nearly everything is unchanged.)
void collectChanges()
{
#if K2_DEVICE
    const size_t bitBytes = E_INK_WIDTH * E_INK_HEIGHT / 8;
    memset(display.DMemoryNew, 0, bitBytes);
    memset(display._partial, 0, bitBytes);
    const uint32_t *frame = (const uint32_t *)grayBuffer(), *shown = (const uint32_t *)onPanel;
    for (size_t w = 0; w < GRAY_BYTES / 4; w++)
    {
        if (frame[w] == shown[w])
            continue;
        for (size_t i = w * 4; i < w * 4 + 4; i++)
        {
            uint8_t want = grayBuffer()[i], is = onPanel[i];
            for (int half = 0; half < 2; half++)
            {
                uint8_t v = half ? want & 0x0F : want >> 4, old = half ? is & 0x0F : is >> 4;
                if (v == old)
                    continue;
                int px = (i % (E_INK_WIDTH / 2)) * 2 + half, py = i / (E_INK_WIDTH / 2), x = px, y = py;
                toScreen(x, y);
                if (!changeTo(x, y, old, v))
                    continue;
                (v ? display.DMemoryNew : display._partial)[E_INK_WIDTH / 8 * py + px / 8] |= 1 << (px % 8);
                gsetIn(onPanel, x, y, v);
            }
        }
    }
#else
    for (int y = 0; y < E_INK_HEIGHT; y++)
        for (int x = 0; x < E_INK_WIDTH; x++)
        {
            uint8_t v = gget(x, y), old = ggetIn(onPanel, x, y);
            if (v != old && changeTo(x, y, old, v))
                gsetIn(onPanel, x, y, v);
        }
#endif
}
} // namespace

bool kompis2GrayOnPanel()
{
    return grayOnPanel;
}

void kompis2Left()
{
    grayOnPanel = false;
}

void kompis2Draw(bool full, bool nightScreen, bool tickled)
{
    if (!ensureBuffers())
        return;
    display.rtc.getRtcData();
    LayoutOff off;

    Light light = lightNow(nightScreen);
    bool uiNight = light == LIGHT_NIGHT;
    const UiColors &ui = uiNight ? UI_NIGHT : UI_DAY;
    WeatherCond cond = weatherCondition();
    bool hasTemp = weatherHasData();
    uint8_t moon = moonPhase();
    ExpressionId expr = expressionFor(light, cond, tickled, nightScreen);
    // A special day: Kompis is awake and talks about it, dawn and dusk too, not at night.
    const SpecialToday &special = greetingToday();
    bool talks = special.lines && light != LIGHT_NIGHT;
    int line = talks ? greetingLine(tickled) : 0;
    if (talks && !tickled)
        expr = expressionFor(special.mood);
    AVATAR_X0 = talks ? BUBBLE_X0 - 6 : 140, AVATAR_X1 = talks ? 580 : 460;

    SceneKey key;
    memset(&key, 0, sizeof(key)); // (padding too: keys are compared with memcmp)
    key.light = light;
    key.cond = cond;
    key.moon = light == LIGHT_NIGHT ? moon : 0;
    key.expr = expr;
    key.battery = batteryIcon();
    key.character = character;
    key.night = nightScreen;
    key.dev = devMode;
    key.special = talks;
    key.hat = talks && special.partyHat;
    key.line = line;
    key.temp = hasTemp ? weatherTemperature() : INT16_MIN;
    key.dayOfYear = display.rtc.getMonth() * 32 + display.rtc.getDay();
    if (alarmEnabled)
        snprintf(key.alarm, sizeof(key.alarm), "%02d:%02d", alarmHour, alarmMinute);
    else
        snprintf(key.alarm, sizeof(key.alarm), "%s", tr(S_COMMON_OFF_TILE));
    // A change of expression never waits for, or sets off, a gray refresh: the next minute does.
    bool newExpression = key.expr != shownKey.expr || key.line != shownKey.line;
    bool gray = full || !grayOnPanel || !key.sameScene(shownKey) ||
                (bandUpdates >= BAND_UPDATES_BEFORE_GRAY && !newExpression);

    // Compose in eight grays. The scenery is kept from one draw to the next.
    unsigned long started = millis();
    display.selectDisplayMode(INKPLATE_3BIT);
    display.clearDisplay();
    static int composedScene = -1;
    int scene = light << 16 | cond << 8 | key.moon;
    if (scene != composedScene)
        composeScenery(light, cond, moon);
    composedScene = scene;
    scaleUp();
    if (talks)
    {
        drawSpeech(special.line[line]);
        drawAvatar(expr, TALK_X, TALK_Y);
        if (special.partyHat)
            drawPartyHat(TALK_X + 198, TALK_Y + 63);
    }
    else
        drawAvatar(expr, 150, headY(expr));

    // The plates.
    const Layer *U = UI[uiNight ? 1 : 0];
    uiLayer(U[U_CHROME_WEATHER], 30, 453);
    uiLayer(U[weatherIcon(cond, light)], 30 + 12, 453 + 27);
    {
        // No reading yet: "--°" in the temperature's place, about as wide as two digits.
        char t[8];
        if (hasTemp)
            snprintf(t, sizeof(t), "%d\xC2\xB0", weatherTemperature());
        else
            snprintf(t, sizeof(t), "--\xC2\xB0");
        textInBox(FONT_TEMP, t, 30 + 62, 453 + 9, 80, 87, ui.ink, ui.ink);
    }
    uiLayer(U[U_CHROME_ALARM], 189, 453);
    uiLayer(U[alarmEnabled ? U_ICON_BELL : U_ICON_BELLOFF], 189 + 24, 453 + 28);
    textInBox(FONT_ALARM, key.alarm, 189 + 76, 453 + 20, 163, 63, ui.ink, ui.ink);
    uiLayer(U[U_CHROME_MENU], 456, 453);
    uiLayer(U[U_ICON_MENU], 456 + 33, 453 + 30);
    if (devMode)
    {
        // Developer mode: the bug in the battery's place, a black plate the battery's size
        // with the bug in white; it opens the developer tools.
        fillRoundRectF(474, 36, 96, 45, 12, 0);
        iconBug(474 + 48, 36 + 22, 34, 7);
        addTarget(T_ADV_DEV_TOOLS, 474 - 8, 36 - 12, 96 + 16, 45 + 24); // a little more to aim at
    }
    else
    {
        int b = batteryUi(batteryIcon());
        if (b >= 0)
            uiLayer(U[b], 474, 36);
    }

    // The date and the time, white with a black outline and a shadow.
    char date[40];
    snprintf(date, sizeof(date), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthShortName(display.rtc.getMonth()));
    capitalizeFirst(date);
    textInBox(FONT_DATE, date, 165, 30, 270, 60, ui.clockInk, ui.clockOutline, ui.clockShadow, 6);
    char time[8];
    snprintf(time, sizeof(time), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
    textInBox(FONT_TIME, time, 30, 70, 540, 153, ui.clockInk, ui.clockOutline, ui.clockShadow, 6);

    bandToBlackWhite();

    // Tap targets: the plates and the character.
    addTarget(T_ALARM_CARD, 189, 453, 255, 111);
    addTarget(T_GEAR, 456, 453, 114, 111);
    if (!nightScreen)
        addTarget(T_KOMPIS_AVATAR, talks ? BUBBLE_X0 : 150, talks ? BUBBLE_Y0 : 150, talks ? 540 : 300, talks ? 213 : 300);

    unsigned long composed = millis();
    if (gray)
    {
        display.display(); // the full 3-bit refresh
        memcpy(onPanel, grayBuffer(), GRAY_BYTES);
        bandUpdates = 0;
        display.selectDisplayMode(INKPLATE_1BIT); // (the simulator's panel keeps the picture)
    }
    else
    {
        collectChanges();
#if K2_DEVICE
        display.selectDisplayMode(INKPLATE_1BIT);
        display._blockPartial = 0;
        composed = millis();
        display.partialUpdate(true, false);
#else
        // The simulator: the same pixels change, the rest stays as it was.
        memcpy(grayBuffer(), onPanel, GRAY_BYTES);
        display.partialUpdate();
        display.selectDisplayMode(INKPLATE_1BIT); // (clears its frame; the panel keeps the picture)
#endif
        bandUpdates++;
    }
    grayOnPanel = true;
    shownKey = key;
    extern unsigned long screenUpdates; // tap handling looks at it to tell that the tap redrew
    screenUpdates++;
    Serial.printf("Kompis v2: %s (light %d, weather %d, expression %d%s), %lu + %lu ms\n", gray ? "gray refresh" : newExpression ? "expression update" : "band update",
                  light, cond, expr, devMode ? ", developer mode" : "", composed - started, millis() - composed);
}
