// The Kompis weather skies (design Update 40), drawn in code rather than
// stored as bitmaps: a 4x4 Bayer sky with white shapes outlined in black.
// A port of the design's art/weather_skies/weather_sky.py, same coordinates;
// the PNGs next to it are the reference. Final coordinates (600 x 600).
//
// The generator outlines a shape by drawing it black and then its 9 px erosion
// white. Here each part (circle or rectangle) is drawn black, then again 4 px
// smaller in white, which gives the same 4 px outline.

#include "screens.h"
#include "weather.h"

#include <math.h>

namespace
{
const int N = 600;

// One part of a shape: a circle (r > 0) or a rectangle x0,y0 - x1,y1 inclusive (r == 0).
struct Part
{
    int16_t a, b, c, d; // circle: cx, cy, r, unused; rectangle: x0, y0, x1, y1
    bool circle;
};

void fillPart(const Part &p, int inset, uint16_t color)
{
    if (p.circle)
    {
        if (p.c - inset > 0)
            display.fillCircle(p.a, p.b, p.c - inset, color);
    }
    else if (p.c - p.a - 2 * inset >= 0 && p.d - p.b - 2 * inset >= 0)
        fillRectF(p.a + inset, p.b + inset, p.c - p.a + 1 - 2 * inset, p.d - p.b + 1 - 2 * inset, color);
}

// A white shape with a 4 px black outline (the generator's stamp()).
void stamp(const Part *parts, int count)
{
    for (int i = 0; i < count; i++)
        fillPart(parts[i], 0, BLACK);
    for (int i = 0; i < count; i++)
        fillPart(parts[i], 4, WHITE);
}

Part circle(int cx, int cy, int r) { return Part{(int16_t)cx, (int16_t)cy, (int16_t)r, 0, true}; }
Part rect(int x0, int y0, int x1, int y1) { return Part{(int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, false}; }

// A puffy cloud w px wide; x, y = its left and bottom.
void cloud(int x, int y, int w)
{
    double s = w / 130.0;
    Part parts[] = {rect(x + (int)(14 * s), y - (int)(30 * s), x + (int)(116 * s), y),
                    circle(x + (int)(30 * s), y - (int)(28 * s), (int)(28 * s)),
                    circle(x + (int)(62 * s), y - (int)(44 * s), (int)(36 * s)),
                    circle(x + (int)(98 * s), y - (int)(30 * s), (int)(30 * s))};
    stamp(parts, 4);
}

// The cloud ceiling along the top, its puffy bottom edge at `bottom`.
void ceiling(int bottom)
{
    static const int16_t XS[] = {-10, 52, 118, 176, 246, 312, 372, 440, 500, 566, 620};
    static const int16_t RS[] = {40, 30, 44, 32, 40, 30, 46, 34, 42, 30, 40};
    Part parts[12];
    parts[0] = rect(-10, -10, N + 10, bottom - 34);
    for (int i = 0; i < 11; i++)
        parts[i + 1] = circle(XS[i], bottom - RS[i], RS[i]);
    stamp(parts, 12);
}

// The snowbank behind the alarm pill, its puffy top edge at about `top`.
void snowbank(int top)
{
    Part parts[11];
    int n = 0;
    parts[n++] = rect(-10, top + 20, N + 10, N + 10);
    for (int x = 0; x < N + 70; x += 70)
        parts[n++] = circle(x, top + 30, 34 + ((x / 70) % 2 ? 10 : 0));
    stamp(parts, n);
}

void sun(int cx, int cy, int r)
{
    for (int i = 0; i < 8; i++)
    {
        float t = i * (float)M_PI / 4;
        float x0 = cx + (r + 10) * cosf(t), y0 = cy + (r + 10) * sinf(t);
        float x1 = cx + (r + 26) * cosf(t), y1 = cy + (r + 26) * sinf(t);
        fillThickLine(x0, y0, x1, y1, 9, BLACK);
        display.fillCircle(lroundf(x0), lroundf(y0), 4, BLACK); // round ends
        display.fillCircle(lroundf(x1), lroundf(y1), 4, BLACK);
    }
    display.fillCircle(cx, cy, r + 4, BLACK);
    display.fillCircle(cx, cy, r, WHITE);
}

// White rain streaks with a black halo, slanting left as they fall.
void rain(const int16_t (*pts)[2], int count)
{
    for (int i = 0; i < count; i++)
    {
        int x = pts[i][0], y = pts[i][1];
        fillThickLine(x, y, x - 7, y + 24, 9, BLACK);
        fillThickLine(x, y, x - 7, y + 24, 4, WHITE);
        display.fillCircle(x, y, 2, WHITE);
        display.fillCircle(x - 7, y + 24, 2, WHITE);
    }
}

// Round white flakes with a black ring.
void flakes(const int16_t (*pts)[3], int count)
{
    for (int i = 0; i < count; i++)
    {
        int r = pts[i][2] + 3;
        display.fillCircle(pts[i][0], pts[i][1], r + 2, BLACK);
        display.fillCircle(pts[i][0], pts[i][1], r, WHITE);
    }
}
} // namespace

void drawWeatherSky(WeatherMood m)
{
    if (m == WEATHER_NONE)
        return;
    LayoutOff off;
    switch (m)
    {
    case WEATHER_SUN:
        fillDither(0, 0, N, N, 2);
        sun(500, 262, 38);
        cloud(36, 440, 120);
        break;
    case WEATHER_CLOUDS:
        fillDither(0, 0, N, N, 4);
        ceiling(140);
        cloud(30, 300, 118);
        cloud(452, 430, 118);
        cloud(466, 318, 96);
        break;
    case WEATHER_RAIN:
    {
        static const int16_t DROPS[][2] = {{60, 178},  {110, 190}, {56, 236},  {118, 282}, {64, 330},  {112, 376},
                                           {60, 424},  {540, 200}, {494, 240}, {548, 286}, {490, 334}, {544, 380},
                                           {496, 428}, {200, 462}, {260, 474}, {340, 470}, {410, 460}};
        fillDither(0, 0, N, N, 6);
        ceiling(140);
        rain(DROPS, sizeof(DROPS) / sizeof(DROPS[0]));
        break;
    }
    case WEATHER_SNOW:
    {
        static const int16_t FLAKES[][3] = {{56, 182, 5},  {118, 196, 4}, {50, 250, 6},  {114, 300, 4}, {62, 356, 5},
                                            {120, 410, 4}, {546, 206, 6}, {494, 258, 4}, {550, 312, 5}, {488, 368, 4},
                                            {542, 420, 6}, {200, 456, 4}, {410, 452, 5}, {30, 214, 3},  {574, 262, 3}};
        fillDither(0, 0, N, N, 6);
        ceiling(140);
        snowbank(482);
        flakes(FLAKES, sizeof(FLAKES) / sizeof(FLAKES[0]));
        break;
    }
    default:
        break;
    }
}
