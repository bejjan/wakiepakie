// Kompis v2 (design Update 49): the clock face as a pixel-art landscape in the
// panel's eight grays - sky, sun or moon, clouds, the city (Update 64: Umeå if
// that's where the clock is, or else Stockholm) and the weather - with the character on top, the time and date in the sky, and
// three plates at the bottom (weather, alarm, menu). It's both the day clock
// and the night screen while Kompis is the clock face.
//
// The hybrid refresh (decided with the design, tested on the device):
// - The whole screen is composed in 8 grays, then rows 0-230 (date, time,
//   battery, the top of the sky) are turned into black and white, each gray a
//   3x3 dot pattern on the art's 3 px grid (BAND_T / BAND_INK).
// - Another screen was showing, or the scene changed (light, weather, moon, city,
//   character, a special day): a full 3-bit refresh (about 1 s), as only that makes grays.
//   And to clear the shadows quick updates leave: once SHADOW_PIXELS have changed, and
//   nobody is there to see it.
// - Otherwise (the time, date, temperature, alarm, battery, or the character's
//   expression): only the pixels that change (and a plate's gray, see dotPlate()), as a
//   1-bit partial update (about 0.4 s). The library refuses partial updates in 3-bit mode,
//   but in 1-bit mode it only drives pixels whose bit differs between its two buffers, so
//   everything else is left the same in both and the grays there are never touched. The band
//   and the character are pure black and white; scenery that a moving head uncovers can't get
//   its gray back this way, so it gets the band's dot pattern until the next gray refresh.
// The library's automatic full refresh every N partials must stay off
// (setFullUpdateThreshold(0) in setup()), or it would wipe the grays.
//
// Everything is composed at its native 1/3 scale (it's all on the 3 px grid; pixel_pages.cpp
// has the layout, design Update 52), then scaled up.

#include "screens.h"
#include "battery.h"
#include "graypanel.h"
#include "greetings.h"
#include "light.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "characters.h"
#include "text.h"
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

bool kompis2InUmea()
{
    static const int UMEA = [] {
        int i = CITY_COUNT - 1;
        while (i >= 0 && strcmp(CITIES[i].name, "Umeå"))
            i--;
        return i;
    }();
    return cityIndex == UMEA;
}

namespace
{
const int N = 200; // native size
// What quick updates may change before a full refresh clears their shadows: about two hours of minutes.
const int SHADOW_PIXELS = 1000000;
const unsigned long ALONE_MS = 60000; // untouched this long, and the light is out: nobody is looking

enum Light : uint8_t
{
    LIGHT_DAY,
    LIGHT_DAWN,
    LIGHT_DUSK,
    LIGHT_NIGHT
};

uint8_t *native = nullptr;  // N x N gray indices: the scenery
uint8_t *scratch = nullptr; // one inflated layer
#if K2_DEVICE
tinfl_decompressor *inflator = nullptr;
#endif

bool grayOnPanel = false; // the panel shows a Kompis v2 frame (its grays below the band)
int turned = 0; // pixels changed by quick updates since the last full refresh
uint8_t *onPanel = nullptr; // what the panel shows, laid out as the gray buffer

// Everything but the time. The scene is what has grays in it: when that changes, the next draw is a full gray
// refresh. The rest is black and white.
struct SceneKey
{
    uint8_t light, cond, moon, expr, battery, character, night, dev;
    uint8_t alarmOn;
    uint8_t umea;           // which city is behind
    uint8_t special, hat, line; // a special day: Kompis talks (greetings.h)
    int16_t temp;
    uint16_t dayOfYear;
    char alarm[8];
    bool sameScene(SceneKey o) const
    {
        o.expr = expr, o.line = line, o.battery = battery, o.dev = dev, o.temp = temp;
        o.dayOfYear = dayOfYear, o.alarmOn = alarmOn;
        memcpy(o.alarm, alarm, sizeof(alarm));
        return memcmp(this, &o, sizeof(*this)) == 0;
    }
};
SceneKey shownKey;

bool ensureBuffers()
{
    static bool all = false;
    if (all || native) // (once: with a part missing it stays off)
        return all;
#if K2_DEVICE
    native = (uint8_t *)ps_malloc(N * N);
    scratch = (uint8_t *)ps_malloc(N * N);
    onPanel = (uint8_t *)ps_malloc(GRAY_BYTES);
    inflator = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor));
    return all = native && scratch && onPanel && inflator;
