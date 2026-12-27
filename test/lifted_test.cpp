// c++ -std=c++17 -iquote src test/lifted_test.cpp src/lifted.cpp -o build/lifted_test && build/lifted_test
#include "lifted.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static const float LOOK_S = 1 / 13.0f;

// Looks at it from a jolt on, with g(t) as what it feels; how many looks it took, or 0 for no.
template <class F> static int judge(F g, float phase = 0)
{
    Lifted l = {};
    const float still[3] = {0, 0, 1};
    liftedRest(l, still);
    liftedJolt(l);
    for (int i = 0;; i++)
    {
        float v[3] = {0, 0, 1};
        g((i + phase) * LOOK_S, v);
        const LiftedAnswer a = liftedLook(l, v);
        if (a != LIFTED_WAIT)
        {
            assert(!l.judging);
            return a == LIFTED_YES ? l.looks : 0;
        }
        assert(i < LIFTED_LOOKS);
    }
}

int main()
{
    for (float phase = 0; phase < 1; phase += 0.05f)
    {
        // Footsteps: 80 mg at 5 to 25 Hz, that go on for as long as it looks.
        for (float hz = 5; hz <= 25; hz += 0.7f)
            assert(!judge([hz](float t, float *v) { v[2] += 0.08f * sinf(6.2832f * hz * t); }, phase));
        // A knock on the table: hard, but gone in a tenth of a second or so.
        for (float hz = 10; hz <= 40; hz += 1.3f)
            assert(!judge([hz](float t, float *v) { v[0] += 0.5f * expf(-t / 0.05f) * sinf(6.2832f * hz * t); }, phase));
        // Tilted by eight degrees in half a second, and held there.
        const int tilted = judge([](float t, float *v) {
            const float a = 8 / 57.3f * fminf(t / 0.5f, 1);
            v[0] = sinf(a), v[2] = cosf(a);
        }, phase);
        assert(tilted);
        // Lifted straight up by 15 cm in 0.6 s: faster, then slower.
        assert(judge([](float t, float *v) { v[2] += t < 0.6f ? 0.27f * sinf(6.2832f * t / 0.6f) : 0; }, phase));
        // Turned over: answered in the third look.
        assert(judge([](float, float *v) { v[2] = -1; }, phase) == LIFTED_AWAY);
    }
    // A jolt while it's being looked at doesn't start it over.
    Lifted l = {};
    const float g[3] = {0, 0, 1};
    liftedRest(l, g);
    liftedJolt(l);
    liftedLook(l, g);
    liftedJolt(l);
    assert(l.looks == 1);
    puts("lifted tests passed");
}
