#include "swings.h"

#include <math.h>

// Fast enough to be a swing. Below that it's being picked up, tapped, or carried around.
static const float TURN_FAST = 100, MOVE_FAST = 0.6f; // degrees a second; g
static const float OTHER_WAY = 0.3f;                  // of that, in the other direction: it has turned round
static const uint32_t GAP_MS = 100;                   // between two swings, at least
static const uint32_t PAUSE_MS = 600;                 // after this they no longer belong together
static const float FORGET_MS = 1000, REST_MS = 700;

bool swingFound(SwingFinder &f, uint32_t now, const float turn[3], const float move[3], Swing *swing)
{
    if (!f.started)
    {
        f = {};
        f.started = true;
        f.sampledAt = f.lastAt = now;
        for (int i = 0; i < 3; i++)
            f.rest[i] = move[i];
    }
    const float passed = now - f.sampledAt;
    f.sampledAt = now;

    float v[6]; // 1: just fast enough
    for (int i = 0; i < 3; i++)
    {
        f.rest[i] += (move[i] - f.rest[i]) * fminf(passed / REST_MS, 1);
        v[i] = turn[i] / TURN_FAST;
        v[i + 3] = (move[i] - f.rest[i]) / MOVE_FAST;
    }
    f.speed = fmaxf(f.speed, sqrtf(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2]));

    // Only one movement is followed, the largest: they don't turn round at the same moment, so
    // together they'd make two swings of one.
    int largest = 0;
    for (int i = 0; i < 6; i++)
    {
        f.most[i] = fmaxf(fabsf(v[i]), f.most[i] * expf(-passed / FORGET_MS));
        if (f.most[i] > f.most[largest])
            largest = i;
    }
    if (f.most[largest] > 1.5f * f.most[f.along])
        f.along = largest, f.going = 0;

    const float is = v[f.along];
    const bool found = f.going && is * f.going < -OTHER_WAY && now - f.lastAt >= GAP_MS;
    if (found)
    {
        const bool more = f.side && now - f.lastAt < PAUSE_MS;
        f.side = more ? -f.side : -f.going; // every other one, even if another movement took over
        *swing = {f.side, f.speed, f.along};
        f.lastAt = now;
        f.going = 0;
        f.speed = 0;
    }
    if (fabsf(is) >= 1)
        f.going = is > 0 ? 1 : -1;
    return found;
}
