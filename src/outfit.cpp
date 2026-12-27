#include "outfit.h"

void outfitTap(Outfit &o, Slot slot, uint8_t garment)
{
    uint8_t &worn = o.worn[slot];
    worn = worn == garment ? 0 : garment;
    if (slot == SLOT_TOP && worn == WORN_OVERALL)
        o.worn[SLOT_LEGS] = 0;
    if (slot == SLOT_LEGS && worn && o.worn[SLOT_TOP] == WORN_OVERALL)
        o.worn[SLOT_TOP] = 0;
}

void outfitDice(Outfit &o, long (*below)(long n))
{
    do
        for (int i = 0; i < SLOT_COUNT; i++)
            o.worn[i] = SLOT_CHOICES[i] == 2 ? below(3) == 0 : below(SLOT_CHOICES[i]);
    while (!o.worn[SLOT_TOP] && !o.worn[SLOT_LEGS]);
    if (o.worn[SLOT_TOP] == WORN_OVERALL)
        o.worn[SLOT_LEGS] = 0;
}

bool outfitUnpack(Outfit &o, const uint8_t *saved, int size)
{
    if (size == OUTFIT_BYTES)
        for (int i = 0; i < SLOT_COUNT; i++)
            o.worn[i] = saved[i];
    else if (size == OUTFIT_OLD_BYTES)
    {
        const uint8_t extra = saved[1];
        o = {{saved[0], extra == 3, extra == 1, extra == 2, saved[2], saved[3], saved[4]}};
    }
    else
        return false;
    for (int i = 0; i < SLOT_COUNT; i++)
        if (o.worn[i] >= SLOT_CHOICES[i])
            o.worn[i] = 0;
    if (o.worn[SLOT_TOP] == WORN_OVERALL) // the old one could hide something there
        o.worn[SLOT_LEGS] = 0;
    return true;
}
