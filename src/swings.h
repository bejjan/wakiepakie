// Finds the swings when the clock is shaken: one each time it turns round and goes the other way
// ("Fråga pappa", design Update 97). No Arduino dependencies, so it can be tested on the host.
#pragma once

#include <stdint.h>

struct Swing
{
    int side;    // the way it goes now: -1 left, 1 right
    float speed; // the fastest it turned on the way here, in degrees a second
    int along;   // what showed it: 0-2 turning about x, y, z; 3-5 moving along them
};

struct SwingFinder
{
    bool started;
    uint32_t sampledAt, lastAt; // ms; lastAt: the last swing
    float rest[3];              // gravity
    float most[6];              // how much there has lately been of each movement
    int along;                  // the one that's followed
    int going;                  // its direction, once it has been fast; 0: it hasn't
    int side;                   // of the last swing; 0: none yet
    float speed;
};

// One look at the sensor, about a hundred a second: turning in degrees a second, moving in g.
// Start with an empty SwingFinder. True: the clock turned round.
bool swingFound(SwingFinder &f, uint32_t now, const float turn[3], const float move[3], Swing *swing);