#else
    native = (uint8_t *)malloc(N * N);
    scratch = (uint8_t *)malloc(N * N);
    onPanel = (uint8_t *)malloc(GRAY_BYTES);
    return all = native && scratch && onPanel;
#endif
}

// What follows is drawn there instead of on native, until the end of the block.
struct DrawOn
{
    uint8_t *kept = native;
    explicit DrawOn(uint8_t *cells) { native = cells; }
    ~DrawOn() { native = kept; }
    DrawOn(const DrawOn &) = delete;
};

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
// roles to grays (the city and clouds), or nullptr for layers that store grays.
// Only what lands on the rows [top, bottom).
void nativeLayer(const Layer &l, int x, int y, const uint8_t *roles = nullptr, int top = 0, int bottom = N)
{
    const uint8_t *px = inflate(l);
    if (!px)
        return;
    for (int j = 0; j < l.h; j++)
    {
        int ny = y + j;
        if (ny < top || ny >= bottom)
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

void nativeLayer(LayerId id, int x, int y, const uint8_t *roles = nullptr, int top = 0, int bottom = N)
{
    nativeLayer(LAYERS[id], x, y, roles, top, bottom);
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

// The sky, with the stars.
void drawSky(Light light, WeatherCond cond)
{
    LayerId sky = light == LIGHT_DAWN    ? L_SKY_DAWN
                  : light == LIGHT_DUSK  ? L_SKY_DUSK
                  : light == LIGHT_NIGHT ? L_SKY_NIGHT
                  : overcast(cond)       ? L_SKY_OVERCAST
                                         : L_SKY_DAY;
    // The night sky a step darker than drawn (more contrast against the land; the user asked).
    static const uint8_t SKY_NIGHT[8] = {0, 0, 1, 2, 3, 4, 5, 6};
    nativeLayer(sky, 0, 0, light == LIGHT_NIGHT ? SKY_NIGHT : nullptr);
    if (light == LIGHT_NIGHT && !overcast(cond)) // behind clouds: no stars
        nativeLayer(L_WEATHER_STARS, 0, 0);
}

void cityLayer(CityLayerId id, const uint8_t *roles = nullptr, int city = kompis2InUmea())
{
    const CityLayer &l = CITY_LAYERS[city][id];
    nativeLayer(l.layer, l.x, l.y, roles);
}

// up: how much higher than on the clock face.
void drawClouds(Light light, WeatherCond cond, int up = 0)
{
    // The night's clouds are darker than drawn, so that the moon and the windows are what shines.
    static const uint8_t DARKER[8] = {0, 0, 1, 1, 1, 2, 3, 4};
    uint8_t cloud[8];
    for (int i = 0; i < 8; i++)
        cloud[i] = light == LIGHT_NIGHT ? DARKER[CLOUD_ROLES[light][i]] : CLOUD_ROLES[light][i];
    if (overcast(cond))
    {
        const bool snowy = cond == COND_SNOW;
        nativeLayer(L_ATMOSPHERE_CLOUD_BANK, 8, 77 - up, cloud);
        if (!snowy)
            nativeLayer(L_ATMOSPHERE_CLOUD_BANK, 109, 77 - up, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, snowy ? 132 : 70, (snowy ? 79 : 78) - up, cloud);
    }
    else if (light == LIGHT_NIGHT)
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 10, 90 - up, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 131, 105 - up, cloud);
    }
    else if (light == LIGHT_DAY && cond != COND_PARTLY)
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 10, 90 - up, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 140, 110 - up, cloud);
    }
    else if (light == LIGHT_DUSK)
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 10, 80 - up, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 132, 90 - up, cloud);
    }
    else // dawn, partly cloudy
    {
        nativeLayer(L_ATMOSPHERE_CLOUD_SMALL, 12, 79 - up, cloud);
        nativeLayer(L_ATMOSPHERE_CLOUD_MEDIUM, 132, 88 - up, cloud);
    }
}

// Behind the weather page's words and clothes (W1): the clouds at the top and what falls from them under
// them, the lightning beside the temperature, and fog and wind where there's room. A clear sky is empty.
void drawWeatherBehind(Light light, WeatherCond cond)
{
    const int UP = 58, UNDER = 45;
    if (overcast(cond) || cond == COND_PARTLY)
        drawClouds(light, cond, UP);
    if (cond == COND_RAIN || cond == COND_THUNDER)
        nativeLayer(L_WEATHER_RAIN, 0, 0, nullptr, UNDER);
    if (cond == COND_THUNDER)
        nativeLayer(L_WEATHER_LIGHTNING, 20, 3);
    else if (cond == COND_SNOW)
        nativeLayer(L_WEATHER_SNOWFALL, 0, 0, nullptr, UNDER);
    else if (cond == COND_FOG)
        nativeLayer(L_WEATHER_FOG, 0, -90);
    else if (cond == COND_WIND)
        for (int i = 0; i < 2; i++) // its topmost gust, on both sides
            nativeLayer(L_WEATHER_WIND, i * 132, i ? 4 : 12, nullptr, 0, 74);
}

