#include "ui.h"

#include "app.h"

// ---- Tap targets -------------------------------------------------------------

static Target targets[MAX_TARGETS];
static int targetCount = 0;

void clearTargets()
{
    targetCount = 0;
}

void addTarget(uint8_t id, int16_t x, int16_t y, int16_t w, int16_t h, bool repeat)
{
    if (targetCount < MAX_TARGETS)
        targets[targetCount++] = {x, y, w, h, id, repeat};
    else
        Serial.printf("WARN too many tap targets: %d dropped\n", id);
}

// How far a tap is from a target. One beside the panel's edge reaches all the way there: nothing
// else is in between, and that's where taps are least exact.
static int distanceTo(Target t, int x, int y)
{
    const int EDGE = 36, SIZE = 600;
    if (t.x <= EDGE)
        t.w += t.x, t.x = 0;
    if (t.y <= EDGE)
        t.h += t.y, t.y = 0;
    if (t.x + t.w >= SIZE - EDGE)
        t.w = SIZE - t.x;
    if (t.y + t.h >= SIZE - EDGE)
        t.h = SIZE - t.y;
    int dx = x < t.x ? t.x - x : (x >= t.x + t.w ? x - (t.x + t.w - 1) : 0);
    int dy = y < t.y ? t.y - y : (y >= t.y + t.h ? y - (t.y + t.h - 1) : 0);
    return dx > dy ? dx : dy;
}

const Target *targetAt(int16_t x, int16_t y, int16_t slop)
{
    const Target *best = nullptr;
    int bestDistance = 1 << 30;
    for (int i = 0; i < targetCount; i++)
    {
        int d = distanceTo(targets[i], x, y);
        if (d <= slop && d < bestDistance)
        {
            best = &targets[i];
            bestDistance = d;
        }
    }
    return best;
}

const Target *targetList(int *count)
{
    *count = targetCount;
    return targets;
}

// Fast fills (framedump.cpp writes straight into the frame buffer; the
// simulator has no frame buffer of that kind and falls back to GFX).
__attribute__((weak)) bool fastFill(int16_t, int16_t, int16_t, int16_t, uint16_t)
{
    return false;
}

void fillRectF(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (w <= 0 || h <= 0)
        return;
    if (!fastFill(x, y, w, h, color))
        display.fillRect(x, y, w, h, color);
}
