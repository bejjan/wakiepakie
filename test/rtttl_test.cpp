// Host test for the RTTTL parser:
//   c++ -std=c++17 -iquote src test/rtttl_test.cpp src/rtttl.cpp src/tunes.cpp -o build/rtttl_test && build/rtttl_test
#include "rtttl.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Step buf[600];

static int sounding(int n, uint16_t *lo, uint16_t *hi)
{
    int notes = 0;
    *lo = 65535;
    *hi = 0;
    for (int i = 0; i < n; i++)
        if (buf[i].hz)
        {
            notes++;
            if (buf[i].hz < *lo) *lo = buf[i].hz;
            if (buf[i].hz > *hi) *hi = buf[i].hz;
        }
    return notes;
}

int main()
{
    RtttlInfo info;
    uint16_t lo, hi;

    // Basics: defaults, lengths, dots, sharps, rests, explicit octaves.
    int n = parseRtttl("Test:d=4,o=5,b=60:a,8a,a.,p,c#6,2a.5", buf, 600, &info);
    assert(n > 0);
    assert(strcmp(info.name, "Test") == 0);
    assert(info.notes == 6);
    assert(info.octaveShift == 0); // a5 (880 Hz) to c#6 already fit the buzzer

    // A quarter at 60 bpm is 1000 ms: note + gap add up to it.
    n = parseRtttl("Q:d=4,o=6,b=60:a", buf, 600, &info);
    assert(n == 2 && buf[0].hz == 1760 && buf[0].ms + buf[1].ms == 1000 && buf[1].hz == 0);
    // Dotted half = 3000 ms, dot before or after the octave.
    parseRtttl("D:d=4,o=6,b=60:2a.", buf, 600, &info);
    assert(info.totalMs == 3000);
    parseRtttl("D:d=4,o=6,b=60:2a.6", buf, 600, &info);
    assert(info.totalMs == 3000);
    // Low tunes are moved up into range by whole octaves.
    parseRtttl("Low:d=4,o=4,b=120:c,e,g", buf, 600, &info);
    assert(info.octaveShift == 2 && info.fits);
    // Garbage is rejected.
    assert(parseRtttl("nonsense", buf, 600, &info) == -1);
    assert(parseRtttl("x:d=4:z", buf, 600, &info) == -1);
    // Output never overflows.
    assert(parseRtttl(BUILTIN_TUNES[0], buf, 7, &info) <= 7);

    for (int i = 0; i < BUILTIN_TUNE_COUNT; i++)
    {
        n = parseRtttl(BUILTIN_TUNES[i], buf, 600, &info);
        assert(n > 0);
        int notes = sounding(n, &lo, &hi);
        printf("%-20s %3d notes  %5.1f s  shift %+d  %4u-%4u Hz  %s\n", info.name, notes, info.totalMs / 1000.0,
               info.octaveShift, lo, hi, info.fits ? "" : "(too wide, low notes capped)");
        assert(info.fits && lo >= BUZZER_MIN_HZ && hi <= BUZZER_MAX_HZ);
    }
    printf("rtttl tests passed\n");
}