void composeScenery(Light light, WeatherCond cond, uint8_t moon)
{

    drawSky(light, cond);

    // Sun and moon (scenes.json positions, in native px).
    if (light == LIGHT_NIGHT)
    {
        if (!overcast(cond)) // behind clouds: no moon
            nativeLayer(MOONS[moon], 146, 77);
    }
    else if (light == LIGHT_DAWN)
        nativeLayer(L_CELESTIAL_SUN_DISC, 74, 110);
    else if (light == LIGHT_DUSK)
        nativeLayer(L_CELESTIAL_SUN_DISC, 73, 115);
    else if (!overcast(cond))
        nativeLayer(L_CELESTIAL_SUN_WITH_RAYS, 139, 77);

    drawClouds(light, cond);

    // The city, its windows lit when it's getting dark.
    cityLayer(C_FAR, FAR_ROLES[light]);
    cityLayer(C_ART, TERRAIN_ROLES[light]);
    if (light == LIGHT_NIGHT)
        cityLayer(C_GLOW); // on the water
    if (light != LIGHT_DAY)
        cityLayer(C_EARLY);
    if (light == LIGHT_DUSK || light == LIGHT_NIGHT)
        cityLayer(C_LATE);
    if (cond == COND_SNOW)
        cityLayer(C_SNOW);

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

// The expression for the scene, and how far down its head sits (scenes.json).
ExpressionId expressionFor(Light light, WeatherCond cond, bool tickled, bool nightScreen)
{
    if (nightScreen)
        return nightAwake() ? EXPR_TIRED : EXPR_SLEEPING;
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

// The face is always in grays, in its own light, whatever the menu before it was drawn in.
void canvasFor(uint8_t light)
{
    pxPlain = false;
    pxNight = light == LIGHT_NIGHT;
}

// The weather, alarm and menu buttons, as in key; pxPressed is the one that's down.
void drawButtons(const SceneKey &key)
{
    canvasFor(key.light);
    char t[8] = "--°"; // no reading yet
    if (key.temp != INT16_MIN)
        snprintf(t, sizeof(t), "%d°", key.temp);
    pageHomeButtons(weatherIcon((WeatherCond)key.cond, pxNight), t, key.alarm, key.alarmOn);
}

int batteryUi(BatteryIcon b)
{
    switch (b)
    {
    case BATTERY_LOW: return U_BATTERY_LOW;
    case BATTERY_1: return U_BATTERY_25PCT;
    case BATTERY_2: return U_BATTERY_50PCT;
    case BATTERY_3: return U_BATTERY_75PCT;
    case BATTERY_4: return U_BATTERY_100PCT;
    default: return -1;
    }
}

// Rows 0 - BAND_ROWS-1 of the canvas, which is in the frame already, to black and white. (Column by
// column: those are the panel's rows, and the frame is in slow memory.)
void bandToBlackWhite()
{
    static_assert(BAND_ROWS % 3 == 0, "whole cells");
    for (int nx = 0; nx < N; nx++)
        for (int ny = 0; ny < BAND_ROWS / 3; ny++)
        {
            const uint8_t v = pxCanvas[ny * N + nx];
            for (int k = 0; k < 9 && v != 0 && v != 7; k++)
            {
                const int x = nx * 3 + k / 3, y = ny * 3 + k % 3;
                gset(x, y, grayDots(x, y, v));
            }
        }
}

// Where a 1-bit update may change something: the band, below it the character (and, on a
// special day, the speech bubble), and the buttons, which only change when pressed.
int AVATAR_X0 = 140, AVATAR_X1 = 460;
const int BUTTONS_Y0 = HOME_BUTTONS_Y * 3;

// A plate's text is about to change (cells x0 - x1): all of its gray becomes dots, as only a full refresh can
// make a gray, and dots just where the old text was would look like a stain.
void dotPlate(int x0, int x1)
{
    const int TOP = HOME_BUTTONS_Y, BOTTOM = HOME_BUTTONS_END;
    const uint8_t gray = pxCanvas[(TOP + 3) * N + (x0 + x1) / 2];
    for (int y = TOP * 3; y < BOTTOM * 3; y++)
        for (int x = x0 * 3; x < x1 * 3; x++)
            if (pxCanvas[y / 3 * N + x / 3] == gray)
                gset(x, y, grayDots(x, y, gray));
}

// The composed gray at screen (x, y), where the panel shows something else: true if it
// has to be driven, with v the black (0) or white (7) to drive it to.
inline bool changeTo(int x, int y, uint8_t is, uint8_t &v)
{
    if (y >= BAND_ROWS && y < BUTTONS_Y0 && (x < AVATAR_X0 || x >= AVATAR_X1))
        return false;
    if (v != 0 && v != 7)
        v = grayDots(x, y, v); // a gray, uncovered by the head
    return v != is;
}

// Works out which pixels turn black or white to get from what the panel shows to the
// composed frame, and notes them as shown. On the device they go into the library's 1-bit
// buffers: black before for those turning white, black after for those turning black, all
// others the same in both. (Read in the buffers' own order, eight pixels at a time:
// they're in slow external memory, and nearly everything is unchanged.)
// Returns how many.
int collectChanges()
{
    int changed = 0;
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
                changed++;
            }
        }
    }
