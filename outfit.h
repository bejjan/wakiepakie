// "Klä på" (design Update 93): what's worn, and what putting something on does to the rest. No Arduino
// dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stdint.h>

enum Slot : uint8_t
{
    SLOT_HAT,
    SLOT_GLASSES,
    SLOT_SCARF,
    SLOT_MITTS,
    SLOT_TOP,
    SLOT_LEGS,
    SLOT_SHOES,
    SLOT_COUNT,
};
// What can be worn there; 0 is nothing. They're saved, so they keep their numbers.
enum : uint8_t { WORN_MOSSA = 1, WORN_KEPS, WORN_KRONA, WORN_PARTY, WORN_TOMTE };
enum : uint8_t { WORN_T_SHIRT = 1, WORN_TROJA, WORN_JACKA, WORN_REGNJACKA, WORN_OVERALL };
enum : uint8_t { WORN_BYXOR = 1, WORN_SHORTS, WORN_KJOL };
enum : uint8_t { WORN_SKOR = 1, WORN_KANGOR, WORN_STOVLAR };
const uint8_t SLOT_CHOICES[SLOT_COUNT] = {6, 2, 2, 2, 6, 4, 4}; // with nothing

struct Outfit
{
    uint8_t worn[SLOT_COUNT];
};

void outfitTap(Outfit &o, Slot slot, uint8_t garment); // on, or off if it was on
void outfitDice(Outfit &o, long (*below)(long n));     // below(n): a random number, 0 to n - 1

// Saved as one byte for each slot. The first version had five slots, with one for the scarf, the mitts
// and the glasses together. false: it's neither.
const int OUTFIT_BYTES = SLOT_COUNT, OUTFIT_OLD_BYTES = 5;
bool outfitUnpack(Outfit &o, const uint8_t *saved, int size);
