// Host tests for swings.cpp: a shaken clock, and one that is only picked up, tapped or beeping.
//   c++ -std=c++17 -iquote src test/swings_test.cpp src/swings.cpp -o build/swings_test && build/swings_test
#include "swings.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>

static float noise(float most) { return most * (rand() % 2001 - 1000) / 1000; }

struct Result
{
    int swings, same; // same: twice in a row to the same side
    float speed;
};

// movement(t, turn, move): what the sensor feels after t seconds, besides gravity along y. The clock
// stands still for half a second first.
static Result shake(float seconds, std::function<void(float, float *, float *)> movement, uint32_t start = 5000)
{
    SwingFinder f = {};
    Result r = {};
    int side = 0;
    for (uint32_t ms = 0; ms < 500 + seconds * 1000; ms += 9 + rand() % 3)
    {
        float turn[3] = {noise(4), noise(4), noise(4)}, move[3] = {noise(0.02f), 1 + noise(0.02f), noise(0.02f)};
        if (ms >= 500)
            movement((ms - 500) / 1000.0f, turn, move);
        Swing s;
        if (!swingFound(f, start + ms, turn, move, &s))
            continue;
        assert(s.side == 1 || s.side == -1);
        r.swings++;
        r.same += s.side == side;
        side = s.side;
        r.speed = fmaxf(r.speed, s.speed);
    }
    return r;
}

static float wave(float t, float hz, float shift = 0) { return sinf(2 * (float)M_PI * (hz * t + shift)); }

int main()
{
    const float SECONDS = 3;
    for (float hz : {1.0f, 1.5f, 2.0f, 3.0f, 4.0f})
        for (int axis = 0; axis < 3; axis++)
            for (float much : {1.5f, 3.0f, 6.0f})
            {
                const int expected = lroundf(2 * hz * SECONDS);
                auto check = [&](Result r, float shift = -1) {
                    if (abs(r.swings - expected) > 1 || r.same)
                        printf("%.1f Hz, axis %d, %.1f, shift %.2f: %d swings of %d, %d twice\n", hz, axis, much, shift, r.swings, expected, r.same);
                    assert(abs(r.swings - expected) <= 1 && !r.same);
                };
                // Turned to and fro, moved to and fro, and both, which don't turn round together.
                Result turned = shake(SECONDS, [&](float t, float *turn, float *) { turn[axis] += 100 * much * wave(t, hz); });
                check(turned);
                assert(fabsf(turned.speed - 100 * much) < 15);
                check(shake(SECONDS, [&](float t, float *, float *move) { move[axis] += 0.6f * much * wave(t, hz); }));
                for (float shift : {0.0f, 0.25f, 0.4f})
                    check(shake(SECONDS, [&](float t, float *turn, float *move) {
                        turn[axis] += 100 * much * wave(t, hz);
                        move[(axis + 1) % 3] += 0.6f * much * wave(t, hz, shift);
                    }), shift);
            }

    // The clock's time can go past 2^32 ms.
    assert(shake(3, [](float t, float *turn, float *) { turn[2] += 300 * wave(t, 2); }, 0xFFFFFFFF - 1500).swings >= 11);

    for (int i = 0; i < 300; i++)
    {
        // On the table, with its own sound shaking it a little.
        assert(!shake(2, [](float, float *turn, float *move) { turn[0] += noise(20), move[2] += noise(0.15f); }).swings);
        // Tapped: a knock that dies away.
        const float knock = 0.2f + noise(0.1f), ring = 20 + noise(10);
        assert(!shake(2, [&](float t, float *, float *move) {
                    if (t > 1)
                        move[2] += knock * wave(t, ring) * expf(-(t - 1) * 25);
                }).swings);
        // Picked up and tilted towards her, which ends a little too far: one at the most.
        const float tilt = 150 + noise(100), lift = 0.4f + noise(0.2f);
        assert(shake(3, [&](float t, float *turn, float *move) {
                   if (t > 1 && t < 1.6f)
                       turn[0] += tilt * wave(t - 1, 1 / 1.2f), move[1] += lift * wave(t - 1, 1 / 0.6f);
                   else if (t >= 1.6f && t < 1.9f)
                       turn[0] -= 45 * wave(t - 1.6f, 1 / 0.6f);
               }).swings <= 1);
    }
    puts("swings: all tests passed");
}