#else
    for (int y = 0; y < E_INK_HEIGHT; y++)
        for (int x = 0; x < E_INK_WIDTH; x++)
        {
            uint8_t v = gget(x, y), old = ggetIn(onPanel, x, y);
            if (v != old && changeTo(x, y, old, v))
            {
                gsetIn(onPanel, x, y, v);
                changed++;
            }
        }
#endif
    return changed;
}
} // namespace

// A gray as black or white: a 3x3 dot pattern on the art's grid.
uint8_t grayDots(int x, int y, uint8_t gray)
{
    return BAND_T[y % 3][x % 3] < BAND_INK[gray & 7] ? 0 : 7;
}

// The scenery on native, kept from one draw to the next.
static void keepScenery(Light light, WeatherCond cond, uint8_t moon)
{
    static int composedScene = -1;
    int scene = kompis2InUmea() << 24 | light << 16 | cond << 8 | (light == LIGHT_NIGHT ? moon : 0);
    if (scene != composedScene)
        composeScenery(light, cond, moon);
    composedScene = scene;
}

bool kompis2Scenery(uint8_t *cells, bool nightScreen)
{
    if (!ensureBuffers())
        return false;
    display.rtc.getRtcData();
    keepScenery(lightNow(nightScreen), weatherCondition(), moonPhase());
    memcpy(cells, native, N * N);
    return true;
}

bool kompis2MenuScenery(uint8_t *cells, bool weather, uint8_t cond, bool falling)
{
    if (!ensureBuffers())
        return false;
    Light light = weather ? lightNow(false) : LIGHT_DAY;
    DrawOn other(cells); // the clock face's own scenery stays as it is
    drawSky(light, (WeatherCond)cond);
    if (falling)
        drawWeatherBehind(light, (WeatherCond)cond);
    cityLayer(C_FAR, FAR_ROLES[light]);
    nativeLayer(L_FRAME_ORNAMENTAL_BORDER, 0, 0);
    return true;
}

// The gift page's (design Update 99): Stockholm, as no city is chosen yet, without clouds, and with the
// moon and the sun out of the way of the heads.
bool kompis2TitleScenery(uint8_t *cells, bool night)
{
    if (!ensureBuffers())
        return false;
    const Light light = night ? LIGHT_NIGHT : LIGHT_DAY;
    const int STOCKHOLM = 0, WAXING_CRESCENT = 1;
    DrawOn other(cells);
    drawSky(light, COND_SUNNY);
    if (night)
        nativeLayer(MOONS[WAXING_CRESCENT], 158, 17);
    else
        nativeLayer(L_CELESTIAL_SUN_WITH_RAYS, 152, 8);
    cityLayer(C_FAR, FAR_ROLES[light], STOCKHOLM);
    cityLayer(C_ART, TERRAIN_ROLES[light], STOCKHOLM);
    if (night)
        for (CityLayerId lit : {C_GLOW, C_EARLY, C_LATE})
            cityLayer(lit, nullptr, STOCKHOLM);
    nativeLayer(L_FRAME_ORNAMENTAL_BORDER, 0, 0);
    return true;
}

