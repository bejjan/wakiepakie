// What to wear outside (design Update 75), from the weather now and in the hours ahead. The limits
// are in one table in clothes.cpp. No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include "art/pixel3_icons.h" // PxWear

struct Outside
{
    int coldest; // what it feels like when it's coldest, whole degrees
    bool snow;
    bool rain; // likely, or already
    bool sun;  // the sun is out now
};

const int CLOTHES_MAX = 4;
int clothesFor(const Outside &o, PxWear out[CLOTHES_MAX]); // returns how many, from the head down
