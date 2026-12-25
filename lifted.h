// Was the clock lifted, or did something only make it shake? Footsteps in the floor, a door or a knock
// on the table swing it to and fro around where it stands; lifting it, tilting it or carrying it takes it
// away from there for longer. So after a jolt it's looked at for a moment, against how it stood before.
// No Arduino dependencies, so it can be tested on the host.
#pragma once

struct Lifted
{
    bool known;    // how it stood
    float rest[3]; // gravity then, in g
    bool judging;
    int looks, away; // since the jolt; and in how many of them it was away from there
    float most;      // the furthest away, in g
};

enum LiftedAnswer
{
    LIFTED_WAIT, // look again
    LIFTED_NO,
    LIFTED_YES
};

const int LIFTED_LOOKS = 8; // thirteen a second: 0.6 s
const int LIFTED_AWAY = 3;
const float LIFTED_G = 0.09f; // a tilt of five degrees

void liftedRest(Lifted &l, const float g[3]); // nothing is going on: this is how it stands
void liftedJolt(Lifted &l);                   // something made it move
LiftedAnswer liftedLook(Lifted &l, const float g[3]);