bool kompis2GameTitle(uint8_t *cells, int game, bool english)
{
    if (!ensureBuffers())
        return false;
    const GameTitleParts &t = GAME_TITLES[game];
    DrawOn other(cells);
    nativeLayer(t.scene.layer, t.scene.x, t.scene.y);
    if (english && t.english.layer.z)
        nativeLayer(t.english.layer, t.english.x, t.english.y);
    nativeLayer(L_FRAME_ORNAMENTAL_BORDER, 0, 0);
    for (const CityLayer &c : {t.logo[english], t.line[english]})
        nativeLayer(c.layer, c.x, c.y);
    return true;
}

bool kompis2Frame(uint8_t *cells)
{
    if (!ensureBuffers())
        return false;
    DrawOn other(cells);
    nativeLayer(L_FRAME_ORNAMENTAL_BORDER, 0, 0);
    return true;
}

bool kompis2LineFrame(uint8_t *cells, uint8_t paper, uint8_t ink)
{
    memset(cells, 0, N * N);
    if (!kompis2Frame(cells))
        return false;
    for (int i = 0; i < N * N; i++)
        cells[i] = cells[i] == 7 ? ink : paper; // the white line in it
    return true;
}

void kompis2Left()
{
    grayOnPanel = false;
}

// The composed frame as a quick 1-bit update: only what differs from what's shown.
static int sendChanges(bool powered, bool leaveOn)
{
    int changed = collectChanges();
    turned += changed;
#if K2_DEVICE
    display.selectDisplayMode(INKPLATE_1BIT);
    display._blockPartial = 0;
    if (powered && changed)
        display.partialUpdate(true, leaveOn);
#else
    // The simulator: the same pixels change, the rest stays as it was.
    memcpy(grayBuffer(), onPanel, GRAY_BYTES);
    display.partialUpdate(true, leaveOn);
    display.selectDisplayMode(INKPLATE_1BIT); // (clears its frame; the panel keeps the picture)
#endif
    return changed;
}

// Shows a button pressed, at once: nothing else is drawn. The panel stays powered, as what
// the tap does follows right away. False if it isn't one of the buttons.
bool kompis2Press(uint8_t id)
{
    if (!grayOnPanel || (id != T_WEATHER_CARD && id != T_ALARM_CARD && id != T_GEAR))
        return false;
    unsigned long started = millis();
    display.selectDisplayMode(INKPLATE_3BIT);
    memcpy(grayBuffer(), onPanel, GRAY_BYTES);
    // On cells of their own, then on top of what's shown.
    const int TOP = HOME_BUTTONS_Y, BOTTOM = HOME_BUTTONS_END;
    const uint8_t NOTHING = 255;
    memset(pxCanvas + TOP * N, NOTHING, (BOTTOM - TOP) * N);
    pxPressed = id;
    drawButtons(shownKey); // (adds the tap targets again: the next draw starts them over)
    pxPressed = 0;
    for (int y = TOP * 3; y < BOTTOM * 3; y++)
        for (int x = 0; x < E_INK_WIDTH; x++)
        {
            uint8_t v = pxCanvas[y / 3 * N + x / 3];
            // Only the pressed one's cells: the others may be shown as they are.
            if (v == 0 || v == 7)
                gset(x, y, v);
        }
    int changed = sendChanges(panelPowerUp(), true);
    Serial.printf("Kompis v2: button pressed, %d pixels, %lu ms\n", changed, millis() - started);
    return true;
}

