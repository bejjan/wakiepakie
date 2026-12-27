// Host tests for outfit.cpp: what can be worn together in "Klä på", the dice, and what was saved.
//   c++ -std=c++17 -iquote src test/outfit_test.cpp src/outfit.cpp -o build/outfit_test && build/outfit_test
#include "outfit.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static bool same(const Outfit &o, Outfit expected) { return !memcmp(o.worn, expected.worn, SLOT_COUNT); }
static long below(long n) { return rand() % n; }

int main()
{
    // hat, glasses, scarf, mitts, top, legs, shoes
    Outfit o = {};
    outfitTap(o, SLOT_HAT, WORN_KEPS);
    assert(same(o, {{WORN_KEPS}}));
    outfitTap(o, SLOT_HAT, WORN_TOMTE); // instead of the other
    assert(same(o, {{WORN_TOMTE}}));
    outfitTap(o, SLOT_HAT, WORN_TOMTE); // off again
    assert(same(o, {{0}}));

    outfitTap(o, SLOT_GLASSES, 1), outfitTap(o, SLOT_SCARF, 1), outfitTap(o, SLOT_MITTS, 1); // all at once
    assert(same(o, {{0, 1, 1, 1}}));
    outfitTap(o, SLOT_SCARF, 1);
    assert(same(o, {{0, 1, 0, 1}}));

    // The overall has legs of its own.
    o = {};
    outfitTap(o, SLOT_LEGS, WORN_KJOL), outfitTap(o, SLOT_TOP, WORN_TROJA);
    assert(same(o, {{0, 0, 0, 0, WORN_TROJA, WORN_KJOL}}));
    outfitTap(o, SLOT_TOP, WORN_OVERALL);
    assert(same(o, {{0, 0, 0, 0, WORN_OVERALL}}));
    outfitTap(o, SLOT_LEGS, WORN_BYXOR);
    assert(same(o, {{0, 0, 0, 0, 0, WORN_BYXOR}}));
    outfitTap(o, SLOT_LEGS, WORN_BYXOR);
    assert(same(o, {{0}}));

    // The dice: every garment comes up, never half dressed, nothing under the overall.
    int seen[SLOT_COUNT][8] = {}, throws = 6000;
    for (int i = 0; i < throws; i++)
    {
        outfitDice(o, below);
        assert(o.worn[SLOT_TOP] || o.worn[SLOT_LEGS]);
        assert(o.worn[SLOT_TOP] != WORN_OVERALL || !o.worn[SLOT_LEGS]);
        for (int s = 0; s < SLOT_COUNT; s++)
        {
            assert(o.worn[s] < SLOT_CHOICES[s]);
            seen[s][o.worn[s]]++;
        }
    }
    for (int s = 0; s < SLOT_COUNT; s++)
        for (int g = 0; g < SLOT_CHOICES[s]; g++)
            assert(seen[s][g] > throws / 20);
    for (int s = SLOT_GLASSES; s <= SLOT_MITTS; s++) // one time in three
        assert(abs(seen[s][1] - throws / 3) < throws / 20);

    // Saved: as it was, and from the version with five slots (hat, extra, top, legs, shoes).
    const uint8_t now[] = {WORN_PARTY, 1, 0, 1, WORN_JACKA, WORN_SHORTS, WORN_STOVLAR};
    assert(outfitUnpack(o, now, sizeof(now)) && !memcmp(o.worn, now, sizeof(now)));
    const uint8_t scarf[] = {WORN_KRONA, 1, WORN_T_SHIRT, WORN_KJOL, WORN_KANGOR};
    assert(outfitUnpack(o, scarf, 5) && same(o, {{WORN_KRONA, 0, 1, 0, WORN_T_SHIRT, WORN_KJOL, WORN_KANGOR}}));
    const uint8_t mitts[] = {0, 2, 0, 0, 0}, glasses[] = {0, 3, 0, 0, 0};
    assert(outfitUnpack(o, mitts, 5) && same(o, {{0, 0, 0, 1}}));
    assert(outfitUnpack(o, glasses, 5) && same(o, {{0, 1}}));
    const uint8_t hidden[] = {0, 0, WORN_OVERALL, WORN_BYXOR, WORN_SKOR}; // under the overall
    assert(outfitUnpack(o, hidden, 5) && same(o, {{0, 0, 0, 0, WORN_OVERALL, 0, WORN_SKOR}}));
    const uint8_t broken[] = {200, 9, 1, 1, 1, 1, 77};
    assert(outfitUnpack(o, broken, 7) && same(o, {{0, 0, 1, 1, 1, 1, 0}}));
    assert(!outfitUnpack(o, broken, 6));

    puts("outfit: all tests passed");
}