void kompis2Draw(bool full, bool nightScreen, bool tickled)
{
    if (!ensureBuffers() || !pxAllocate())
        return;
    display.rtc.getRtcData();

    Light light = lightNow(nightScreen);
    bool uiNight = light == LIGHT_NIGHT;
    WeatherCond cond = weatherCondition();
    uint8_t moon = moonPhase();
    ExpressionId expr = expressionFor(light, cond, tickled, nightScreen);
    // A special day: Kompis is awake and talks about it, dawn and dusk too, not at night.
    const SpecialToday &special = greetingToday();
    bool talks = special.lines && light != LIGHT_NIGHT;
    int line = talks ? greetingLine(tickled) : 0;
    DayMood mood = tickled ? MOOD_LAUGH : special.mood;
    AVATAR_X0 = talks ? 24 : 140, AVATAR_X1 = talks ? 573 : 460;

    SceneKey key;
    memset(&key, 0, sizeof(key)); // (padding too: keys are compared with memcmp)
    key.light = light;
    key.cond = cond;
    key.moon = light == LIGHT_NIGHT ? moon : 0;
    key.expr = talks ? 100 + mood : expr; // (any numbers the expressions don't have)
    key.battery = batteryIcon();
    key.character = character;
    key.umea = kompis2InUmea();
    key.night = nightScreen;
    key.dev = devMode;
    key.special = talks;
    key.hat = talks ? special.hat : HAT_NONE;
    key.line = line;
    key.temp = weatherHasData() ? weatherTemperature() : INT16_MIN;
    key.dayOfYear = display.rtc.getMonth() * 32 + display.rtc.getDay();
    key.alarmOn = nextAlarmText(key.alarm, sizeof(key.alarm));
    const bool newExpression = key.expr != shownKey.expr || key.line != shownKey.line;
    const char *why = full                       ? "asked for"
                      : !grayOnPanel             ? "another screen was showing"
                      : !key.sameScene(shownKey) ? "the scene changed"
                      : turned >= SHADOW_PIXELS && !newExpression && !lightIsUp() && millis() - lastInteraction > ALONE_MS
                          ? "shadows"
                          : nullptr;
    const bool gray = why;

    // Compose in eight grays. The scenery is kept from one draw to the next.
    unsigned long started = millis();
    display.selectDisplayMode(INKPLATE_3BIT);
    keepScenery(light, cond, moon);
    // Everything is on the art's grid, over a copy of the scenery.
    memcpy(pxCanvas, native, N * N);
    canvasFor(light);
    // A short weekday if the date would reach the battery ("Wed 30 Nov"), with or without one there.
    char date[40];
    for (auto weekday : {weekdayName, weekdayShortName})
    {
        snprintf(date, sizeof(date), "%s %d %s", weekday(display.rtc.getWeekday()), display.rtc.getDay(),
                 monthShortName(display.rtc.getMonth()));
        capitalizeFirst(date);
        if (pxTextWidth(PX_LABEL, date) <= HOME_DATE_MAX)
            break;
    }
    char time[8];
    snprintf(time, sizeof(time), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
    pageHomeClock(date, time);
    if (talks)
        pageSpecial(character, mood, special.hat, special.line[line]);
    else
        pageHomeHead(character, expr);
    drawButtons(key);
    if (devMode)
    {
        // Developer mode: the bug in the battery's place, a black plate the battery's size
        // with the bug in white; it opens the developer tools.
        pxBox(157, 9, 32, 15, 0, 3);
        pxIcon(IC_BUG, 173, 16.5f, 7);
        addTarget(T_ADV_DEV_TOOLS, 471 - 8, 27 - 12, 96 + 16, 45 + 24); // a little more to aim at
    }
    else if (const int b = batteryUi(batteryIcon()); b >= 0)
    {
        DrawOn canvas(pxCanvas);
        nativeLayer(UI[uiNight ? 1 : 0][b], 157, 9);
    }
    grayFromCells(pxCanvas);
    bandToBlackWhite();

    // The character can be tapped too (the buttons have added their own targets).
    if (nightScreen)
        addTarget(T_KOMPIS_AVATAR, 150, 180, 300, 260);
    else
        addTarget(T_KOMPIS_AVATAR, talks ? 27 : 150, talks ? 231 : 150, talks ? 546 : 300, talks ? 222 : 300);

    unsigned long composed = millis();
    int changed = 0;
    bool powered = panelPowerUp();
    if (gray)
    {
        if (powered)
            pxFullRefresh();
        memcpy(onPanel, grayBuffer(), GRAY_BYTES);
        turned = 0;
        display.selectDisplayMode(INKPLATE_1BIT); // (the simulator's panel keeps the picture)
    }
    else
    {
        composed = millis();
        if (key.temp != shownKey.temp)
            dotPlate(10, 63);
        if (key.alarmOn != shownKey.alarmOn || strcmp(key.alarm, shownKey.alarm))
            dotPlate(66, 151);
        changed = sendChanges(powered, false);
    }
    grayOnPanel = powered; // (it failed: a gray refresh next time)
    pxLeft();
    shownKey = key;
    extern unsigned long screenUpdates; // tap handling looks at it to tell that the tap redrew
    screenUpdates++;
    char what[48];
    if (gray)
        snprintf(what, sizeof(what), "gray refresh, %s", why);
    else
        snprintf(what, sizeof(what), "%s, %d pixels (%d in all)", newExpression ? "expression" : "update", changed, turned);
    Serial.printf("Kompis v2: %s (light %d, weather %d, expression %d%s), %lu + %lu ms\n", what, light, cond, expr,
                  devMode ? ", developer mode" : "", composed - started, millis() - composed);
}
